#include "../headers/Battle.h"
#include "../headers/AbilityFactory.h"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>

namespace {
const char* actionDescription(ActionResult result) {
    switch (result) {
    case ActionResult::Moved: return "moved";
    case ActionResult::Attacked: return "attacked";
    case ActionResult::Healed: return "healed an ally";
    case ActionResult::TargetDestroyed: return "destroyed a target";
    case ActionResult::Waited: return "waited";
    case ActionResult::OutOfBounds: return "outside field boundary";
    case ActionResult::Blocked: return "blocked cell";
    case ActionResult::InvalidRobot: return "invalid robot";
    case ActionResult::Tried: return "waiting on rough terrain";
    case ActionResult::Slowed: return "slowed";
    case ActionResult::GameFinished: return "battle finished";
    default: return "no effect";
    }
}
const char* abilityDescription(AbilityResult result) {
    switch (result) {
    case AbilityResult::Used: return "used";
    case AbilityResult::NotEnoughEnergy: return "not enough energy";
    case AbilityResult::InvalidTarget: return "invalid target";
    case AbilityResult::OutOfRange: return "target out of range";
    case AbilityResult::Blocked: return "blocked target";
    case AbilityResult::InvalidIndex: return "invalid ability slot";
    case AbilityResult::Overloaded: return "cancelled by overload";
    case AbilityResult::TurnLimit: return "turn limit reached";
    default: return "ability unavailable";
    }
}
}

AbilityResult Battle::executePlayerAbility(std::size_t index, std::optional<Position> target) {
	if (status_ != GameStatus::InProgress) return AbilityResult::GameFinished;
	const RobotId id = state_.playerId();
	const auto result = state_.robot(id).useAbility(index, state_, id, target);
	updateStatus();
    if (log_) {
        std::string message = "Player ability " + std::to_string(index);
        if (target) message += " target " + std::to_string(target->x()) + "," + std::to_string(target->y());
        message += std::string(" result: ") + abilityDescription(result);
        log_->write(result == AbilityResult::Used ? LogLevel::Game : LogLevel::GameError, message);
    }
	return result;
}

bool Battle::chooseInitialAbility(AbilityType type) {
	Robot& player = state_.robot(state_.playerId());
	if (status_ != GameStatus::InProgress || player.abilityCount() != 0 ||
		std::find(abilityTypes.begin(), abilityTypes.end(), type) == abilityTypes.end()) {
		return false;
	}
	player.addAbility(makeAbility(type, abilities_));
    if (log_) log_->write(LogLevel::Game, "Initial ability chosen: " + std::to_string(static_cast<int>(type)));
	return true;
}

int Battle::pendingRankRewards() const {
	if (status_ == GameStatus::Defeat || status_ == GameStatus::Stopped) return 0;
	return state_.robot(state_.playerId()).rank() - lastRewardedRank_;
}

bool Battle::chooseRankReward(AbilityType type) {
	if (pendingRankRewards() <= 0 ||
		std::find(abilityTypes.begin(), abilityTypes.end(), type) == abilityTypes.end()) {
		return false;
	}

	Robot& player = state_.robot(state_.playerId());
	if (noUpgrades_ && player.abilityIndex(type)) {
        ++lastRewardedRank_;
        if (log_) log_->write(LogLevel::Game, "Rank reward skipped: upgrades disabled");
        return true;
    }
    if (!player.upgradeAbility(type)) {
		player.addAbility(makeAbility(type, abilities_));
	}
	++lastRewardedRank_;
    if (log_) log_->write(LogLevel::Game, "Rank reward: ability " + std::to_string(static_cast<int>(type)));
	return true;
}

Battle::Battle(GameState initialState, int energyPerTurn, unsigned int seed, const AbilityConfig& abilities)
	: state_(std::move(initialState)), energyPerTurn_(energyPerTurn),
	lastRewardedRank_(state_.robot(state_.playerId()).rank()), abilities_(abilities), generator_(seed)
{
	if (energyPerTurn < 0) {
		throw std::invalid_argument("Energy restoration cannot be negative");
	}
	updateStatus();
}

ActionResult Battle::executePlayerCommand(Command command) {
	if (status_ != GameStatus::InProgress) {
		return ActionResult::GameFinished;
	}

	Direction direction = Direction::Up;
	switch (command) {
	case Command::MoveUp: direction = Direction::Up; break;
	case Command::MoveDown: direction = Direction::Down; break;
	case Command::MoveLeft: direction = Direction::Left; break;
	case Command::MoveRight: direction = Direction::Right; break;
	case Command::Wait: break;
	case Command::Quit:
		status_ = GameStatus::Stopped;
		return ActionResult::GameFinished;
	case Command::None:
		return ActionResult::NoEffect;
	default:
		throw std::invalid_argument("Invalid game command");
	}

	const ActionResult result = (command == Command::Wait)
		? ActionResult::Waited : state_.tryMove(state_.playerId(), direction);
	logAction(state_.playerId(), "command " + std::to_string(static_cast<int>(command)), result);
	if (!consumesTurn(result)) {
		return result;
	}

	state_.restoreEnergyForAll(energyPerTurn_);
	updateStatus();

	return result;
}

