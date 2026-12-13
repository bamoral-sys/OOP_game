#ifndef OOP_FILE_PALETTE_H
#define OOP_FILE_PALETTE_H
#include "Config.h"

struct FilePalette {
    static VisualStyles styles(const Config& config) { return config.visuals(); }
};

#endif // OOP_FILE_PALETTE_H
