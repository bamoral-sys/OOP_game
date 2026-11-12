#include "../headers/Game.h"
#include "../headers/Abilities.h"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>

AbilityResult Game::executePlayerAbility(std::size_t index, std::optional<Position> target) {
	if (status_ != GameStatus::InProgress) return AbilityResult::GameFinished;
	const RobotId id = state_.playerId();
	const auto result = state_.robot(id).useAbility(index, state_, id, target);
	updateStatus();
	return result;
}

bool Game::chooseInitialAbility(AbilityType type) {
	Robot& player = state_.robot(state_.playerId());
	if (status_ != GameStatus::InProgress || player.abilityCount() != 0 ||
		std::find(abilityTypes.begin(), abilityTypes.end(), type) == abilityTypes.end()) {
		return false;
	}
	player.addAbility(makeAbility(type, abilities_));
	return true;
}

int Game::pendingRankRewards() const {
	if (status_ == GameStatus::Defeat || status_ == GameStatus::Stopped) return 0;
	return state_.robot(state_.playerId()).rank() - lastRewardedRank_;
}

bool Game::chooseRankReward(AbilityType type) {
	if (pendingRankRewards() <= 0 ||
		std::find(abilityTypes.begin(), abilityTypes.end(), type) == abilityTypes.end()) {
		return false;
	}

	Robot& player = state_.robot(state_.playerId());
	if (!player.upgradeAbility(type)) {
		player.addAbility(makeAbility(type, abilities_));
	}
	++lastRewardedRank_;
	return true;
}

Game::Game(GameState initialState, int energyPerTurn, unsigned int seed, const AbilityConfig& abilities)
	: state_(std::move(initialState)), energyPerTurn_(energyPerTurn),
	lastRewardedRank_(state_.robot(state_.playerId()).rank()), abilities_(abilities), generator_(seed)
{
	if (energyPerTurn < 0) {
		throw std::invalid_argument("Energy restoration cannot be negative");
	}
	updateStatus();
}

ActionResult Game::executePlayerCommand(Command command) {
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
	if (!consumesTurn(result)) {
		return result;
	}

	state_.restoreEnergyForAll(energyPerTurn_);
	updateStatus();

	return result;
}

void Game::executeComputerTurn(RobotId id)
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
			state_.tryMove(id, direction);
			updateStatus();
			return;
		}
		const auto target = state_.robotAt(position.shifted(direction));
		if (target.has_value()
			&& (cur_robot.isEnemyOf(state_.robot(target.value())) 
			|| state_.robot(target.value()).needHeal())) {

			state_.tryMove(id, direction);
			updateStatus();
			return;
		}
	}
	for (const Direction direction : directions) {
		if (consumesTurn(state_.tryMove(id, direction))) {
			updateStatus();
			return;
		}
	}
	updateStatus();
}

bool Game::usePlayerItem(std::size_t index) {
	return status_ == GameStatus::InProgress && state_.robot(state_.playerId()).useItem(index);
}

void Game::beginRobotTurn(RobotId id) {
	if (status_ != GameStatus::InProgress) return;
	state_.robot(id).beginStatusTurn();
	if (id != state_.playerId()) useComputerAbility(id);
}

void Game::useComputerAbility(RobotId id) {
	Robot& robot = state_.robot(id);
	if (!robot.isAlive()) return;
	if (const auto heal = robot.abilityIndex(AbilityType::Heal); heal && robot.needHeal()
		&& robot.energy() >= robot.ability(*heal).energyCost()) {
		robot.useAbility(*heal, state_, id, std::nullopt);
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
	if (destination) robot.useAbility(*teleport, state_, id, destination);
}

void Game::finishRobotTurn(RobotId id) {
	if (status_ != GameStatus::InProgress) return;
	state_.robot(id).finishStatusTurn();
	updateStatus();
}

void Game::finishRound(const Config& config) {
	if (status_ != GameStatus::InProgress) return;
	state_.tickFactories(config);
	updateStatus();
}

void Game::updateStatus()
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
