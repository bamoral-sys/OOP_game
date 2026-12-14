#ifndef OOP_SAVE_VALIDATION_H
#define OOP_SAVE_VALIDATION_H
#include <nlohmann/json.hpp>

namespace SaveValidation {
int number(const nlohmann::json& data, const char* key, int low, int high);
void require(bool condition, const char* message);
}

#endif // OOP_SAVE_VALIDATION_H
