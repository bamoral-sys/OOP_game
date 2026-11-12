#ifndef OOP_CONFIG_H
#define OOP_CONFIG_H

#include "GameTypes.h"
#include "RankStats.h"
#include "Abilities.h"
#include <optional>
#include <random>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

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

struct Game_config {
	std::optional<unsigned int> seed{};
	int energy_per_turn{};
	int exp_per_kill{};
	int turn_delay{};
};
struct Player_config {
	int visionDistance{};
};

class Config {
public:
	explicit Config(const std::string& path) { read_config(path); }
	const std::vector<RankStats>& getStats(StatsType type) const;
	static unsigned int resolveSeed(const std::optional<unsigned int>& seed) { return seed ? *seed : std::random_device{}(); }

	const Field_config& getField() const {return field_; }
	const Spawn_config& getSpawn() const {return spawn_;}
	const Game_config& getGame() const {return game_;}
	const Factory_config& getFactory() const { return factory_; }
	const Player_config& getPlayer() const { return player_; }
	const AbilityConfig& getAbilities() const { return abilities_; }

private:
	void read_config(const std::string& path);

	void validate_data(const nlohmann::json& data);
	void validate_field(Field_config& field);
	void validate_spawn(Spawn_config& spawn);
	void validate_game(Game_config& game);

	std::vector<RankStats> read_stats(const nlohmann::json& array);
	static std::optional<unsigned int> read_seed(const nlohmann::json& value);
	static StatsType read_stats_type(const nlohmann::json& value);

	Field_config field_{};
	Spawn_config spawn_{};
	Game_config game_{};
	Factory_config factory_{};
	Player_config player_{};
	AbilityConfig abilities_{};

	std::vector<RankStats> standart_stats_{};
	std::vector<RankStats> player_stats_{};
};


#endif // OOP_CONFIG_H
