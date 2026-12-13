#ifndef OOP_GAME_CONFIG_H
#define OOP_GAME_CONFIG_H
#include <optional>

struct Game_config {
	std::optional<unsigned int> seed{};
	int energy_per_turn{};
	int exp_per_kill{};
	int turn_delay{};
};

#endif // OOP_GAME_CONFIG_H