void Battle::executeComputerTurn(RobotId id)
{
	if (status_ != GameStatus::InProgress || !state_.robot(id).isAlive()) return;
	std::array<Direction, 4> directions{
		Direction::Up, Direction::Down, Direction::Left, Direction::Right
	};
	std::shuffle(directions.begin(), directions.end(), generator_);
	const Position position = state_.positionOf(id);
	const Robot& cur_robot = state_.robot(id);

	for (const Direction direction : directions) {
		const auto factoryId = state_.factoryAt(position.shifted(direction));
		if (factoryId && state_.factory(*factoryId).team() != cur_robot.team()) {
			logAction(id, "computer action", state_.tryMove(id, direction));
			updateStatus();
			return;
		}
		const auto target = state_.robotAt(position.shifted(direction));
		if (target.has_value()
			&& (cur_robot.isEnemyOf(state_.robot(target.value())) 
			|| state_.robot(target.value()).needHeal())) {

			logAction(id, "computer action", state_.tryMove(id, direction));
			updateStatus();
			return;
		}
	}
	for (const Direction direction : directions) {
		const auto result = state_.tryMove(id, direction);
        logAction(id, "computer action", result);
		if (consumesTurn(result)) {
			updateStatus();
			return;
		}
	}
	updateStatus();
}

bool Battle::usePlayerItem(std::size_t index) {
	const bool used = status_ == GameStatus::InProgress && state_.robot(state_.playerId()).useItem(index);
    if (log_) log_->write(used ? LogLevel::Game : LogLevel::GameError, "Player uses item " + std::to_string(index) + (used ? " successfully" : " unsuccessfully"));
    return used;
}

void Battle::beginRobotTurn(RobotId id) {
	if (status_ != GameStatus::InProgress) return;
	state_.robot(id).beginStatusTurn();
	if (id != state_.playerId()) useComputerAbility(id);
}

void Battle::useComputerAbility(RobotId id) {
	Robot& robot = state_.robot(id);
	if (!robot.isAlive()) return;
	if (const auto heal = robot.abilityIndex(AbilityType::Heal); heal && robot.needHeal()
		&& robot.energy() >= robot.ability(*heal).energyCost()) {
		const auto result = robot.useAbility(*heal, state_, id, std::nullopt);
		if (log_) {
			log_->write(result == AbilityResult::Used ? LogLevel::Game : LogLevel::GameError,
				"Robot " + std::to_string(id) + " heal result: " + std::to_string(static_cast<int>(result)));
		}
		return;
	}

	const auto teleport = robot.abilityIndex(AbilityType::Teleport);
	if (!teleport || robot.health() > robot.maxHealth() / 2 || robot.movementSlowed()
		|| robot.energy() < robot.ability(*teleport).energyCost()) return;

	const Position origin = state_.positionOf(id);
	const Position threat = state_.positionOf(state_.playerId());
	const auto distance = [](Position first, Position second) {
		return std::max(std::abs(first.x() - second.x()), std::abs(first.y() - second.y()));
	};
	int bestDistance = distance(origin, threat);
	if (bestDistance > 3) return;

	std::optional<Position> destination;
	const Field& field = state_.field();
	const int radius = abilities_.teleport.radius;
	for (int y = 0; y < field.height(); ++y) {
		for (int x = 0; x < field.width(); ++x) {
			const Position candidate(x, y);
			const int safety = distance(candidate, threat);
			if (safety > bestDistance && isWithinAbilityRange(origin, candidate, radius)
				&& state_.canTeleportTo(candidate)) {
				destination = candidate;
				bestDistance = safety;
			}
		}
	}
	if (destination) {
		const auto result = robot.useAbility(*teleport, state_, id, destination);
		if (log_) {
			log_->write(result == AbilityResult::Used ? LogLevel::Game : LogLevel::GameError,
				"Robot " + std::to_string(id) + " teleport target " + std::to_string(destination->x()) + ","
				+ std::to_string(destination->y()) + " result: " + std::to_string(static_cast<int>(result)));
		}
	}
}

void Battle::finishRobotTurn(RobotId id) {
	if (status_ != GameStatus::InProgress) return;
	state_.robot(id).finishStatusTurn();
	updateStatus();
}

void Battle::finishRound(const Config& config) {
	if (status_ != GameStatus::InProgress) return;
	state_.tickFactories(config);
	updateStatus();
}

void Battle::updateStatus()
{
	if (status_ == GameStatus::Stopped) {
		return;
	}
	if (!state_.isPlayerAlive()) {
		status_ = GameStatus::Defeat;
	}
	else if (!state_.hasLivingEnemies()) {
		status_ = GameStatus::Victory;
	}
	else {
		status_ = GameStatus::InProgress;
	}
}

void Battle::logAction(RobotId id, const std::string& action, ActionResult result) {
    if (!log_) return;
    const auto position = state_.positionOf(id);
    const bool error = result == ActionResult::Blocked || result == ActionResult::OutOfBounds || result == ActionResult::InvalidRobot;
    log_->write(error ? LogLevel::GameError : LogLevel::Game,
        "Robot " + std::to_string(id) + " " + action + " at " + std::to_string(position.x()) + "," + std::to_string(position.y())
        + " result: " + actionDescription(result) + " rank " + std::to_string(state_.robot(id).rank()));
}

void Battle::setEventLog(IEventLog* log) {
    log_ = log;
    state_.setEventLog(log);
}
