#include "../headers/SaveValidation.h"
#include <stdexcept>

using json = nlohmann::json;

namespace SaveValidation {
int number(const json& data, const char* key, int low, int high) {
    const auto& value = data.at(key);
    if (!value.is_number_integer() || value.get<long long>() < low || value.get<long long>() > high)
        throw std::runtime_error(std::string("Invalid integer: ") + key);
    return value.get<int>();
}
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
}
