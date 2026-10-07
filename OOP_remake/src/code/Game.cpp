#include "../headers/Game.h"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>

Game::Game(GameState initialState, int energyPerTurn, unsigned int seed)
	: state_(std::move(initialState)), energyPerTurn_(energyPerTurn), generator_(seed)
{
	if (energyPerTurn < 0) {
		throw std::invalid_argument("Energy restoration cannot be negative");
	}
	state_.playerId();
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
	const Robot cur_robot = state_.robot(id);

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
