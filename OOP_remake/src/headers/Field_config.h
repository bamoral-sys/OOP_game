#ifndef OOP_FIELD_CONFIG_H
#define OOP_FIELD_CONFIG_H
#include <optional>
#include <vector>

struct Field_config {
	int field_width{};
	int field_height{};
	int field_max_height{};
	int field_max_width{};
	int field_min_height{};
	int field_min_width{};
	int field_wall_percent{};
	std::vector<int> field_hard_percent{};
	std::optional<unsigned int> seed{};
};

#endif // OOP_FIELD_CONFIG_H
