#include "../src/headers/Game.h"
#include "../src/headers/LevelBuilder.h"
#include <cassert>
#include <fstream>
#include <iostream>

template<class F> void rejects(F action) {
    bool rejected = false;
    try { action(); } catch (const std::exception&) { rejected = true; }
    assert(rejected);
}

int main() {
    const Config config("Config.json");
    const auto makeState = [&]() {
        Field field(config.getField());
        field.generateMap(0, {}, 42);
        return GameState(std::move(field), 17);
    };
    auto state = makeState();
    const auto enemyFactory = state.addFactory(Factory(20, 2, 2, 1, StatsType::Standart, Team::Enemies), Position(3, 3));
    for (int y = 3; y < 5; ++y)
        for (int x = 3; x < 5; ++x) assert(state.factoryAt(Position(x, y)) == enemyFactory);
    assert(!state.factoryAt(Position(5, 3)));
    assert(!state.canPlaceFactory(Position(-1, 3), 2));
    assert(!state.canPlaceFactory(Position(0, 0), 2));
    assert(!state.canPlaceFactory(Position(29, 13), 2));
    assert(!state.canPlaceFactory(Position(4, 4), 2));
    rejects([&] { state.addFactory(Factory(20, 2, 2, 1, StatsType::Standart, Team::Allies), Position(4, 4)); });
    rejects([&] { state.createRobot(Team::Allies, 1, config.getStats(StatsType::Player), Position(4, 4)); });
    const auto player = state.createRobot(Team::Allies, 1, config.getStats(StatsType::Player), Position(2, 3));
    state.setPlayer(player);
    assert(!state.canPlaceFactory(Position(1, 2), 2));
    assert(state.tryMove(player, Direction::Right) == ActionResult::Attacked);
    assert(state.positionOf(player) == Position(2, 3));
    assert(state.factory(enemyFactory).health() == 10);
    assert(state.tryMove(player, Direction::Right) == ActionResult::TargetDestroyed);
    assert(state.robot(player).experience() == 17);
    assert(!state.factoryAt(Position(4, 4)));
    state.tickFactories(config);
    state.tickFactories(config);
    assert(state.robotIds().size() == 1);
    assert(state.tryMove(player, Direction::Right) == ActionResult::Moved);

    auto spawning = makeState();
    const auto allyFactory = spawning.addFactory(Factory(100, 2, 2, 1, StatsType::Standart, Team::Allies), Position(3, 3));
    const auto ally = spawning.createRobot(Team::Allies, 1, config.getStats(StatsType::Player), Position(2, 3));
    spawning.setPlayer(ally);
    assert(spawning.tryMove(ally, Direction::Right) == ActionResult::Blocked);
    assert(spawning.factory(allyFactory).health() == 100);
    spawning.tickFactories(config);
    assert(spawning.robotIds().size() == 1);
    spawning.tickFactories(config);
    assert(spawning.robotIds().size() == 2);
    const auto spawned = spawning.robotIds().back();
    assert(spawning.robot(spawned).team() == Team::Allies);
    assert(!spawning.factoryAt(spawning.positionOf(spawned)));
    for (int y = 2; y <= 5; ++y) {
        for (int x = 2; x <= 5; ++x) {
            const Position p(x, y);
            if (!spawning.factoryAt(p) && !spawning.robotAt(p))
                spawning.createRobot(Team::Allies, 1, config.getStats(StatsType::Standart), p);
        }
    }
    const auto before = spawning.robotIds().size();
    spawning.tickFactories(config);
    spawning.tickFactories(config);
    assert(spawning.robotIds().size() == before);

    auto ai = makeState();
    const auto f = ai.addFactory(Factory(100, 2, 2, 1, StatsType::Standart, Team::Enemies), Position(3, 3));
    ai.setPlayer(ai.createRobot(Team::Allies, 1, config.getStats(StatsType::Player), Position(1, 1)));
    const auto attacker = ai.createRobot(Team::Allies, 1, config.getStats(StatsType::Standart), Position(2, 3));
    Game game(std::move(ai), 0, 42);
    assert(game.status() == GameStatus::InProgress); // Factories prevent premature victory.
    game.executeComputerTurn(attacker);
    assert(game.state().factory(f).health() == 90);
    assert(game.state().positionOf(attacker) == Position(2, 3));
    game.finishRound(config);
    assert(game.state().robotIds().size() == 2);
    game.finishRound(config);
    assert(game.state().robotIds().size() == 3);

    // Factory touching the map border safely skips invalid spawn positions.
    auto edge = makeState();
    edge.addFactory(Factory(100, 1, 1, 1, StatsType::Standart, Team::Enemies), Position(1, 1));
    edge.tickFactories(config);
    assert(edge.robotIds().size() == 1);

    nlohmann::json data;
    std::ifstream("Config.json") >> data;
    const auto validate = [&](const char* key, int value) {
        auto invalid = data;
        invalid["factory"][key] = value;
        { std::ofstream out("Debug/invalid-factory.json"); out << invalid; }
        rejects([] { Config bad("Debug/invalid-factory.json"); });
    };
    validate("size", 0);
    validate("size", 100);
    validate("health", 0);
    validate("ticksToSpawn", 0);
    validate("robotRank", 99);
    validate("alliesCount", -1);
    for (int seed = 0; seed < 100; ++seed) {
        auto levelData = data;
        levelData["field"]["generation"]["seed"] = seed;
        levelData["spawn"]["seed"] = seed;
        levelData["factory"]["seed"] = seed;
        { std::ofstream out("Debug/factory-level.json"); out << levelData; }
        const Config levelConfig("Debug/factory-level.json");
        const auto level = LevelBuilder().build(levelConfig);
        const auto repeated = LevelBuilder().build(levelConfig);
        int factoryCells = 0;
        for (int y = 0; y < level.field().height(); ++y) {
            for (int x = 0; x < level.field().width(); ++x) {
                const Position p(x, y);
                assert(level.factoryAt(p) == repeated.factoryAt(p));
                if (level.factoryAt(p)) {
                    ++factoryCells;
                    assert(!level.robotAt(p));
                    assert(level.field().isPassable(p));
                }
            }
        }
        assert(factoryCells == 8);
        assert(level.robotIds().size() == 12);
    }
    data["factory"]["alliesCount"] = 10000;
    { std::ofstream out("Debug/factory-level.json"); out << data; }
    rejects([] { LevelBuilder().build(Config("Debug/factory-level.json")); });
    std::cout << "Factory integration checks passed\n";
}
