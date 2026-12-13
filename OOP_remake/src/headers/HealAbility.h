#ifndef OOP_HEAL_ABILITY_H
#define OOP_HEAL_ABILITY_H
#include "IAbility.h"
#include "AbilityConfig.h"

class HealAbility final : public IAbility {
public:
    explicit HealAbility(AbilityConfig::Heal config) : config_(config) {}
    AbilityType type() const override { return AbilityType::Heal; }
    std::string_view name() const override { return "Heal"; }
    int energyCost() const override { return config_.energyCost; }
    bool requiresTarget() const override { return false; }
    int healing() const { return config_.healing; }
    AbilityResult use(GameState& state, RobotId actor, std::optional<Position> target) override;
    void upgrade() override;

private:
    AbilityConfig::Heal config_;
};

#endif // OOP_HEAL_ABILITY_H
