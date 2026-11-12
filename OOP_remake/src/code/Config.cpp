#include "../headers/Config.h"
#include <fstream>
#include <limits>
#include <random>
#include <utility>
#include <stdexcept>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

const std::vector<RankStats>& Config::getStats(StatsType type) const {
	switch (type) {
	case StatsType::Standart: return standart_stats_;
	case StatsType::Player: return player_stats_;
	default: throw std::invalid_argument("Unknown stats type");
	}
}

std::optional<unsigned int> Config::read_seed(const json& value) {
	if (value.is_null()) {
		return std::nullopt;
	}
	if (!value.is_number_integer() ||
		(!value.is_number_unsigned() && value.get<long long>() < 0) ||
		value.get<unsigned long long>() > std::numeric_limits<unsigned int>::max()) {
		throw std::out_of_range("Seed must be an unsigned integer");
	}
	return value.get<unsigned int>();
}

StatsType Config::read_stats_type(const json& value) {
	const auto name = value.get<std::string>();
	if (name == "default") {
		return StatsType::Standart;
	}
	if (name == "player") {
		return StatsType::Player;
	}
	throw std::invalid_argument("Invalid statsProfile: " + name);
}

void Config::read_config(const std::string& path) {
	std::ifstream file(path);

	if (!file.is_open()) {
		throw std::runtime_error("Cannot open config: " + path);
	}
	json data;
	file >> data;

	validate_data(data);
}

void Config::validate_data(const json& data) {
	const auto& abilities = data.at("abilities");
	const auto readAbilityValue = [&](const char* ability, const char* key) {
		const auto& value = abilities.at(ability).at(key);
		if (!value.is_number_integer() || value <= 0 ||
			value > std::numeric_limits<int>::max()) {
			throw std::out_of_range(std::string("Invalid ability setting: ") + ability + "." + key);
		}
		return value.get<int>();
	};
	abilities_.areaStrike = {
		readAbilityValue("areaStrike", "energyCost"), readAbilityValue("areaStrike", "radius"),
		readAbilityValue("areaStrike", "damage"), readAbilityValue("areaStrike", "radiusUpgrade")
	};
	abilities_.rangedStrike = {
		readAbilityValue("rangedStrike", "energyCost"), readAbilityValue("rangedStrike", "radius"),
		readAbilityValue("rangedStrike", "damage"), readAbilityValue("rangedStrike", "damageUpgrade"),
		readAbilityValue("rangedStrike", "burnTurns"), readAbilityValue("rangedStrike", "burnDamage")
	};

	abilities_.heal = {
		readAbilityValue("heal", "energyCost"), readAbilityValue("heal", "healing"),
		readAbilityValue("heal", "healingUpgrade")
	};
	abilities_.teleport = {
		readAbilityValue("teleport", "energyCost"), readAbilityValue("teleport", "radius"),
		readAbilityValue("teleport", "energyDiscount"), readAbilityValue("teleport", "minimumEnergyCost")
	};
	if (abilities_.teleport.minimumEnergyCost > abilities_.teleport.energyCost) {
		throw std::out_of_range("Teleport minimumEnergyCost exceeds energyCost");
	}

// _________________ stats config _____________________
	const auto& profiles = data.at("robots").at("statsProfiles");
	standart_stats_ = read_stats(profiles.at("default"));
	player_stats_ = read_stats(profiles.at("player"));

// ________________ field config ___________________
	Field_config field_tmp{};
	const auto& field_data = data.at("field");
	field_tmp.field_width = 
		field_data.at("width").get<int>();
	field_tmp.field_height = 
		field_data.at("height").get<int>();
	field_tmp.field_min_width = 
		field_data.at("limits").at("minWidth").get<int>();
	field_tmp.field_max_width = 
		field_data.at("limits").at("maxWidth").get<int>();
	field_tmp.field_min_height =
		field_data.at("limits").at("minHeight").get<int>();
	field_tmp.field_max_height =
		field_data.at("limits").at("maxHeight").get<int>();

	field_tmp.seed = read_seed(field_data.at("generation").at("seed"));

	field_tmp.field_wall_percent =
		field_data.at("generation").at("wallPercent").get<int>();
	
	const auto& array = field_data.at("generation").at("hardPercent");
	for (const auto& elem : array) {
		field_tmp.field_hard_percent.emplace_back(static_cast<int>(elem));
	}

	validate_field(field_tmp);

// __________spawn config_________________
	Spawn_config spawn_tmp{};
	
	spawn_tmp.seed = read_seed(data.at("spawn").at("seed"));

	spawn_tmp.player_rank = 
		data.at("spawn").at("player").at("rank").get<int>();
	
	spawn_tmp.player_stats = read_stats_type(data.at("spawn").at("player").at("statsProfile"));

	spawn_tmp.allies_count =
		data.at("spawn").at("allies").at("count").get<int>();
	spawn_tmp.allies_rank =
		data.at("spawn").at("allies").at("rank").get<int>();

	spawn_tmp.ally_stats = read_stats_type(data.at("spawn").at("allies").at("statsProfile"));

	spawn_tmp.hostile_count =
		data.at("spawn").at("enemies").at("count").get<int>();
	spawn_tmp.hostile_rank =
		data.at("spawn").at("enemies").at("rank").get<int>();
	
	spawn_tmp.hostile_stats = read_stats_type(data.at("spawn").at("enemies").at("statsProfile"));

	validate_spawn(spawn_tmp);
	
	const auto& f = data.at("factory");
	factory_.seed = read_seed(f.at("seed"));
	factory_.allies_count = f.at("alliesCount").get<int>();
	factory_.hostile_count = f.at("enemiesCount").get<int>();
	factory_.health = f.at("health").get<int>();
	factory_.ticks_to_spawn = f.at("ticksToSpawn").get<int>();
	factory_.size = f.at("size").get<int>();
	factory_.robot_rank = f.at("robotRank").get<int>();
	factory_.stats = read_stats_type(f.at("statsProfile"));
	if (factory_.allies_count < 0 || factory_.hostile_count < 0 || factory_.health <= 0 ||
		factory_.ticks_to_spawn <= 0 || factory_.size <= 0 ||
		factory_.size > field_.field_width - 2 || factory_.size > field_.field_height - 2 ||
		factory_.robot_rank <= 0 || static_cast<std::size_t>(factory_.robot_rank) > getStats(factory_.stats).size()) {
		throw std::out_of_range("Invalid factory settings");
	}
//______________game config____________________
	Game_config game_tmp{};

	game_tmp.seed = read_seed(data.at("game").at("computerSeed"));

	game_tmp.energy_per_turn =
		data.at("game").at("energyPerTurn").get<int>();
	game_tmp.exp_per_kill =
		data.at("game").at("experiencePerKill").get<int>();
	game_tmp.turn_delay =
		data.at("game").at("turnDelayMs").get<int>();

	validate_game(game_tmp);

// ________________player config__________________

	Player_config player_tmp{};
	player_tmp.visionDistance = data.at("player").at("visionDistance").get<int>();
	player_ = player_tmp;
}

