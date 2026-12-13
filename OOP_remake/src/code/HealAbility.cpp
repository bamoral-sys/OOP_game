#include "../headers/HealAbility.h"
#include "../headers/GameState.h"
#include "../headers/ShieldStatus.h"
#include <algorithm>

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
    increaseUpgradeValue(config_.healing, config_.healingUpgrade);
}
