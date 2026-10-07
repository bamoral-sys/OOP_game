#ifndef OOP_GAME_H
#define OOP_GAME_H

#include "GameState.h"
#include <random>

class Game
{
public:
	explicit Game(GameState initialState, int energyPerTurn,
		unsigned int seed);

	const GameState& state() const { return state_; }
	GameStatus status() const { return status_; }
	
	ActionResult executePlayerCommand(Command command);
	void executeComputerTurn(RobotId id);
	
	void finishRound(const Config& config);

private:
	void updateStatus();

	GameState state_;
	GameStatus status_ = GameStatus::InProgress;
	int energyPerTurn_;
	std::mt19937 generator_;
};

#endif 

