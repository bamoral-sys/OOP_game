#include "../headers/SlowStatus.h"
#include "../headers/GameState.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

SlowStatus::SlowStatus(int turns) : turns_(turns) {
    if (turns <= 0) throw std::invalid_argument("Invalid turns");
}

bool SlowStatus::merge(const IStatus& other) {
    const auto* slow = dynamic_cast<const SlowStatus*>(&other);
    if (slow == nullptr) {
        return false;
    }
    turns_ += slow->turns();
    return true;
}

void SlowStatus::onTurnEnd(Robot& /*owner*/) {
    if (turns_ > 0) --turns_;
}
