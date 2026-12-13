#include "../headers/GameState.h"
#include "../headers/ItemDropStatus.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

bool GameState::canTeleportTo(Position destination) const {
	return field_.isInside(destination) && field_.isPassable(destination)
		&& !robotAt(destination) && !factoryAt(destination);
}

ActionResult GameState::teleportRobot(RobotId id, Position destination) {
	const auto actor = robots_.find(id);
	if (actor == robots_.end() || !actor->second.first.isAlive()) return ActionResult::InvalidRobot;
	if (!field_.isInside(destination)) return ActionResult::OutOfBounds;
	if (actor->second.first.movementSlowed()) return ActionResult::Slowed;
	if (!canTeleportTo(destination)) return ActionResult::Blocked;
	actor->second.first.resetHowLongStands();
	return moveRobot(id, destination);
}

void GameState::applyCellStatuses(RobotId id, Position position) {
	Cell& cell = field_.cellAt(position);
	if (!cell.hasStatuses()) return;
    if (log_) log_->write(LogLevel::Game, "Robot " + std::to_string(id) + " activates cell statuses");

	Robot& owner = robot(id);
	for (const auto& spec : cell.statuses()) {
		auto status = spec.create();
		if (auto* drop = dynamic_cast<ItemDropStatus*>(status.get())) {
			drop->onApply(*this, id);
		} else {
			owner.addStatus(std::move(status));
		}
	}
	std::uniform_int_distribution<std::size_t> pick(0, cell.statuses().size() - 1);
	cell.removeStatus(pick(statusGenerator_));
}

void GameState::damageRobot(RobotId actor, RobotId target, int amount) {
	interactWithRobot(robot(actor), robot(target), amount);
}

GameState::GameState(Field field, int experiencePerKill, unsigned int seed)
	: field_(std::move(field)), statusGenerator_(seed), experiencePerKill_(experiencePerKill) {
	if (experiencePerKill < 0) throw std::invalid_argument("Negative experience reward");
	knownWalls_.assign(
		static_cast<std::size_t>(field_.width()) * field_.height(),
		false);
}	

RobotId GameState::addRobot(Robot robot, Position position)
{
	if (!robot.isAlive()) {
		throw std::invalid_argument("Cannot place a defeated robot");
	}
	if (!field_.isInside(position)) {
		throw std::out_of_range("Robot position is outside the field");
	}
	if (!field_.isPassable(position) || robotAt(position).has_value() || factoryAt(position).has_value()) {
		throw std::invalid_argument("Robot position is blocked or occupied");
	}
	if (nextRobotId_ == std::numeric_limits<RobotId>::max()) {
		throw std::overflow_error("Robot identifiers exhausted");
	}

	const RobotId id = nextRobotId_;
    if (log_) log_->write(LogLevel::Game, "Robot spawned at " + std::to_string(position.x()) + "," + std::to_string(position.y()));
	robots_.emplace(id, std::make_pair(std::move(robot), position));
	++nextRobotId_;
	return id;
}

void GameState::setPlayer(RobotId id)
{
	if (!robot(id).isAlive()) {
		throw std::invalid_argument("Cannot control a defeated robot");
	}
	playerId_ = id;
	robot(id).enableInventory();
	updatePlayerVisibility();
}

RobotId GameState::playerId() const
{
	if (!playerId_.has_value()) {
		throw std::logic_error("Player has not been selected");
	}
	return *playerId_;
}

std::vector<RobotId> GameState::robotIds() const
{
	std::vector<RobotId> ids;
	ids.reserve(robots_.size());
	for (const auto& entry : robots_) {
		if (entry.second.first.isAlive()) {
			ids.push_back(entry.first);
		}
	}
	return ids;
}

std::optional<RobotId> GameState::robotAt(Position position) const
{
	for (const auto& entry : robots_) {
		if (entry.second.first.isAlive() && entry.second.second == position) {
			return entry.first;
		}
	}
	return std::nullopt;
}

ActionResult GameState::tryMove(RobotId id, Direction direction)
{
	const auto actor = robots_.find(id);
	if (actor == robots_.end() || !actor->second.first.isAlive()) {
		return ActionResult::InvalidRobot;
	}
	Robot& robot = actor->second.first;
	if (!isReadyToMove(robot, actor->second.second)) {
		return ActionResult::Tried;
	}

	const Position targetPosition = actor->second.second.shifted(direction);
	if (!field_.isInside(targetPosition)) {
		return ActionResult::OutOfBounds;
	}
	if (!field_.isPassable(targetPosition)) {
		return ActionResult::Blocked;
	}
	if (const auto factoryId = factoryAt(targetPosition)) {
		return interactWithFactory(robot, *factoryId);
	}
	if (const auto targetId = robotAt(targetPosition)) {
		return interactWithRobot(robot, *targetId);
	}
	if (robot.movementSlowed()) return ActionResult::Slowed;
	return moveRobot(id, targetPosition);
}

bool GameState::isReadyToMove(Robot& robot, Position position)
{
	if (robot.howLongStands() + 1 == field_.cellAt(position).hardDeg()) {
		robot.resetHowLongStands();
		return true;
	}
	robot.addHowLongStands();
	return false;
}

