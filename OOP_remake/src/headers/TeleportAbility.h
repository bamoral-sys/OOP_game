#ifndef OOP_TELEPORT_ABILITY_H
#define OOP_TELEPORT_ABILITY_H
#include "IAbility.h"
#include "AbilityConfig.h"

class TeleportAbility final : public IAbility {
public:
    explicit TeleportAbility(AbilityConfig::Teleport config) : config_(config) {}
    AbilityType type() const override { return AbilityType::Teleport; }
    std::string_view name() const override { return "Teleport"; }
    int energyCost() const override { return config_.energyCost; }
    bool requiresTarget() const override { return true; }
    int cost() const { return energyCost(); }
    AbilityResult use(GameState& state, RobotId actor, std::optional<Position> target) override;
    void upgrade() override;

private:
    AbilityConfig::Teleport config_;
};

#endif // OOP_TELEPORT_ABILITY_H
