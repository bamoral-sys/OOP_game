#ifndef OOP_SAVE_REPOSITORY_H
#define OOP_SAVE_REPOSITORY_H
#include <nlohmann/json.hpp>
#include <string>

class SaveRepository {
public:
    void save(const std::string& path, const nlohmann::json& snapshot) const;
    nlohmann::json load(const std::string& path) const;
};

#endif // OOP_SAVE_REPOSITORY_H
