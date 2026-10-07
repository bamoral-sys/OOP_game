#include "../headers/Application.h"
#include "../headers/Config.h"
#include "../headers/Game.h"
#include "../headers/LevelBuilder.h"
#include "../headers/ConsoleInput.h"
#include "../headers/ConsoleRenderer.h"
#include "../headers/ConsoleSession.h"
#include <iostream>
#include <curses.h>

int Application::run() {
    try {
        const Config config("Config.json");
        Game game(LevelBuilder().build(config), config.getGame().energy_per_turn,
            Config::resolveSeed(config.getGame().seed));
        
        ConsoleSession console;
        ConsoleInput input;
        ConsoleRenderer renderer;
        ActionResult lastAction = ActionResult::NoEffect;

        while (game.status() == GameStatus::InProgress) {
            renderer.render(game, lastAction);
            flushinp();

            bool roundConsumed = false;
            for (int i = 0; i < game.state().robot(game.state().playerId()).speed(); ++i) {
                const Command command = input.readCommand();
                if (command == Command::None) continue;
                lastAction = game.executePlayerCommand(command);
                roundConsumed = roundConsumed || consumesTurn(lastAction);
                renderer.render(game, lastAction);
                if (game.status() != GameStatus::InProgress) break;
            }
            if (!roundConsumed || game.status() != GameStatus::InProgress) continue;

            napms(config.getGame().turn_delay);
            const auto ids = game.state().robotIds();
            for (const RobotId id : ids) {
                if (id == game.state().playerId() || !game.state().robot(id).isAlive()) continue;
                for (int i = 0; i < game.state().robot(id).speed(); ++i) {
                    game.executeComputerTurn(id);
                    renderer.render(game, lastAction);
                    napms(config.getGame().turn_delay);
                }
                if (game.status() != GameStatus::InProgress) break;
            }
            
            game.finishRound(config);
        }
        if (game.status() != GameStatus::Stopped) {
            renderer.render(game, lastAction);
            input.readCommand();
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Game error: " << error.what() << '\n';
        return 1;
    }
}
