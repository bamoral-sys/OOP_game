#ifndef OOP_FACTORY_CONFIG_H
#define OOP_FACTORY_CONFIG_H
#include "GameTypes.h"
#include <optional>
#include <vector>

struct Factory_config {
	std::optional<unsigned int> seed{};
	int allies_count = 0;
	int hostile_count = 0;
	int health = 100;
	int ticks_to_spawn = 5;
	int size = 2;
	int robot_rank = 1;
	StatsType stats = StatsType::Standart;
};

#endif // OOP_FACTORY_CONFIG_H
