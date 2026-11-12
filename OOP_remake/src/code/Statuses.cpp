#include "../headers/Statuses.h"
#include "../headers/GameState.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

bool StatusSpec::isValid() const {
    if (type != StatusTypes::Fire && damage != 0) return false;
    switch (type) {
    case StatusTypes::Slow:
    case StatusTypes::Shield: return amount > 0 && !item;
    case StatusTypes::Fire: return amount > 0 && damage > 0 && !item;
    case StatusTypes::Overload: return amount == 0 && !item;
    case StatusTypes::ItemDrop: return amount == 0 && item && item->isValid();
    }
    return false;
}

std::unique_ptr<IStatus> StatusSpec::create() const {
    if (!isValid()) throw std::invalid_argument("Invalid status specification");
    switch (type) {
    case StatusTypes::Slow: return std::make_unique<SlowStatus>(amount);
    case StatusTypes::Fire: return std::make_unique<BurnStatus>(amount, damage);
    case StatusTypes::Shield: return std::make_unique<ShieldStatus>(amount);
    case StatusTypes::Overload: return std::make_unique<OverloadStatus>();
    case StatusTypes::ItemDrop: return std::make_unique<ItemDropStatus>(*item);
    }
    throw std::invalid_argument("Unknown status type");
}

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

bool OverloadStatus::merge(const IStatus& other) {
    return other.type() == type();
}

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

ItemDropStatus::ItemDropStatus(Item item) : item_(item) {
    if (!item.isValid()) throw std::invalid_argument("Invalid item");
}

bool ItemDropStatus::merge(const IStatus& other) {
    // Каждая выдача хранится отдельно, чтобы сохранить все полученные предметы.
    return false;
}

void ItemDropStatus::onTurnEnd(Robot& /*owner*/) {
    // Предмет выдаётся один раз в onApply, окончание хода его не выдаёт повторно.
}

int ShieldStatus::absorb(int damage) {
    const int absorbed = std::min(damage, capacity_);
    capacity_ -= absorbed;
    return damage - absorbed;
}

void ItemDropStatus::onApply(GameState& state, RobotId owner) {
    if (consumed_) return;

    if (owner != state.playerId()) {
        consumed_ = true;
        return;
    }

    Robot& robot = state.robot(owner);
    if (!robot.isAlive()) {
        consumed_ = true;
        return;
    }

    consumed_ = robot.addItem(item_);
}
