#ifndef OOP_LOGGER_TPP
#define OOP_LOGGER_TPP
#include "../headers/Logger.h"
#include <fstream>
#include <ctime>
#include <iomanip>

template<class FilePolicy>
void Logger<FilePolicy>::write(LogLevel level, const std::string& message) {
    const auto index = static_cast<std::size_t>(level);
    if (!settings_.enabled.at(index)) return;
    std::ofstream file(FilePolicy::path(level), std::ios::app);
    if (!file) { failed_ = true; return; }
    const char* names[] = {"PROGRAM", "GAME", "PROGRAM_ERROR", "GAME_ERROR"};
    const auto now = std::time(nullptr);
    std::tm local{};
    localtime_s(&local, &now);
    file << std::put_time(&local, "%Y-%m-%d %H:%M:%S") << " [" << names[index] << "] " << message << '\n';
    if (!file) failed_ = true;
}

#endif // OOP_LOGGER_TPP
