#include "../headers/AbilityFactory.h"
#include "../headers/LevelBuilder.h"
#include "../headers/Config.h"
#include <algorithm>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

GameState LevelBuilder::build(const Config& config) const {
	const auto& settings = config.getField();
	Field field(settings);
	const auto fieldSeed = Config::resolveSeed(settings.seed);
	field.generateMap(settings.field_wall_percent, settings.field_hard_percent, fieldSeed);

	GameState state(std::move(field), config.getGame().exp_per_kill, fieldSeed);
	
	spawnFactories(state, config);
	spawnRobots(state, config);
	
	return state;
}

void LevelBuilder::spawnFactories(GameState& state, const Config& config) const {
	const auto& f = config.getFactory();
	std::vector<Position> positions;
	for (int y = 1; y <= state.field().height() - 1 - f.size; ++y)
		for (int x = 1; x <= state.field().width() - 1 - f.size; ++x)
			if (state.canPlaceFactory(Position(x, y), f.size)) positions.emplace_back(x, y);
	std::mt19937 generator(Config::resolveSeed(f.seed));
	std::shuffle(positions.begin(), positions.end(), generator);
	const auto place = [&](Team team, int count) {
		for (int i = 0; i < count; ++i) {
			const auto candidate = std::find_if(positions.begin(), positions.end(), [&](Position position) {
				return state.canPlaceFactory(position, f.size);
			});
			if (candidate == positions.end()) throw std::runtime_error("Not enough free square areas to place factories");
			state.addFactory(Factory(f.health, f.ticks_to_spawn, f.size, f.robot_rank, f.stats, team), *candidate);
		}
	};
	place(Team::Allies, f.allies_count);
	place(Team::Enemies, f.hostile_count);
}

void LevelBuilder::spawnRobots(GameState& state, const Config& config) const {

	std::vector<Position> positions;
	for (int y = 0; y < state.field().height(); ++y) {
		for (int x = 0; x < state.field().width(); ++x) {
			if (state.field().isPassable(Position(x, y)) && !state.factoryAt(Position(x, y))) {
				positions.emplace_back(x, y);
			}
		}
	}
	const auto& spawn = config.getSpawn();
	if (positions.size() < 1ULL + spawn.allies_count + spawn.hostile_count) {
		throw std::runtime_error("Not enough free cells to place robots");
	}
	std::mt19937 generator(Config::resolveSeed(spawn.seed));
	std::shuffle(positions.begin(), positions.end(), generator);
	std::size_t index = 0;
	state.setPlayer(state.createRobot(Team::Allies, spawn.player_rank,
		config.getStats(spawn.player_stats), positions[index++], config.getPlayer().visionDistance));

	for (int count = 0; count < spawn.allies_count; ++count) {
		state.createRobot(Team::Allies, spawn.allies_rank,
			config.getStats(spawn.ally_stats), positions[index++]);
	}

	for (int count = 0; count < spawn.hostile_count; ++count) {
		const RobotId id = state.createRobot(Team::Enemies, spawn.hostile_rank,
			config.enemyStats(spawn.hostile_stats), positions[index++]);
		const auto type = std::bernoulli_distribution{}(generator)
			? AbilityType::Heal : AbilityType::Teleport;
		state.robot(id).addAbility(makeAbility(type, config.getAbilities()));
	}
}
