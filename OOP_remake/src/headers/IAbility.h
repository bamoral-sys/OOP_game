#ifndef OOP_IABILITY_H
#define OOP_IABILITY_H

#include "GameTypes.h"
#include "Position.h"

#include <optional>
#include <string_view>

class GameState;

enum class AbilityType {
    AreaStrike,
    RangedStrike,
    Heal,
    Teleport
};

enum class AbilityResult {
    Used,
    NotEnoughEnergy,
    InvalidTarget,
    OutOfRange,
    Blocked,
    InvalidIndex,
    NotImplemented,
    Overloaded,
    GameFinished,
    TurnLimit
};

class IAbility {
public:
    virtual ~IAbility() = 0;

    virtual AbilityType type() const = 0;
    virtual std::string_view name() const = 0;
    virtual int energyCost() const = 0;
    virtual bool requiresTarget() const = 0;

    virtual AbilityResult use(
        GameState& state,
        RobotId actor,
        std::optional<Position> target
    ) = 0;

    virtual void upgrade() = 0;
    int upgrades() const { return upgrades_; }
    void applyUpgrade();
protected:
    void increaseUpgradeValue(int& value, int step) const;
private:
    int upgrades_ = 0;
};

inline IAbility::~IAbility() = default;

#endif
