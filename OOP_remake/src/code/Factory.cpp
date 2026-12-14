#include "../headers/AbilityFactory.h"
#include "../headers/Factory.h"
#include "../headers/GameState.h"
#include <algorithm>
#include <random>
#include <stdexcept>

Factory::Factory(int health, int ticks_to_spawn, int size, int robotRank, StatsType type, Team team) {
	if (size <= 0) {
		throw std::invalid_argument("size cant be negative");
	}
	size_ = size;
    health_ = 0;

	setTicksToSpawn(ticks_to_spawn);
	setMaxHealth(health);
	setHealth(health);
	setRobotRank(robotRank);
	setStatsType(type);
	setTeam(team);
}

FactoryActionResult Factory::spawnRobot(GameState& state, const Position& posOfFactory, const Config &config) {
	if (!isAlive()) return FactoryActionResult::NoEffect;
	// posOfFactory указывает на левый верхний угол завода 
	std::vector<Position> availablePoses;
	for (int dx = -1; dx <= size_; dx++) {
		for (int dy = -1; dy <= size_; dy++) {
			if (0 <= dx && dx < size_ && 0 <= dy && dy < size_) {
				continue;
			}
			Position candidate = posOfFactory.shifted(dx, dy);
			if (availableToPlace(state, candidate))
				availablePoses.emplace_back(candidate);
		}
	}
	if (availablePoses.size()) {
		std::mt19937 generator(Config::resolveSeed(config.getFactory().seed));
		std::shuffle(availablePoses.begin(), availablePoses.end(), generator);
		const RobotId id = state.createRobot(team_, robotRank_, (team_ == Team::Enemies ? config.enemyStats(type_) : config.getStats(type_)), availablePoses.front());
		if (team_ == Team::Enemies) {
			const auto type = std::bernoulli_distribution{}(generator)
				? AbilityType::Heal : AbilityType::Teleport;
			state.robot(id).addAbility(makeAbility(type, config.getAbilities()));
		}
		return FactoryActionResult::Placed;
	}
	return FactoryActionResult::NoEffect;
}

bool Factory::availableToPlace(const GameState& state, const Position& whereToPlace) {
	const auto& condidate = state.robotAt(whereToPlace);
	if (condidate.has_value()) {
		return false;
	}
	if (!state.field().isInside(whereToPlace)) {
		return false;
	}
	const auto& cell = state.field().cellAt(whereToPlace);

	return cell.isPassable() && !state.factoryAt(whereToPlace).has_value();
}

FactoryActionResult Factory::tick(GameState& state, const Position& position, const Config& config) {
	if (!isAlive()) return FactoryActionResult::NoEffect;
	if (++elapsedTicks_ < ticksToSpawn_) return FactoryActionResult::NoEffect;
	elapsedTicks_ = 0;
	return spawnRobot(state, position, config);
}

void Factory::takeDamage(int amount) {
	if (amount < 0) {
		throw std::out_of_range("Damage cant be negative");
	}
	health_ -= std::min(amount, health_);
}

void Factory::setHealth(int health) {
	if (health < 0 || health > maxHealth_) {
		throw std::invalid_argument("Invalid Health amount");
	}
	health_ = health;
}

void Factory::setTeam(Team team) {
	switch (team) {
	case Team::Allies:
	case Team::Enemies:
		team_ = team;
		break;
	default:
		throw std::invalid_argument("Invalid Team");
	}
}

void Factory::setMaxHealth(int maxHealth) {
	if (maxHealth < 0) {
		throw std::invalid_argument("Invalid MaxHealth");
	}
	maxHealth_ = maxHealth;
	health_ = std::min(maxHealth_, health_);
}

void Factory::setRobotRank(int rank) {
	if (rank <= 0) {
		throw std::invalid_argument("rank cant be negative");
	}
	robotRank_ = rank;
}

void Factory::setTicksToSpawn(int ticksToSpawn) {
	if (ticksToSpawn < 0) {
		throw std::invalid_argument("Invalid ticks amount");
	}
	ticksToSpawn_ = ticksToSpawn;
}

void Factory::setStatsType(StatsType type) {
	switch (type) {
	case StatsType::Standart:
	case StatsType::Player:
		type_ = type;
		break;
	default:
		throw std::invalid_argument("Invalid stats type");
	}
}
