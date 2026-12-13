#ifndef OOP_CONSOLE_UI_H
#define OOP_CONSOLE_UI_H
#include "GameTypes.h"

enum class DisplayMode { Standard, Enemies, Walls, StatusCells };
DisplayMode nextDisplayMode(DisplayMode current);
inline constexpr std::size_t inventoryPageSize = 9;

enum class InputKind { 
    Save,
    Load,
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

#endif // OOP_CONSOLE_UI_H
