#include "../headers/AbilityFactory.h"
#include "../headers/TeleportAbility.h"
#include "../headers/GameState.h"
#include <algorithm>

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
