#ifndef OOP_STANDARD_PALETTE_H
#define OOP_STANDARD_PALETTE_H
#include "Config.h"

struct StandardPalette {
    static VisualStyles styles(const Config&) { return {}; }
};

#endif // OOP_STANDARD_PALETTE_H
