#include "../headers/Inventory.h"
#include "../headers/Robot.h"

bool Inventory::add(Item item) {
    if (!item.isValid()) return false;
    items_.push_back(item);
    return true;
}

bool Inventory::use(std::size_t index, Robot& robot) {
    if (index >= items_.size() || !robot.isAlive()) return false;

    const Item& item = items_[index];
    switch (item.type) {
    case ItemType::Health:
        if (!robot.needHeal()) return false;
        robot.heal(item.amount);
        break;
    case ItemType::Energy:
        if (robot.energy() == robot.maxEnergy()) return false;
        robot.restoreEnergy(item.amount);
        break;
    case ItemType::AttackBoost:
        robot.boostAttack(item.amount, item.duration);
        break;
    }
    items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(index));
    return true;
}
