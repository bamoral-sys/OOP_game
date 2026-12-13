#include "../headers/ItemDropStatus.h"
#include "../headers/GameState.h"
#include <algorithm>
#include <limits>
#include <stdexcept>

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