ActionResult GameState::moveRobot(RobotId id, Position destination)
{
	robots_.at(id).second = destination;
    if (log_) log_->write(LogLevel::Game, "Robot " + std::to_string(id) + " moved to " + std::to_string(destination.x()) + "," + std::to_string(destination.y()));
	applyCellStatuses(id, destination);
	if (playerId_ && id == *playerId_) {
		updatePlayerVisibility();
	}
	return ActionResult::Moved;
}

ActionResult GameState::interactWithFactory(Robot& actor, std::size_t factoryId)
{
	Factory& target = factories_.at(factoryId).first;
	if (target.team() == actor.team()) return ActionResult::Blocked;
	target.takeDamage(actor.attack());
	if (target.isAlive()) return ActionResult::Attacked;
	actor.gainExperience(experiencePerKill_);
	return ActionResult::TargetDestroyed;
}

ActionResult GameState::interactWithRobot(Robot& actor, RobotId targetId)
{
	return interactWithRobot(actor, robot(targetId));
}

ActionResult GameState::interactWithRobot(Robot& actor, Robot& target)
{
	if (actor.isEnemyOf(target)) {
		return interactWithRobot(actor, target, actor.attack());
	}
	return actor.interactWith(target) == InteractionResult::Healed
		? ActionResult::Healed : ActionResult::NoEffect;
}

ActionResult GameState::interactWithRobot(Robot& actor, Robot& target, int damage)
{
	if (!actor.isAlive() || !target.isAlive()) {
		return ActionResult::NoEffect;
	}

	const int oldRank = actor.rank();
    target.takeDamage(damage);
    if (log_) log_->write(LogLevel::Game, "Attack damage " + std::to_string(damage) + " remaining health " + std::to_string(target.health()));
	if (target.isAlive()) return ActionResult::Attacked;
	if (actor.isEnemyOf(target)) actor.gainExperience(experiencePerKill_);
    if (log_ && actor.rank() > oldRank) log_->write(LogLevel::Game, "Rank increased to " + std::to_string(actor.rank()));
	return ActionResult::TargetDestroyed;
}

void GameState::restoreEnergyForAll(int amount)
{
	if (amount < 0) {
		throw std::invalid_argument("Energy restoration cannot be negative");
	}
	for (auto& entry : robots_) {
		Robot& robot = entry.second.first;
		if (robot.isAlive()) {
			robot.restoreEnergy(std::min(amount, robot.maxEnergy() - robot.energy()));
		}
	}
}

bool GameState::hasLivingEnemies() const
{
	const Robot& player = robot(playerId());
	for (const auto& entry : factories_) {
		if (entry.first.isAlive() && entry.first.team() != player.team()) return true;
	}
	for (const auto& entry : robots_) {
		const Robot& candidate = entry.second.first;
		if (candidate.isAlive() && player.isEnemyOf(candidate)) {
			return true;
		}
	}
	return false;
}

std::optional<std::size_t> GameState::factoryAt(Position position) const {
	for (std::size_t id = 0; id < factories_.size(); ++id) {
		const auto& entry = factories_[id];
		if (entry.first.isAlive() && position.x() >= entry.second.x() && position.y() >= entry.second.y() &&
			position.x() - entry.second.x() < entry.first.size() && position.y() - entry.second.y() < entry.first.size()) return id;
	}
	return std::nullopt;
}

bool GameState::canPlaceFactory(Position position, int size) const {
	if (size <= 0 || !field_.isInside(position) || size > field_.width() - position.x() ||
		size > field_.height() - position.y()) return false;
	for (int dy = 0; dy < size; ++dy) {
		for (int dx = 0; dx < size; ++dx) {
			const auto cell = position.shifted(dx, dy);
			if (!field_.isPassable(cell) || robotAt(cell) || factoryAt(cell)) return false;
		}
	}
	return true;
}

std::size_t GameState::addFactory(Factory factory, Position position) {
	if (!factory.isAlive() || !canPlaceFactory(position, factory.size()))
		throw std::invalid_argument("Factory area is blocked, occupied or outside the field");
	factories_.emplace_back(std::move(factory), position);
	return factories_.size() - 1;
}

bool GameState::isVisibleToPlayer(Position position) const
{
	if (!playerId_ || !field_.isInside(position)) {
		return false;
	}

	const Position center = positionOf(*playerId_);
	const int radius = robot(*playerId_).visionDistance();

	return std::abs(position.x() - center.x()) <= radius
		&& std::abs(position.y() - center.y()) <= radius;
}

void GameState::updatePlayerVisibility()
{
	if (!playerId_) {
		return;
	}

	for (int y = 0; y < field_.height(); ++y) {
		for (int x = 0; x < field_.width(); ++x) {
			const Position position(x, y);

			if (isVisibleToPlayer(position)
				&& !field_.isPassable(position)) {
				knownWalls_[cellIndex(position)] = true;
			}
		}
	}
}

void GameState::tickFactories(const Config& config) {
    for (auto& entry : factories_) {
        if (entry.first.tick(*this, entry.second, config) == FactoryActionResult::Placed && log_)
            log_->write(LogLevel::Game, "Factory spawned a robot");
    }
}

void GameState::replacePlayer(Robot player) {
    robot(playerId()) = std::move(player);
    updatePlayerVisibility();
}
