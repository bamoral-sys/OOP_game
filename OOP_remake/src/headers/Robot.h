#ifndef OOP_ROBOT_H
#define OOP_ROBOT_H

#include "GameTypes.h"
#include "RankStats.h"
#include "IAbility.h"
#include "IStatus.h"
#include "StatusSpec.h"
#include "Inventory.h"
#include <memory>

#include <vector>

class Robot {
public:
	Robot(Team team, int rank, const std::vector<RankStats>& stats,
		int visionDistance = 5);

	int visionDistance() const { return visionDistance_; }
	Team team() const { return team_; };
	int health() const { return health_; };
	int maxHealth() const { return maxHealth_; };
	int attack() const;
	int speed() const { return statsForRank(rank_).speed; }
	int energy() const { return energy_; };
	int maxEnergy() const { return maxEnergy_; };
	int experience() const { return experience_; };
	int experienceToNextRank() const { return experienceToNextRank_; };
	int rank() const { return rank_; };
	int howLongStands() const { return howLongStands_; };

	bool needHeal() const { return health() != maxHealth(); };
	bool isAlive() const { return health() != 0; };
	bool isEnemyOf(const Robot& other) const { return team() != other.team(); };

	void takeDamage(int amount);
	void heal(int amount);
	bool spendEnergy(int amount);
	void restoreEnergy(int amount);
	void gainExperience(int amount);
	void resetHowLongStands() { howLongStands_ = 0; };
	void addHowLongStands() { howLongStands_++; };

	InteractionResult interactWith(Robot& other);

	std::size_t abilityCount() const { return abilities_.size(); }
	bool hasStatus(StatusTypes type) const;
    int statusAmount(StatusTypes type) const;
	void addStatus(std::unique_ptr<IStatus> status);
	void beginStatusTurn() { movementSlowed_ = hasStatus(StatusTypes::Slow); }
	bool movementSlowed() const { return movementSlowed_; }
	void finishStatusTurn();
	void boostAttack(int amount, int turns);
    int attackBonus() const { return attackBonus_; }
    int attackBonusTurns() const { return attackBonusTurns_; }
	const Inventory* inventory() const { return inventory_ ? &*inventory_ : nullptr; }
	void enableInventory() { if (!inventory_) inventory_.emplace(); }
	bool addItem(Item item) { return inventory_ && inventory_->add(item); }
	bool useItem(std::size_t index) { return inventory_ && inventory_->use(index, *this); }
	const IAbility& ability(std::size_t index) const { return *abilities_.at(index); }
	void addAbility(std::unique_ptr<IAbility> ability);
	AbilityResult useAbility(std::size_t index, GameState& state, RobotId actor,
		std::optional<Position> target);
	std::optional<std::size_t> abilityIndex(AbilityType type) const;
	bool upgradeAbility(AbilityType type);

    void prepareNextLevel(bool keepStatuses);

private:
    friend class SaveCodec;
	const RankStats& statsForRank(int rank) const;

	void set_team(Team team);
	void set_max_health(int maxHealth);
	void set_max_energy(int maxEnergy);
	void set_experience_to_next(int experienceToNext);
	void set_attack(int attack);
	int visionDistance_;
	int howLongStands_ = 0;
	Team team_;
	int health_;
	int maxHealth_;
	int attack_;
	int energy_;
	int maxEnergy_;
	int experience_;
	int experienceToNextRank_;
	int rank_;
	std::vector<RankStats> stats_;
	std::vector<std::unique_ptr<IAbility>> abilities_;
	std::vector<std::unique_ptr<IStatus>> statuses_;
	std::optional<Inventory> inventory_;
	bool movementSlowed_ = false;
	int attackBonus_ = 0;
	int attackBonusTurns_ = 0;
};

#endif // !OOP_ROBOT_H
