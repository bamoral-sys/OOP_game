#pragma once
#include "GameTypes.h"
#include "Position.h"
#include <optional>
#include <vector>

enum class DisplayMode { Standard, Enemies, Walls, StatusCells };
DisplayMode nextDisplayMode(DisplayMode current);
inline constexpr std::size_t inventoryPageSize = 9;

struct UiState {
    DisplayMode display = DisplayMode::Standard;
    std::size_t inventoryPage = 0;
    bool choosingItem = false;
    std::optional<bool> itemUsed;
};

enum class InputKind { 
    None, 
    Command, 

    Click, 
    Confirm, 
    Cancel, 
    Resize, 
    CycleDisplay,
    Digit,
    ToggleInventory,
    PreviousInventoryPage,
    NextInventoryPage };

struct InputEvent {
    InputKind kind = InputKind::None;
    Command command = Command::None;
    int slot = -1;
    int x = 0;
    int y = 0;
};

struct ScreenRect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;
    bool contains(int column, int row) const;
};

struct SlotButton {
    ScreenRect bounds;
    std::size_t slot;
};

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
