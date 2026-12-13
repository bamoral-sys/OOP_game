#ifndef OOP_BATTLE_H
#define OOP_BATTLE_H

#include "GameState.h"
#include "AbilityFactory.h"
#include <random>
#include "IEventLog.h"

class Battle
{
public:
	explicit Battle(GameState initialState, int energyPerTurn,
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

    void setEventLog(IEventLog* log);
    bool upgradesDisabled() const { return noUpgrades_; }
    void setNoUpgrades(bool value) { noUpgrades_ = value; }
    Robot takePlayer() { return std::move(state_.robot(state_.playerId())); }
    void applyPlayerStatus(const StatusSpec& spec) { state_.robot(state_.playerId()).addStatus(spec.create()); }
private:
    IEventLog* log_ = nullptr;
    bool noUpgrades_ = false;
    void logAction(RobotId id, const std::string& action, ActionResult result);

    friend class SaveCodec;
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

