#ifndef OOP_VIEW_LAYOUT_H
#define OOP_VIEW_LAYOUT_H
#include "Position.h"
#include <optional>
#include <vector>
#include "ScreenRect.h"
#include "SlotButton.h"

struct ViewLayout {
    ScreenRect map;
    Position camera{0, 0};
    int cellSize = 2;
    std::vector<SlotButton> abilityButtons;
    std::vector<SlotButton> inventoryButtons;
    std::optional<Position> mapCellAt(int column, int row) const;
    std::optional<std::size_t> abilityAt(int column, int row) const;
    std::optional<std::size_t> itemAt(int column, int row) const;
};

#endif // OOP_VIEW_LAYOUT_H
