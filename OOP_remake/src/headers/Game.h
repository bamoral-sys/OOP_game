#ifndef OOP_GAME_H
#define OOP_GAME_H

#include "GameState.h"
#include "Abilities.h"
#include <random>

class Game
{
public:
	explicit Game(GameState initialState, int energyPerTurn,
		unsigned int seed, const AbilityConfig& abilities);

	const GameState& state() const { return state_; }
	GameStatus status() const { return status_; }
	const AbilityConfig& abilityConfig() const { return abilities_; }
	
	ActionResult executePlayerCommand(Command command);
	AbilityResult executePlayerAbility(std::size_t index, std::optional<Position> target);
	bool chooseInitialAbility(AbilityType type);
	int pendingRankRewards() const;
	bool chooseRankReward(AbilityType type);
	void executeComputerTurn(RobotId id);
	void beginRobotTurn(RobotId id);
	void finishRobotTurn(RobotId id);
	bool usePlayerItem(std::size_t index);
	
	void finishRound(const Config& config);

private:
	void useComputerAbility(RobotId id);
	void updateStatus();

	GameState state_;
	GameStatus status_ = GameStatus::InProgress;
	int energyPerTurn_;
	int lastRewardedRank_;
	AbilityConfig abilities_;
	std::mt19937 generator_;
};

#endif 

