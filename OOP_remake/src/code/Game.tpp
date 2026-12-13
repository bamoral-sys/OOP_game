#ifndef OOP_GAME_TPP
#define OOP_GAME_TPP
#include "../headers/Game.h"
#include <algorithm>
#include <sstream>
#include <stdexcept>

template<class LevelStrategy>
Game<LevelStrategy>::Game(Config config, Difficulty difficulty, IEventLog& log)
    : config_(std::move(config)), difficulty_(difficulty), log_(log),
      generator_(Config::resolveSeed(config_.getGame().seed)) {
    strategy_.validate(config_, difficulty_);
    selectRules();
    startLevel();
    log_.write(LogLevel::Program, "New game. " + description());
}

template<class LevelStrategy>
Game<LevelStrategy>::Game(Config config, const nlohmann::json& data, IEventLog& log)
    : config_(std::move(config)), log_(log) {
    if (data.at("mode").get<int>() != static_cast<int>(LevelStrategy::mode)) throw std::runtime_error("Wrong strategy");
    if (!data.at("levelCount").is_number_integer() || data.at("levelCount").get<long long>() < 0
        || data.at("levelCount").get<std::size_t>() != strategy_.levelCount(config_)) throw std::runtime_error("Saved campaign length does not match the strategy");
    level_ = data.at("level").get<std::size_t>();
    if (level_ > 1000000000 || !strategy_.hasLevel(level_, config_)) throw std::runtime_error("Invalid level number");
    const int difficulty = data.at("difficulty").get<int>();
    if (difficulty < 0 || difficulty > 2) throw std::runtime_error("Invalid difficulty");
    difficulty_ = static_cast<Difficulty>(difficulty);
    strategy_.validate(config_, difficulty_);
    const auto& rules = data.at("rules");
    rules_ = {rules.at("oneAbility").get<bool>(), rules.at("randomStatus").get<bool>(),
        rules.at("keepStatuses").get<bool>(), rules.at("noUpgrades").get<bool>()};
    std::istringstream random(data.at("generator").get<std::string>());
    if (!(random >> generator_)) throw std::runtime_error("Invalid campaign generator");
    random >> std::ws;
    if (!random.eof()) throw std::runtime_error("Trailing generator data");
    battle_.emplace(SaveCodec::decodeBattle(data.at("battle"), config_));
    actionsUsed_ = data.at("actionsUsed").get<int>();
    abilityUsed_ = data.at("abilityUsed").get<bool>();
    turnStarted_ = data.at("turnStarted").get<bool>();
    const auto& player = battle_->state().robot(battle_->state().playerId());
    if ((battle_->status() != GameStatus::InProgress && !(battle_->status() == GameStatus::Victory && battle_->pendingRankRewards() > 0)) || actionsUsed_ < 0 || actionsUsed_ > player.speed()
        || (!turnStarted_ && (actionsUsed_ != 0 || abilityUsed_))) throw std::runtime_error("Invalid turn state");
    if (actionsUsed_ == player.speed() && battle_->pendingRankRewards() == 0)
        throw std::runtime_error("Completed player turn cannot wait for an action");
    if (player.abilityCount() == 0 && turnStarted_) throw std::runtime_error("Missing initial ability");
    battle_->setEventLog(&log_);
    battle_->setNoUpgrades(rules_.noUpgrades);
}

template<class LevelStrategy>
bool Game<LevelStrategy>::chooseAbility(AbilityType type) {
    bool chosen = needsInitialAbility() ? battle_->chooseInitialAbility(type) : battle_->chooseRankReward(type);
    if (chosen) advance();
    return chosen;
}

template<class LevelStrategy>
ActionResult Game<LevelStrategy>::execute(Command command) {
    if (!ready()) return ActionResult::NoEffect;
    const auto result = battle_->executePlayerCommand(command);
    if (consumesTurn(result)) ++actionsUsed_;
    advance();
    return result;
}

template<class LevelStrategy>
AbilityResult Game<LevelStrategy>::useAbility(std::size_t slot, std::optional<Position> target) {
    if (!ready()) return AbilityResult::GameFinished;
    if (rules_.oneAbility && abilityUsed_) {
        log_.write(LogLevel::GameError, "Only one ability use per turn is allowed");
        return AbilityResult::TurnLimit;
    }
    const auto result = battle_->executePlayerAbility(slot, target);
    if (result == AbilityResult::Used || result == AbilityResult::Overloaded) abilityUsed_ = true;
    advance();
    return result;
}

template<class LevelStrategy>
bool Game<LevelStrategy>::useItem(std::size_t slot) {
    if (!ready()) return false;
    return battle_->usePlayerItem(slot);
}

template<class LevelStrategy>
nlohmann::json Game<LevelStrategy>::snapshot() const {
    if (status() != GameStatus::InProgress && battle_->pendingRankRewards() == 0) throw std::runtime_error("Saving requires an active game");
    std::ostringstream random;
    random << generator_;
    return {{"version", 1}, {"mode", static_cast<int>(LevelStrategy::mode)}, {"config", config_.source()},
        {"levels", config_.levels()}, {"levelCount", strategy_.levelCount(config_)}, {"level", level_}, {"difficulty", static_cast<int>(difficulty_)},
        {"rules", {{"oneAbility", rules_.oneAbility}, {"randomStatus", rules_.randomStatus},
            {"keepStatuses", rules_.keepStatuses}, {"noUpgrades", rules_.noUpgrades}}},
        {"generator", random.str()}, {"actionsUsed", actionsUsed_}, {"abilityUsed", abilityUsed_},
        {"turnStarted", turnStarted_}, {"battle", SaveCodec::encodeBattle(*battle_)}};
}

