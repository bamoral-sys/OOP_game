#include "../headers/SplitLogFiles.h"

std::string SplitLogFiles::path(LogLevel level) {
    if (level == LogLevel::ProgramError || level == LogLevel::GameError) {
        return "errors.log";
    }
    return "information.log";
}
