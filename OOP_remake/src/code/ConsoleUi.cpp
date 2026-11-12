#include "../headers/ConsoleUi.h"

DisplayMode nextDisplayMode(DisplayMode current) {
    switch (current) {
    case DisplayMode::Standard: return DisplayMode::Enemies;
    case DisplayMode::Enemies: return DisplayMode::Walls;
    case DisplayMode::Walls: return DisplayMode::StatusCells;
    case DisplayMode::StatusCells: return DisplayMode::Standard;
    }
    return DisplayMode::Standard;
}

std::optional<std::size_t> ViewLayout::itemAt(int column, int row) const {
    for (const auto& button : inventoryButtons) {
        if (button.bounds.contains(column, row)) return button.slot;
    }
    return std::nullopt;
}

bool ScreenRect::contains(int column, int row) const {
    return width > 0 && height > 0 && column >= x && row >= y
        && static_cast<long long>(column) - x < width
        && static_cast<long long>(row) - y < height;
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
