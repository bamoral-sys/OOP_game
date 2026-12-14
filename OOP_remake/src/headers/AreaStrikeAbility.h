#ifndef OOP_AREA_STRIKE_ABILITY_H
#define OOP_AREA_STRIKE_ABILITY_H
#include "IAbility.h"
#include "AbilityConfig.h"

class AreaStrikeAbility final : public IAbility {
public:
    explicit AreaStrikeAbility(AbilityConfig::AreaStrike config) : config_(config) {}
    AbilityType type() const override { return AbilityType::AreaStrike; }
    std::string_view name() const override { return "Area strike"; }
    int energyCost() const override { return config_.energyCost; }
    bool requiresTarget() const override { return false; }
    int radius() const { return config_.radius; }
    AbilityResult use(GameState& state, RobotId actor, std::optional<Position> target) override;
    void upgrade() override;

private:
    AbilityConfig::AreaStrike config_;
};

#endif // OOP_AREA_STRIKE_ABILITY_H
