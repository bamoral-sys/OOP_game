#include "../headers/Item.h"

std::string_view Item::name() const {
    switch (type) {
    case ItemType::Health: return "Health kit";
    case ItemType::Energy: return "Energy cell";
    case ItemType::AttackBoost: return "Attack boost";
    }
    return "Unknown";
}

bool Item::isValid() const {
    if (amount <= 0) return false;
    switch (type) {
    case ItemType::Health:
    case ItemType::Energy: return duration == 0;
    case ItemType::AttackBoost: return duration > 0;
    }
    return false;
}
