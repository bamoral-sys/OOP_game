#ifndef OOP_SINGLE_LOG_FILE_H
#define OOP_SINGLE_LOG_FILE_H
#include "Settings.h"
#include <string>

struct SingleLogFile {
    static std::string path(LogLevel) { return "game.log"; }
};

#endif // OOP_SINGLE_LOG_FILE_H
