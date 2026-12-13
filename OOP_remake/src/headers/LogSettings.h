#ifndef OOP_LOG_SETTINGS_H
#define OOP_LOG_SETTINGS_H
#include <array>

struct LogSettings {
    std::array<bool, 4> enabled{true, true, true, true};
    bool splitFiles = false;
};

#endif // OOP_LOG_SETTINGS_H