void Config::validate_field(Field_config& field) {
	if (field.field_max_width < 0 || field.field_max_height < 0 ||
		field.field_min_width < 3 || field.field_min_height < 3 ||
		field.field_min_width > field.field_max_width ||
		field.field_min_height > field.field_max_height) {
		throw std::out_of_range("invalid limits for field");
	}
	if (field.field_width > field.field_max_width)
		field.field_width = field.field_max_width;
	else if (field.field_width < field.field_min_width)
		field.field_width = field.field_min_width;
	if (field.field_height > field.field_max_height)
		field.field_height = field.field_max_height;
	else if (field.field_height < field.field_min_height)
		field.field_height = field.field_min_height;

	
	if (field.field_wall_percent < 0 || field.field_wall_percent >= 100) {
		throw std::invalid_argument("Wall percentage must be in [0, 99]");
	}
	int summ = 0;
	for (auto elem : field.field_hard_percent) {
		summ += elem;
		if (elem < 0 || elem >= 100 || summ >= 100 || field.field_wall_percent + summ > 100) {
			throw std::invalid_argument(
				"Wall percentage must be in [0, 99], "
				"hard percentage in [0, 100], "
				"and their sum at most 100");
		}
	}
	field_ = std::move(field);
}

void Config::validate_spawn(Spawn_config& spawn) {
	const auto valid_rank = [this](int rank, StatsType profile) {
		const auto& stats = profile == StatsType::Player ? player_stats_ : standart_stats_;
		return rank > 0 && static_cast<std::size_t>(rank) <= stats.size();
	};
	if (spawn.allies_count < 0) {
		throw std::out_of_range("Invalid allies count");
	}
	if (spawn.hostile_count < 0) {
		throw std::out_of_range("Invalid hostile count");
	}
	if (!valid_rank(spawn.allies_rank, spawn.ally_stats)) {
		throw std::out_of_range("Invalid ally rank");
	}
	if (!valid_rank(spawn.hostile_rank, spawn.hostile_stats)) {
		throw std::out_of_range("Invalid enemy rank");
	}
	if (!valid_rank(spawn.player_rank, spawn.player_stats)) {
		throw std::out_of_range("Invalid player rank");
	}
	spawn_ = spawn;
}

void Config::validate_game(Game_config& game) {
	if (game.energy_per_turn < 0 || game.exp_per_kill < 0 || game.turn_delay < 0) {
		throw std::out_of_range("Game settings cannot be negative");
	}
	game_ = game;
}

std::vector<RankStats> Config::read_stats(const json& array) {
	if (!array.is_array() || array.empty()) {
		throw std::runtime_error("Stats profile must be a non-empty array");
	}

	std::vector<RankStats> result;

	for (const auto& item : array) {
		const int expectedRank = static_cast<int>(result.size()) + 1;

		if (item.at("rank").get<int>() != expectedRank) {
			throw std::invalid_argument("Invalid rank sequence");
		}
		result.push_back(RankStats{
			item.at("maxHealth").get<int>(),
			item.at("maxEnergy").get<int>(),
			item.at("attack").get<int>(),
			item.at("speed").get<int>(),
			item.at("experienceToNextRank").get<int>()
		});
		const auto& stats = result.back();
		const bool lastRank = result.size() == array.size();
		if (stats.maxHealth <= 0 || stats.maxEnergy <= 0 || stats.attack <= 0 ||
			stats.speed <= 0 || (lastRank ? stats.experienceToNextRank != 0 : stats.experienceToNextRank <= 0)) {
			throw std::out_of_range("Invalid rank characteristics");
		}
		if (result.size() > 1) {
			const auto& previous = result[result.size() - 2];
			if (stats.maxHealth < previous.maxHealth || stats.maxEnergy < previous.maxEnergy) {
				throw std::out_of_range("Health and energy cannot decrease with rank");
			}
		}
	}
	return result;
}
