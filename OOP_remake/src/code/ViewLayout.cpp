#include "../headers/ViewLayout.h"

std::optional<std::size_t> ViewLayout::itemAt(int column, int row) const {
    for (const auto& button : inventoryButtons) {
        if (button.bounds.contains(column, row)) return button.slot;
    }
    return std::nullopt;
}

std::optional<Position> ViewLayout::mapCellAt(int column, int row) const {
    if (cellSize <= 0 || !map.contains(column, row)) return std::nullopt;
    return camera.shifted((column - map.x) / cellSize, (row - map.y) / cellSize);
}

std::optional<std::size_t> ViewLayout::abilityAt(int column, int row) const {
    for (const auto& button : abilityButtons) {
        if (button.bounds.contains(column, row)) return button.slot;
    }
    return std::nullopt;
}
