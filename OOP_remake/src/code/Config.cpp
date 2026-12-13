#include "../headers/Config.h"
#include <fstream>
#include <algorithm>
#include <limits>
#include <random>
#include <utility>
#include <stdexcept>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace {
void validateIntegerValues(const json& value) {
    if (value.is_number_float()) throw std::invalid_argument("Settings must use integer numbers");
    if (value.is_array() || value.is_object()) {
        for (const auto& child : value) validateIntegerValues(child);
    }
}
}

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
    file >> std::ws;
    if (!file.eof()) throw std::runtime_error("Unexpected data after config");

	validate_data(data);
	source_ = data;
}

void Config::validate_data(const json& data) {
    validateIntegerValues(data);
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
	if (field.field_max_width > 200 || field.field_max_height > 200 || field.field_max_width < 0 || field.field_max_height < 0 ||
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

namespace {
nlohmann::json readSettingsFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("Cannot open " + path);
    nlohmann::json data;
    file >> data;
    file >> std::ws;
    if (!file.eof()) throw std::runtime_error("Unexpected data after settings");
    validateIntegerValues(data);
    return data;
}

std::map<std::string, std::string> defaultControls() {
    return {{"up", "w"}, {"down", "s"}, {"left", "a"}, {"right", "d"},
        {"wait", "SPACE"}, {"menu", "q"}, {"save", "F5"}, {"load", "F9"},
        {"confirm", "ENTER"}, {"cancel", "ESC"}, {"view", "v"},
        {"inventory", "i"}, {"previous", "["}, {"next", "]"},
        {"slot1", "1"}, {"slot2", "2"}, {"slot3", "3"},
        {"slot4", "4"}, {"slot5", "5"}, {"slot6", "6"},
        {"slot7", "7"}, {"slot8", "8"}, {"slot9", "9"}};
}

bool validKey(const std::string& key) {
    if (key.size() == 1) return key[0] >= 33 && key[0] <= 126 && !(key[0] >= 'A' && key[0] <= 'Z');
    return key == "SPACE" || key == "ENTER" || key == "ESC" || key == "UP"
        || key == "DOWN" || key == "LEFT" || key == "RIGHT" || key == "F5" || key == "F9";
}
}

void Config::readControls(const std::string& path) {
    controls_ = defaultControls();
    try {
        const auto data = readSettingsFile(path);
        if (!data.is_array() || data.size() != controls_.size()) throw std::runtime_error("Incomplete command list");
        std::map<std::string, std::string> candidate;
        std::vector<std::string> keys;
        for (const auto& entry : data) {
            const auto command = entry.at("command").get<std::string>();
            const auto key = entry.at("key").get<std::string>();
            if (!controls_.count(command) || candidate.count(command) || !validKey(key)
                || std::find(keys.begin(), keys.end(), key) != keys.end()) {
                throw std::runtime_error("Unknown or duplicate command/key");
            }
            candidate.emplace(command, key);
            keys.push_back(key);
        }
        controls_ = std::move(candidate);
    } catch (const std::exception& error) {
        warnings_.push_back(std::string("Controls reset to defaults. ") + error.what());
    }
}

std::string Config::menuHelp(bool mainMenu) const {
    return controls_.at("up") + "/" + controls_.at("down") + " - select\n"
        + controls_.at("confirm") + " - confirm\n"
        + controls_.at("cancel") + (mainMenu ? " - exit" : " - back");
}

void Config::readVisuals(const std::string& path) {
    try {
        const auto data = readSettingsFile(path);
        const std::array<std::string, 4> modes{"standard", "enemies", "walls", "statuses"};
        const std::string entities = "@EAzZ#?.`~$!";
        VisualStyles candidate;
        for (std::size_t mode = 0; mode < modes.size(); ++mode) {
            for (char entity : entities) {
                const auto& value = data.at(modes[mode]).at(std::string(1, entity));
                const auto symbol = value.at("symbol").get<std::string>();
                const int color = value.at("color").get<int>();
                if (symbol.size() != 1 || symbol[0] < 33 || symbol[0] > 126 || color < 0 || color > 7)
                    throw std::runtime_error("Invalid symbol or color");
                candidate[mode][entity] = {symbol[0], static_cast<short>(color)};
            }
        }
        visuals_ = std::move(candidate);
    } catch (const std::exception& error) {
        visuals_ = {};
        warnings_.push_back(std::string("Standard visuals selected. ") + error.what());
    }
}

void Config::readLevels(const std::string& path) {
    restoreLevels(readSettingsFile(path));
    if (levels_.empty()) throw std::runtime_error("Fixed levels list is empty");
}

void Config::restoreLevels(const nlohmann::json& levels) {
    validateIntegerValues(levels);
    levels_ = levels;
    if (!levels_.is_array() || levels_.size() > 1000)
        throw std::runtime_error("Levels must be an array, at most 1000 maps");
}

void Config::readLogging(const std::string& path) {
    try {
        const auto data = readSettingsFile(path);
        const std::array<std::string, 4> names{"program", "game", "programErrors", "gameErrors"};
        LogSettings candidate;
        for (std::size_t i = 0; i < names.size(); ++i) candidate.enabled[i] = data.at(names[i]).get<bool>();
        candidate.splitFiles = data.at("splitFiles").get<bool>();
        logging_ = candidate;
    } catch (const std::exception& error) {
        warnings_.push_back(std::string("Default logging selected. ") + error.what());
    }
}

Config Config::forLevel(std::size_t index, Difficulty difficulty, unsigned int seed) const {
    Config result(*this);
    result.field_.seed = seed;
    result.spawn_.seed = seed;
    result.factory_.seed = seed;
    result.game_.seed = seed;
    const int progress = static_cast<int>(std::min<std::size_t>(index, 100000));
    const int extra = difficulty == Difficulty::Hard ? 2 : (difficulty == Difficulty::Normal ? 1 : 0);
    const auto rankCount = static_cast<int>(getStats(spawn_.hostile_stats).size());
    result.spawn_.hostile_rank = std::min(rankCount, spawn_.hostile_rank + progress + extra);
    result.factory_.robot_rank = std::min(static_cast<int>(getStats(factory_.stats).size()), factory_.robot_rank + progress + extra);
    const int bonus = std::min(1000000, progress * 2 + extra * 3);
    result.enemyBonus_ = bonus;
    return result;
}

std::vector<RankStats> Config::enemyStats(StatsType type) const {
    auto profile = getStats(type);
    for (auto& stats : profile) {
        stats.maxHealth = static_cast<int>(std::min(100000000LL, static_cast<long long>(stats.maxHealth) + enemyBonus_));
        stats.attack = static_cast<int>(std::min(100000000LL, static_cast<long long>(stats.attack) + enemyBonus_));
    }
    return profile;
}

Config::Config(const std::string& path) {
    read_config(path);
}

Config::Config(const nlohmann::json& data) {
    validate_data(data);
    source_ = data;
}

unsigned int Config::resolveSeed(const std::optional<unsigned int>& seed) {
    return seed ? *seed : std::random_device{}();
}
