#ifndef OOP_SLOT_BUTTON_H
#define OOP_SLOT_BUTTON_H
#include <cstddef>
#include "ScreenRect.h"

struct SlotButton {
    ScreenRect bounds;
    std::size_t slot;
};

#endif // OOP_SLOT_BUTTON_H
