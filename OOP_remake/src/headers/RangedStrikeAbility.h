#ifndef OOP_RANGED_STRIKE_ABILITY_H
#define OOP_RANGED_STRIKE_ABILITY_H
#include "IAbility.h"
#include "AbilityConfig.h"

class RangedStrikeAbility final : public IAbility {
public:
    explicit RangedStrikeAbility(AbilityConfig::RangedStrike config) : config_(config) {}
    AbilityType type() const override { return AbilityType::RangedStrike; }
    std::string_view name() const override { return "Ranged strike"; }
    int energyCost() const override { return config_.energyCost; }
    bool requiresTarget() const override { return true; }
    int damage() const { return config_.damage; }
    AbilityResult use(GameState& state, RobotId actor, std::optional<Position> target) override;
    void upgrade() override;

private:
    AbilityConfig::RangedStrike config_;
};

#endif // OOP_RANGED_STRIKE_ABILITY_H
