#include "../headers/Abilities.h"
#include "../headers/GameState.h"
#include <algorithm>
#include <cstdlib>
#include <limits>
#include <stdexcept>

namespace {
void increase(int& value, int step) {
    value += std::min(step, std::numeric_limits<int>::max() - value);
}
}

bool isWithinAbilityRange(Position origin, Position target, int radius) {
    return radius >= 0
        && std::abs(static_cast<long long>(origin.x()) - target.x()) <= radius
        && std::abs(static_cast<long long>(origin.y()) - target.y()) <= radius;
}

std::unique_ptr<IAbility> makeAbility(AbilityType type, const AbilityConfig& config) {
    switch (type) {
    case AbilityType::AreaStrike: return std::make_unique<AreaStrikeAbility>(config.areaStrike);
    case AbilityType::RangedStrike: return std::make_unique<RangedStrikeAbility>(config.rangedStrike);
    case AbilityType::Heal: return std::make_unique<HealAbility>(config.heal);
    case AbilityType::Teleport: return std::make_unique<TeleportAbility>(config.teleport);
    }
    throw std::invalid_argument("Unknown ability type");
}

AbilityResult AreaStrikeAbility::use(GameState& state, RobotId actor, std::optional<Position> /*target*/) {
    Robot& attacker = state.robot(actor);
    if (!attacker.isAlive()) return AbilityResult::InvalidTarget;
    if (!attacker.spendEnergy(energyCost())) return AbilityResult::NotEnoughEnergy;

    const Position origin = state.positionOf(actor);
    for (const RobotId id : state.robotIds()) {
        if (id == actor || !isWithinAbilityRange(origin, state.positionOf(id), radius())) continue;

        Robot& target = state.robot(id);
        state.interactWithRobot(attacker, target, config_.damage);
        if (target.isAlive()) target.addStatus(std::make_unique<OverloadStatus>());
    }
    return AbilityResult::Used;
}

void AreaStrikeAbility::upgrade() {
    increase(config_.radius, config_.radiusUpgrade);
}

AbilityResult RangedStrikeAbility::use(GameState& state, RobotId actor, std::optional<Position> target) {
    Robot& attacker = state.robot(actor);
    if (!attacker.isAlive() || !target || !state.field().isInside(*target)) {
        return AbilityResult::InvalidTarget;
    }
    if (!isWithinAbilityRange(state.positionOf(actor), *target, config_.radius)) {
        return AbilityResult::OutOfRange;
    }

    const auto targetId = state.robotAt(*target);
    if (!targetId || *targetId == actor) return AbilityResult::InvalidTarget;
    Robot& defender = state.robot(*targetId);
    if (!attacker.spendEnergy(energyCost())) return AbilityResult::NotEnoughEnergy;

    state.interactWithRobot(attacker, defender, damage());
    if (defender.isAlive()) {
        defender.addStatus(std::make_unique<BurnStatus>(config_.burnTurns, config_.burnDamage));
    }
    return AbilityResult::Used;
}

void RangedStrikeAbility::upgrade() {
    increase(config_.damage, config_.damageUpgrade);
}

AbilityResult HealAbility::use(GameState& state, RobotId actor, std::optional<Position> /*target*/) {
    Robot& robot = state.robot(actor);
    if (!robot.isAlive()) return AbilityResult::InvalidTarget;
    if (!robot.spendEnergy(energyCost())) return AbilityResult::NotEnoughEnergy;

    const int excess = healing() - (robot.maxHealth() - robot.health());
    robot.heal(healing());
    if (excess > 0) robot.addStatus(std::make_unique<ShieldStatus>(excess));
    return AbilityResult::Used;
}

void HealAbility::upgrade() {
    increase(config_.healing, config_.healingUpgrade);
}

AbilityResult TeleportAbility::use(GameState& state, RobotId actor, std::optional<Position> target) {
    Robot& robot = state.robot(actor);
    if (!robot.isAlive() || !target || !state.field().isInside(*target)) {
        return AbilityResult::InvalidTarget;
    }
    if (!isWithinAbilityRange(state.positionOf(actor), *target, config_.radius)) {
        return AbilityResult::OutOfRange;
    }
    if (robot.movementSlowed() || !state.canTeleportTo(*target)) return AbilityResult::Blocked;
    if (!robot.spendEnergy(energyCost())) return AbilityResult::NotEnoughEnergy;

    state.teleportRobot(actor, *target);
    return AbilityResult::Used;
}

void TeleportAbility::upgrade() {
    config_.energyCost -= std::min(config_.energyDiscount,
        config_.energyCost - config_.minimumEnergyCost);
}
