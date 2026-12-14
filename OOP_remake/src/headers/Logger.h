#ifndef OOP_LOGGER_H
#define OOP_LOGGER_H
#include "IEventLog.h"
#include "LogSettings.h"

template<class FilePolicy>
class Logger final : public IEventLog {
public:
    explicit Logger(LogSettings settings) : settings_(settings) {}
    void write(LogLevel level, const std::string& message) override;
    bool failed() const { return failed_; }
private:
    LogSettings settings_;
    bool failed_ = false;
};

#include "../code/Logger.tpp"

#endif // OOP_LOGGER_H
