#include "../headers/ShieldStatus.h"
#include "../headers/GameState.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

ShieldStatus::ShieldStatus(int capacity) : capacity_(capacity) {
    if (capacity <= 0) throw std::invalid_argument("Invalid capacity");
}

bool ShieldStatus::merge(const IStatus& other) {
    const auto& shield = dynamic_cast<const ShieldStatus*>(&other);
    if (shield == nullptr) {
        return false;
    }
    capacity_ += std::min(shield->capacity(), std::numeric_limits<int>::max() - capacity_);
    return true;
}

int ShieldStatus::absorb(int damage) {
    const int absorbed = std::min(damage, capacity_);
    capacity_ -= absorbed;
    return damage - absorbed;
}
