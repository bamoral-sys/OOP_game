#pragma once
#include "IAbility.h"
#include <array>
#include <memory>

inline constexpr std::array abilityTypes{
    AbilityType::AreaStrike, AbilityType::RangedStrike,
    AbilityType::Heal, AbilityType::Teleport
};

bool isWithinAbilityRange(Position origin, Position target, int radius);

struct AbilityConfig {
    struct AreaStrike {
        int energyCost, radius, damage, radiusUpgrade;
    } areaStrike;
    struct RangedStrike {
        int energyCost, radius, damage, damageUpgrade, burnTurns, burnDamage;

    } rangedStrike;
    struct Heal {
        int energyCost, healing, healingUpgrade;
    } heal;
    struct Teleport {
        int energyCost, radius, energyDiscount, minimumEnergyCost;
    } teleport;
};

std::unique_ptr<IAbility> makeAbility(AbilityType type, const AbilityConfig& config);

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
