#ifndef OOP_FACTORY_H
#define OOP_FACTORY_H

#include "src/headers/Robot.h"
#include "src/headers/Position.h"
#include "src/headers/GameTypes.h"
#include "src/headers/Config.h"
class GameState;

class Factory {
public:
	explicit Factory(int health, int ticks_to_spawn, int size, int robotRank, StatsType type, Team team_);
	
	const int TicksToSpawn() const { return ticksToSpawn_; };
	const int size() const { return size_; };
	const int robotRank() const { return robotRank_; };
	const int health() const { return health_; };
	const int maxHealth() const { return maxHealth_; };
	bool isAlive() const { return health_ != 0; };
	Team team() const { return team_; }
	
	void setTeam(Team team);
	void setHealth(int health);
	void setRobotRank(int rank);
	void setMaxHealth(int maxHealth);
	void setTicksToSpawn(int ticksToSpawn);
	void setStatsType(StatsType type);

	void takeDamage(int amount);
	FactoryActionResult spawnRobot(GameState& state, const Position& posOfFactory, const Config &config);
	FactoryActionResult tick(GameState& state, const Position& position, const Config& config);
	

private:
	int ticksToSpawn_;
	int size_ = 2;
	int robotRank_;
	int health_;
	int maxHealth_;
	StatsType type_;
	Team team_;
	int elapsedTicks_ = 0;

	bool availableToPlace(const GameState& state, const Position& whereToPlace);
};

#endif // !OOP_FACTORY_H
