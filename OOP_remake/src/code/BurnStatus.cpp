#include "../headers/BurnStatus.h"
#include "../headers/GameState.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

BurnStatus::BurnStatus(int turns, int damage) : turns_(turns), damage_(damage) {
    if (turns <= 0 || damage <= 0) throw std::invalid_argument("Invalid burn settings");
}

bool BurnStatus::merge(const IStatus& other) {
    const auto& burn = dynamic_cast<const BurnStatus*>(&other);
    if (burn == nullptr) {
        return false;
    }
    turns_ += std::min(burn->turns(), std::numeric_limits<int>::max() - turns_);
    return true;
}

void BurnStatus::onTurnEnd(Robot& owner) {
    if (turns() == 0) {
        return;
    }
    if (!owner.isAlive()) {
        turns_ = 0;
        return;
    }
    owner.takeDamage(damage_);
    --turns_;
}
