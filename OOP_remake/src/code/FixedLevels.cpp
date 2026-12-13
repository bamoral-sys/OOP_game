#include "../headers/FixedLevels.h"
#include "../headers/AbilityFactory.h"
#include <stdexcept>

GameState FixedLevels::build(std::size_t index, const Config& config, Difficulty difficulty, unsigned int seed) const {
    const auto& data = config.levels().at(index);
    const auto rows = data.at("map").get<std::vector<std::string>>();
    if (rows.size() < 3 || rows.size() > 200 || rows.front().size() < 3 || rows.front().size() > 200)
        throw std::runtime_error("Invalid fixed map dimensions");
    Field_config dimensions{};
    dimensions.field_width = static_cast<int>(rows.front().size());
    dimensions.field_height = static_cast<int>(rows.size());
    dimensions.field_min_width = dimensions.field_min_height = 3;
    dimensions.field_max_width = dimensions.field_max_height = 200;
    Field field(dimensions);
    std::vector<std::pair<char, Position>> robots;
    for (int y = 0; y < dimensions.field_height; ++y) {
        if (rows[y].size() != rows.front().size()) throw std::runtime_error("Map rows have different lengths");
        for (int x = 0; x < dimensions.field_width; ++x) {
            const char symbol = rows[y][x];
            CellType type = CellType::Empty;
            switch (symbol) {
            case '#': type = CellType::Wall; break;
            case '`': type = CellType::Hard; break;
            case '~': type = CellType::Harder; break;
            case '$': type = CellType::Hardest; break;
            case '@': case 'E': case 'A': robots.emplace_back(symbol, Position(x, y)); break;
            case '.': break;
            default: throw std::runtime_error("Unknown map symbol");
            }
            field.cellAt(Position(x, y)) = Cell(type);
        }
    }
    const Config settings = config.forLevel(index, difficulty, seed);
    GameState state(std::move(field), config.getGame().exp_per_kill, seed);
    int players = 0;
    for (const auto& entry : robots) {
        const bool enemy = entry.first == 'E';
        const bool player = entry.first == '@';
        const auto& spawn = settings.getSpawn();
        const auto profile = player ? spawn.player_stats : (enemy ? spawn.hostile_stats : spawn.ally_stats);
        const int rank = player ? spawn.player_rank : (enemy ? spawn.hostile_rank : spawn.allies_rank);
        const auto id = state.createRobot(enemy ? Team::Enemies : Team::Allies, rank, (enemy ? settings.enemyStats(profile) : settings.getStats(profile)), entry.second,
            player ? config.getPlayer().visionDistance : 5);
        if (player) { state.setPlayer(id); ++players; }
        if (enemy) state.robot(id).addAbility(makeAbility(AbilityType::Heal, config.getAbilities()));
    }
    if (players != 1) throw std::runtime_error("Map must contain exactly one player");
    for (const auto& entry : data.at("statuses")) {
        const Position position(entry.at("x").get<int>(), entry.at("y").get<int>());
        const int type = entry.at("type").get<int>();
        if (type < 0 || type > 3 || !state.field().isPassable(position)) throw std::runtime_error("Invalid cell status");
        StatusSpec spec{static_cast<StatusTypes>(type), entry.at("amount").get<int>(), {}, entry.value("damage", 0)};
        if (!state.field().cellAt(position).addStatus(spec)) throw std::runtime_error("Invalid/duplicate status");
    }
    for (const auto& entry : data.at("factories")) {
        const int team = entry.at("team").get<int>();
        if (team < 0 || team > 1) throw std::runtime_error("Invalid factory team");
        const auto& f = settings.getFactory();
        state.addFactory(Factory(f.health, f.ticks_to_spawn, f.size, f.robot_rank, f.stats, static_cast<Team>(team)),
            Position(entry.at("x").get<int>(), entry.at("y").get<int>()));
    }
    if (!state.hasLivingEnemies()) throw std::runtime_error("Map must contain enemies");
    return state;
}

void FixedLevels::validate(const Config& config, Difficulty difficulty) const {
    if (config.levels().empty()) throw std::runtime_error("Fixed campaign is empty");
    for (std::size_t index = 0; index < config.levels().size(); ++index) {
        build(index, config, difficulty, 0);
    }
}
