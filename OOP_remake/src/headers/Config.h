#ifndef OOP_CONFIG_H
#define OOP_CONFIG_H

#include "GameTypes.h"
#include "Settings.h"
#include <map>
#include "RankStats.h"
#include "AbilityConfig.h"
#include "LogSettings.h"
#include "VisualStyle.h"
#include <optional>
#include <random>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

#include "Field_config.h"
#include "Spawn_config.h"
#include "Factory_config.h"
#include "Game_config.h"
#include "Player_config.h"

class Config {
public:
	explicit Config(const char* path) : Config(std::string(path)) {}
    explicit Config(const std::string& path);
	const std::vector<RankStats>& getStats(StatsType type) const;
	static unsigned int resolveSeed(const std::optional<unsigned int>& seed);

	const Field_config& getField() const {return field_; }
	const Spawn_config& getSpawn() const {return spawn_;}
	const Game_config& getGame() const {return game_;}
	const Factory_config& getFactory() const { return factory_; }
	const Player_config& getPlayer() const { return player_; }
	const AbilityConfig& getAbilities() const { return abilities_; }

    explicit Config(const nlohmann::json& data);
    std::vector<RankStats> enemyStats(StatsType type) const;
    const nlohmann::json& source() const { return source_; }
    Config forLevel(std::size_t index, Difficulty difficulty, unsigned int seed) const;
    void readControls(const std::string& path);
    void readVisuals(const std::string& path);
    void readLevels(const std::string& path);
    void restoreLevels(const nlohmann::json& levels);
    void readLogging(const std::string& path);
    const std::map<std::string, std::string>& controls() const { return controls_; }
    const VisualStyles& visuals() const { return visuals_; }
    const nlohmann::json& levels() const { return levels_; }
    const LogSettings& logging() const { return logging_; }
    const std::vector<std::string>& warnings() const { return warnings_; }
    std::string menuHelp(bool mainMenu) const;
private:
    int enemyBonus_ = 0;
    nlohmann::json source_;
    std::map<std::string, std::string> controls_;
    VisualStyles visuals_{};
    nlohmann::json levels_ = nlohmann::json::array();
    LogSettings logging_;
    std::vector<std::string> warnings_;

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
