#ifndef OOP_GAMESTATE_H
#define OOP_GAMESTATE_H

#include "GameTypes.h"
#include "IEventLog.h"
#include "Robot.h"
#include "Field.h"
#include "Factory.h"
#include <optional>
#include <map>
#include <random>
#include <utility>
#include <vector>

class GameState {
public:
	GameState(Field field, int experiencePerKill, unsigned int seed = 0);
	int experiencePerKill() const { return experiencePerKill_; }

	RobotId addRobot(Robot robot, Position position);
	RobotId createRobot(Team team, int rank, const std::vector<RankStats>& stats,
		Position position, int visionDistance = 5) {
		return addRobot(Robot(team, rank, stats, visionDistance), position);
	}
	std::size_t addFactory(Factory factory, Position position);
	bool canPlaceFactory(Position position, int size) const;
	std::optional<std::size_t> factoryAt(Position position) const;
	const Factory& factory(std::size_t id) const { return factories_.at(id).first; }
	void tickFactories(const Config& config);
	void setPlayer(RobotId id);

	const Field& field() const { return field_; }
	const Robot& robot(RobotId id) const { return robots_.at(id).first; }
	Robot& robot(RobotId id) { return robots_.at(id).first; }
	Position positionOf(RobotId id) const { return robots_.at(id).second; }
	RobotId playerId() const;

	std::vector<RobotId> robotIds() const;
	std::optional<RobotId> robotAt(Position position) const;

	ActionResult tryMove(RobotId id, Direction direction);
	ActionResult interactWithRobot(Robot& actor, Robot& target);
	ActionResult interactWithRobot(Robot& actor, Robot& target, int damage);
	bool canTeleportTo(Position destination) const;
	ActionResult teleportRobot(RobotId id, Position destination);
	void applyCellStatuses(RobotId id, Position position);
	void damageRobot(RobotId actor, RobotId target, int amount);
	void restoreEnergyForAll(int amount);

	bool isPlayerAlive() const { return playerId_.has_value() && robot(*playerId_).isAlive(); }
	bool hasLivingEnemies() const;

	bool isVisibleToPlayer(Position position) const;
	bool isWallKnown(Position position) const { return field_.isInside(position) && knownWalls_.at(cellIndex(position)); }
	void updatePlayerVisibility();

    void setEventLog(IEventLog* log) { log_ = log; }
    void replacePlayer(Robot player);
    Field& field() { return field_; }
private:
    IEventLog* log_ = nullptr;
    friend class SaveCodec;
	bool isReadyToMove(Robot& robot, Position position);
	ActionResult moveRobot(RobotId id, Position destination);
	ActionResult interactWithFactory(Robot& actor, std::size_t factoryId);
	ActionResult interactWithRobot(Robot& actor, RobotId targetId);

	Field field_;
	std::mt19937 statusGenerator_;
	int experiencePerKill_;
	std::map<RobotId, std::pair<Robot, Position>> robots_;
	std::optional<RobotId> playerId_;
	RobotId nextRobotId_ = 0;
	std::vector<std::pair<Factory, Position>> factories_;
	std::size_t cellIndex(Position position) const { return static_cast<std::size_t>(position.y()) * field_.width() + position.x(); }
	std::vector<bool> knownWalls_;
};

#endif

