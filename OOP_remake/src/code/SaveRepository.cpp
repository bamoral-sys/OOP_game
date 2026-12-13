#include "../headers/SaveRepository.h"
#include "../headers/SaveValidation.h"
#include <filesystem>
#include <fstream>
#include <atomic>
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

using json = nlohmann::json;
using SaveValidation::number;
using SaveValidation::require;

void SaveRepository::save(const std::string& path, const json& snapshot) const {
    static std::atomic<unsigned long> sequence{0};
    const std::string temporary = path + ".tmp." + std::to_string(GetCurrentProcessId())
        + "." + std::to_string(sequence.fetch_add(1));
    try {
        std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
        if (!file) throw std::runtime_error("Cannot create save file");
        file << snapshot.dump(2);
        file.flush();
        if (!file) throw std::runtime_error("Cannot write save file");
        file.close();
        if (!file) throw std::runtime_error("Cannot close save file");
        if (!MoveFileExA(temporary.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("Cannot replace save file, Windows error " + std::to_string(GetLastError()));
    } catch (...) {
        std::error_code error;
        std::filesystem::remove(temporary, error);
        throw;
    }
}

json SaveRepository::load(const std::string& path) const {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) throw std::runtime_error("Save file does not exist or cannot be opened");
    if (file.tellg() < 0 || file.tellg() > 32 * 1024 * 1024) throw std::runtime_error("Save file is too large");
    file.seekg(0);
    json data;
    file >> data;
    file >> std::ws;
    require(file.eof(), "Unexpected data after save");
    require(number(data, "version", 1, 1) == 1, "Unsupported save version");
    number(data, "mode", 0, 2);
    number(data, "level", 0, 1000000000);
    number(data, "difficulty", 0, 2);
    number(data, "actionsUsed", 0, 1000);
    return data;
}
