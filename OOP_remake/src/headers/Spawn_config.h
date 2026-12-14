#ifndef OOP_SPAWN_CONFIG_H
#define OOP_SPAWN_CONFIG_H
#include "GameTypes.h"
#include <optional>
#include <vector>

struct Spawn_config {
	std::optional<unsigned int> seed{};

	int player_rank{};
	StatsType player_stats{};
	
	int allies_count{};
	int allies_rank{};
	StatsType ally_stats{};

	int hostile_count{};
	int hostile_rank{};
	StatsType hostile_stats{};
};

#endif // OOP_SPAWN_CONFIG_H
