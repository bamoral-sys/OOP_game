#ifndef OOP_GAME_H
#define OOP_GAME_H
#include "Battle.h"
#include "FixedLevels.h"
#include "RandomLevels.h"
#include "EndlessLevels.h"
#include "IEventLog.h"
#include "SaveCodec.h"
#include "IGame.h"
#include "DifficultyRules.h"

template<class LevelStrategy>
class Game final : public IGame {
public:
    Game(Config config, Difficulty difficulty, IEventLog& log);

    Game(Config config, const nlohmann::json& data, IEventLog& log);

    void setStepCallback(StepCallback callback) override { stepCallback_ = std::move(callback); }
    const Battle& battle() const override { return *battle_; }
    GameStatus status() const override { return battle_->status(); }
    bool needsInitialAbility() const override {
        return battle_->state().robot(battle_->state().playerId()).abilityCount() == 0;
    }
    bool chooseAbility(AbilityType type) override;
    ActionResult execute(Command command) override;
    AbilityResult useAbility(std::size_t slot, std::optional<Position> target) override;
    bool useItem(std::size_t slot) override;
    nlohmann::json snapshot() const override;
    std::string description() const override;
private:
    void selectRules();
    void startLevel();
    bool ready();
    void beginTurn();
    void advance();
    void nextLevel();
    void notifyStep(std::optional<RobotId> actor);
    StepCallback stepCallback_;
    Config config_;
    LevelStrategy strategy_;
    Difficulty difficulty_ = Difficulty::Easy;
    DifficultyRules rules_;
    IEventLog& log_;
    std::mt19937 generator_;
    std::optional<Battle> battle_;
    std::size_t level_ = 0;
    int actionsUsed_ = 0;
    bool abilityUsed_ = false;
    bool turnStarted_ = false;
};

#include "../code/Game.tpp"

#endif // OOP_GAME_H
