#include "../headers/Robot.h"
#include "../headers/ShieldStatus.h"
#include "../headers/OverloadStatus.h"
#include "../headers/RankStats.h"

#include <stdexcept>
#include <algorithm>
#include <limits>

const RankStats& Robot::statsForRank(int rank) const
{
	if (rank < 1 || rank > static_cast<int>(stats_.size())) {
		throw std::out_of_range("Invalid robot rank");
	}

	return stats_.at(static_cast<std::size_t>(rank - 1));
}

Robot::Robot(Team team, int rank,
	const std::vector<RankStats>& profile,
	int visionDistance): stats_(profile) {
	
	if (visionDistance < 0) {
		throw std::invalid_argument("Negative vision distance");
	}
	visionDistance_ = visionDistance;

	const RankStats stats = statsForRank(rank);

	rank_ = rank;
	set_team(team);
	set_max_health(stats.maxHealth);
	set_max_energy(stats.maxEnergy);
	set_attack(stats.attack);
	set_experience_to_next(stats.experienceToNextRank);

	health_ = maxHealth_;
	energy_ = maxEnergy_;
	experience_ = 0;

}

void Robot::set_team(Team team) {
	switch (team) {
	case Team::Allies:
	case Team::Enemies:
		team_ = team;
		return;
	default:
		throw std::invalid_argument("Invalid Robot team");
	}
}

void Robot::set_max_energy(int maxEnergy) {
	if (maxEnergy <= 0) {
		throw std::invalid_argument("Invalid Robot maxEnergy");
	}
	maxEnergy_ = maxEnergy;
}

void Robot::set_max_health(int maxHealth) {
	if (maxHealth <= 0) {
		throw std::invalid_argument("Invalid Robot maxHealth");
	}
	maxHealth_ = maxHealth;
}

void Robot::set_experience_to_next(int experienceToNext) {
	if (experienceToNext < 0) {
		throw std::invalid_argument("Invalid Robot ExperienceToNext");
	}
	experienceToNextRank_ = experienceToNext;
}

void Robot::set_attack(int attack) {
	if (attack <= 0) {
		throw std::invalid_argument("Invalid Robot attack");
	}
	attack_ = attack;
}

void Robot::takeDamage(int amount) {
	if (amount < 0) {
		throw std::out_of_range("Damage cant be negative");
	}
	for (auto& status : statuses_) {
		auto* shield = dynamic_cast<ShieldStatus*>(status.get());
		if (shield != nullptr && shield->type() == StatusTypes::Shield 
			&& !shield->expired()) {
			amount = shield->absorb(amount);
		}
	}
	health_ -= std::min(amount, health_);
}

void Robot::heal(int amount) {
	if (amount < 0) {
		throw std::out_of_range("Heal amount cant be negative");
	}
	const int missing = maxHealth_ - health_;
	if (!isAlive()) {
		return;
	}
	health_ += std::min(amount, missing);
}

bool Robot::spendEnergy(int amount) {
	if (amount < 0) {
		throw std::out_of_range("Energy cost cant be negative");
	}
	if (energy() - amount < 0) {
		return false;
	}
	energy_ -= amount;
	return true;
}

void Robot::restoreEnergy(int amount) {
	if (amount < 0) {
		throw std::out_of_range("amount cant be negative");
	}
	const int missing = maxEnergy_ - energy_;
	energy_ += std::min(amount, missing);
}

void Robot::gainExperience(int amount) {
	if (amount < 0) {
		throw std::out_of_range("Gained exp cant be negative");
	}
	if (experienceToNextRank() == 0) {
		experience_ = 0;
		return;
	}

	while (experienceToNextRank_ != 0) {
		const int remaining = experienceToNextRank_ - experience_;
		if (amount < remaining) {
			experience_ += amount;
			return;
		}
		amount -= remaining;
		experience_ = 0;
		const RankStats stats = statsForRank(rank_ + 1);
		const int healthIncrease = stats.maxHealth - maxHealth_;
		const int energyIncrease = stats.maxEnergy - maxEnergy_;
		++rank_;
		set_max_health(stats.maxHealth);
		set_max_energy(stats.maxEnergy);
		set_attack(stats.attack);
		set_experience_to_next(stats.experienceToNextRank);
		if (isAlive()) {
			health_ += healthIncrease;
		}
		energy_ += energyIncrease;
	}
}

