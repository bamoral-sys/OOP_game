#ifndef OOP_I_EVENT_LOG_H
#define OOP_I_EVENT_LOG_H
#include "Settings.h"
#include <string>

class IEventLog {
public:
    virtual ~IEventLog() = default;
    virtual void write(LogLevel level, const std::string& message) = 0;
};

#endif // OOP_I_EVENT_LOG_H
