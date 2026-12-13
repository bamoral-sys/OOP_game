#include "../headers/IAbility.h"
#include <algorithm>
#include <limits>

void IAbility::increaseUpgradeValue(int& value, int step) const {
    value += std::min(step, std::numeric_limits<int>::max() - value);
}

void IAbility::applyUpgrade() {
    upgrade();
    ++upgrades_;
}
