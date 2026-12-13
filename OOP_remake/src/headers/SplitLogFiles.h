#ifndef OOP_SPLIT_LOG_FILES_H
#define OOP_SPLIT_LOG_FILES_H
#include "Settings.h"
#include <string>

struct SplitLogFiles {
    static std::string path(LogLevel level);
};

#endif // OOP_SPLIT_LOG_FILES_H