template<class LevelStrategy>
std::string Game<LevelStrategy>::description() const {
    std::string text = "Level " + std::to_string(level_ + 1);
    if (rules_.oneAbility) text += " | one ability/turn";
    if (rules_.randomStatus) text += " | random status";
    if (rules_.keepStatuses) text += " | persistent statuses";
    if (rules_.noUpgrades) text += " | no upgrades";
    return text;
}

template<class LevelStrategy>
void Game<LevelStrategy>::selectRules() {
    if (difficulty_ == Difficulty::Easy) return;
    std::array<int, 4> choices{0, 1, 2, 3};
    std::shuffle(choices.begin(), choices.end(), generator_);
    const int count = difficulty_ == Difficulty::Hard ? 3 : 1;
    for (int i = 0; i < count; ++i) {
        switch (choices[i]) {
        case 0: rules_.oneAbility = true; break;
        case 1: rules_.randomStatus = true; break;
        case 2: rules_.keepStatuses = true; break;
        case 3: rules_.noUpgrades = true; break;
        }
    }
}

template<class LevelStrategy>
void Game<LevelStrategy>::startLevel() {
    const auto seed = generator_();
    auto state = strategy_.build(level_, config_, difficulty_, seed);
    battle_.emplace(std::move(state), config_.getGame().energy_per_turn, seed, config_.getAbilities());
    battle_->setEventLog(&log_);
    battle_->setNoUpgrades(rules_.noUpgrades);
    turnStarted_ = false;
    actionsUsed_ = 0;
    abilityUsed_ = false;
}

template<class LevelStrategy>
bool Game<LevelStrategy>::ready() {
    if (status() != GameStatus::InProgress || needsInitialAbility() || battle_->pendingRankRewards() > 0) return false;
    beginTurn();
    return true;
}

template<class LevelStrategy>
void Game<LevelStrategy>::beginTurn() {
    if (turnStarted_) return;
    if (rules_.randomStatus) {
        const StatusSpec pool[] = {{StatusTypes::Slow, 1, {}}, {StatusTypes::Overload, 0, {}},
            {StatusTypes::Fire, 2, {}, 3}, {StatusTypes::Shield, 10, {}}};
        battle_->applyPlayerStatus(pool[std::uniform_int_distribution<int>(0, 3)(generator_)]);
        log_.write(LogLevel::Game, "Random status applied to player");
    }
    battle_->beginRobotTurn(battle_->state().playerId());
    turnStarted_ = true;
}

template<class LevelStrategy>
void Game<LevelStrategy>::advance() {
    if (battle_->pendingRankRewards() > 0 || needsInitialAbility()) return;
    if (status() == GameStatus::Victory) {
        notifyStep(battle_->state().playerId());
        nextLevel();
        return;
    }
    if (status() != GameStatus::InProgress) return;
    const auto playerId = battle_->state().playerId();
    if (actionsUsed_ < battle_->state().robot(playerId).speed()) { beginTurn(); return; }
    notifyStep(playerId);
    battle_->finishRobotTurn(playerId);
    for (const auto id : battle_->state().robotIds()) {
        if (id == playerId || status() != GameStatus::InProgress) continue;
        const int energyBefore = battle_->state().robot(id).energy();
        const Position positionBefore = battle_->state().positionOf(id);
        battle_->beginRobotTurn(id);
        if (battle_->state().robot(id).energy() != energyBefore
            || !(battle_->state().positionOf(id) == positionBefore)) {
            notifyStep(id);
        }
        const int speed = battle_->state().robot(id).speed();
        for (int i = 0; i < speed && status() == GameStatus::InProgress; ++i) {
            battle_->executeComputerTurn(id);
            notifyStep(id);
        }
        battle_->finishRobotTurn(id);
    }
    const auto settings = config_.forLevel(level_, difficulty_, generator_());
    battle_->finishRound(settings);
    notifyStep(std::nullopt);
    actionsUsed_ = 0;
    abilityUsed_ = false;
    turnStarted_ = false;
    if (status() == GameStatus::Victory) { nextLevel(); return; }
    if (status() == GameStatus::InProgress) beginTurn();
}

template<class LevelStrategy>
void Game<LevelStrategy>::notifyStep(std::optional<RobotId> actor) {
    if (stepCallback_) stepCallback_(*battle_, actor);
}

template<class LevelStrategy>
void Game<LevelStrategy>::nextLevel() {
    if (!strategy_.hasLevel(level_ + 1, config_)) return;
    // Construct the next map before moving the player's owned abilities and inventory.
    const auto seed = generator_();
    auto state = strategy_.build(level_ + 1, config_, difficulty_, seed);
    auto player = battle_->takePlayer();
    player.prepareNextLevel(rules_.keepStatuses);
    state.replacePlayer(std::move(player));
    battle_.emplace(std::move(state), config_.getGame().energy_per_turn, seed, config_.getAbilities());
    ++level_;
    battle_->setEventLog(&log_);
    battle_->setNoUpgrades(rules_.noUpgrades);
    actionsUsed_ = 0;
    abilityUsed_ = false;
    turnStarted_ = false;
    log_.write(LogLevel::Game, "Next level. " + description());
    beginTurn();
}

#endif // OOP_GAME_TPP
