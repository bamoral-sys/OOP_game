#ifndef OOP_I_GAME_H
#define OOP_I_GAME_H
#include "Battle.h"
#include <nlohmann/json.hpp>
#include <functional>

class IGame {
public:
    using StepCallback = std::function<void(const Battle&, std::optional<RobotId>)>;
    virtual ~IGame() = default;
    virtual void setStepCallback(StepCallback callback) = 0;
    virtual const Battle& battle() const = 0;
    virtual GameStatus status() const = 0;
    virtual ActionResult execute(Command command) = 0;
    virtual AbilityResult useAbility(std::size_t slot, std::optional<Position> target) = 0;
    virtual bool useItem(std::size_t slot) = 0;
    virtual bool chooseAbility(AbilityType type) = 0;
    virtual bool needsInitialAbility() const = 0;
    virtual nlohmann::json snapshot() const = 0;
    virtual std::string description() const = 0;
};

#endif // OOP_I_GAME_H