InteractionResult Robot::interactWith(Robot& other) {
	if (!isAlive()) {
		return InteractionResult::NoEffect;
	}
	if (!other.isAlive()) {
		return InteractionResult::NoEffect;
	}
	if (!isEnemyOf(other)) {
		if (other.health() == other.maxHealth()) {
			return InteractionResult::NoEffect;
		}
		other.heal(attack());
		return InteractionResult::Healed;
	}
	other.takeDamage(attack());
	if (other.isAlive()) {
		return InteractionResult::Attacked;
	}
	return InteractionResult::TargetDestroyed;
}

void Robot::addAbility(std::unique_ptr<IAbility> ability) {
	if (!ability || abilityIndex(ability->type())) return;
	abilities_.push_back(std::move(ability));
}

std::optional<std::size_t> Robot::abilityIndex(AbilityType type) const {
	for (std::size_t index = 0; index < abilities_.size(); ++index) {
		if (abilities_[index]->type() == type) 
			return index;
	}
	return std::nullopt;
}

bool Robot::upgradeAbility(AbilityType type) {
	const auto index = abilityIndex(type);
	if (!index) return false;
	abilities_[*index]->applyUpgrade();
	return true;
}

bool Robot::hasStatus(StatusTypes type) const {
	return std::any_of(statuses_.begin(), statuses_.end(), [type](const auto& status) {
		return status->type() == type && !status->expired();
	});
}

int Robot::statusAmount(StatusTypes type) const {
    int total = 0;
    for (const auto& status : statuses_) {
        if (status->type() == type && !status->expired()) {
            total += std::min(status->amount(), std::numeric_limits<int>::max() - total);
        }
    }
    return total;
}

void Robot::addStatus(std::unique_ptr<IStatus> status) {
	if (!status || status->expired()) return;
	for (auto& existing : statuses_) {
		if (!existing->expired() &&
			existing->type() == status->type() &&
			existing->merge(*status)) {
			return;
		}
	}
	statuses_.push_back(std::move(status));
}

int Robot::attack() const {
	return attack_ + std::min(attackBonus_, std::numeric_limits<int>::max() - attack_);
}

void Robot::boostAttack(int amount, int turns) {
	if (amount <= 0 || turns <= 0) return;
	attackBonus_ = amount;
	attackBonusTurns_ = turns;
}

void Robot::finishStatusTurn() {
	if (attackBonusTurns_ > 0 && --attackBonusTurns_ == 0) attackBonus_ = 0;
	for (auto& status : statuses_) {
		// Замедление с клетки должно пережить конец хода, в котором его получили.
		if (!status->expired() && (status->type() != StatusTypes::Slow || movementSlowed_)) {
			status->onTurnEnd(*this);
		}
	}
	movementSlowed_ = false;
	std::erase_if(statuses_, [](const auto& status) {
		return status->expired();
	});
}

AbilityResult Robot::useAbility(std::size_t index,
	GameState& state,
	RobotId actor,
	std::optional<Position> target) {

	if (index >= abilities_.size()) {
		return AbilityResult::InvalidIndex;
	}
	for (auto& status : statuses_) {
		auto* overload = dynamic_cast<OverloadStatus*>(status.get());
		if (overload != nullptr &&	!overload->expired()){
			overload->consume();
			return AbilityResult::Overloaded;
		}
	}

	return abilities_[index]->use(state, actor, target);
}

void Robot::prepareNextLevel(bool keepStatuses) {
    energy_ = maxEnergy_;
    howLongStands_ = 0;
    if (!keepStatuses) {
        statuses_.clear();
        movementSlowed_ = false;
        attackBonus_ = 0;
        attackBonusTurns_ = 0;
    }
}
