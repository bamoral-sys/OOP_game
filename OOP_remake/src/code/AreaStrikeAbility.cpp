#include "../headers/AbilityFactory.h"
#include "../headers/AreaStrikeAbility.h"
#include "../headers/GameState.h"
#include "../headers/OverloadStatus.h"
#include <algorithm>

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
    increaseUpgradeValue(config_.radius, config_.radiusUpgrade);
}
