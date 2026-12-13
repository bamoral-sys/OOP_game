#ifndef OOP_UI_STATE_H
#define OOP_UI_STATE_H
#include "ConsoleUi.h"
#include <optional>

struct UiState {
    DisplayMode display = DisplayMode::Standard;
    std::size_t inventoryPage = 0;
    bool choosingItem = false;
    std::optional<bool> itemUsed;
};

#endif // OOP_UI_STATE_H
