#include "../src/headers/Config.h"
#include "../src/headers/Game.h"
#include <cassert>
#include <fstream>
#include <iostream>

int main(int argc, char** argv) {
    assert(argc == 2); // Temporary output JSON path supplied by the test runner.
    nlohmann::json data;
    std::ifstream("Config.json") >> data;
    data["field"]["width"] = 9;
    data["field"]["height"] = 8;
    data["field"]["generation"] = {{"wallPercent", 0}, {"hardPercent", nlohmann::json::array({25})}, {"seed", 42}};
    data["game"]["experiencePerKill"] = 17;
    data["game"]["energyPerTurn"] = 3;
    data["game"]["computerSeed"] = 19;
    data["robots"]["statsProfiles"]["default"][0]["attack"] = 77;
    { std::ofstream out(argv[1]); out << data; }
    const Config config(argv[1]);
    const auto& settings = config.getField();
    Field first(settings), second(settings);
    first.generateMap(settings.field_wall_percent, settings.field_hard_percent, Config::resolveSeed(settings.seed));
    second.generateMap(settings.field_wall_percent, settings.field_hard_percent, Config::resolveSeed(settings.seed));
    assert(first.width() == 9 && first.height() == 8);
    int hard = 0;
    for (int y = 0; y < first.height(); ++y) {
        for (int x = 0; x < first.width(); ++x) {
            Position pos(x, y);
            assert(first.cellAt(pos).type() == second.cellAt(pos).type());
            hard += first.hardDeg(pos) > 1;
        }
    }
    assert(hard == 10);
    Robot player(Team::Allies, 1, config.getStats(StatsType::Standart));
    assert(player.attack() == 77 && player.maxHealth() == 20 && player.speed() == 1);
    player.spendEnergy(10);
    // Use plain terrain for combat checks; rough terrain is tested above.
    first.generateMap(0, {}, 42);
    GameState state(std::move(first), config.getGame().exp_per_kill);
    const auto id = state.addRobot(player, Position(1, 1));
    state.setPlayer(id);
    state.createRobot(Team::Enemies, 1, config.getStats(StatsType::Standart), Position(2, 1));
    state.createRobot(Team::Enemies, 1, config.getStats(StatsType::Standart), Position(7, 6));
    Game game(std::move(state), config.getGame().energy_per_turn, Config::resolveSeed(config.getGame().seed));
    assert(game.executePlayerCommand(Command::MoveLeft) == ActionResult::Blocked);
    assert(game.state().robot(id).energy() == 40);
    assert(game.executePlayerCommand(Command::MoveRight) == ActionResult::TargetDestroyed);
    assert(game.state().robot(id).experience() == 17);
    assert(game.state().robot(id).energy() == 43);
    Robot ally(Team::Allies, 1, config.getStats(StatsType::Player));
    assert(ally.maxHealth() == 50);
    ally.gainExperience(100);
    assert(ally.rank() == 2 && ally.maxHealth() == 60 && ally.speed() == 2);
    ally.gainExperience(10000);
    assert(ally.rank() == 5 && ally.experienceToNextRank() == 0);
    // The configured minimum may permit a single interior cell.
    auto tiny = settings;
    tiny.field_min_width = tiny.field_min_height = 3;
    tiny.field_width = tiny.field_height = 3;
    Field small(tiny);
    small.generateMap(0, {99}, 0);
    assert(small.isPassable(Position(1, 1)));
    std::cout << "Config integration checks passed\n";
}
