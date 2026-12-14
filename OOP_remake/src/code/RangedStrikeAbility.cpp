#include "../headers/AbilityFactory.h"
#include "../headers/RangedStrikeAbility.h"
#include "../headers/GameState.h"
#include "../headers/BurnStatus.h"
#include <algorithm>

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
    increaseUpgradeValue(config_.damage, config_.damageUpgrade);
}
