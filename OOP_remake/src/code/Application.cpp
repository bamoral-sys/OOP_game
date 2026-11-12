#include "../headers/Application.h"
#include "../headers/Config.h"
#include "../headers/Game.h"
#include "../headers/LevelBuilder.h"
#include "../headers/ConsoleInput.h"
#include "../headers/ConsoleRenderer.h"
#include "../headers/ConsoleSession.h"
#include <iostream>
#include <curses.h>

namespace {
std::optional<Direction> moveDirection(Command command) {
    switch (command) {
    case Command::MoveUp: return Direction::Up;
    case Command::MoveDown: return Direction::Down;
    case Command::MoveLeft: return Direction::Left;
    case Command::MoveRight: return Direction::Right;
    default: return std::nullopt;
    }
}

std::optional<std::size_t> selectedSlot(const InputEvent& event, const ViewLayout& layout) {
    if (event.kind == InputKind::Digit) return static_cast<std::size_t>(event.slot);
    if (event.kind == InputKind::Click) return layout.abilityAt(event.x, event.y);
    return std::nullopt;
}
}


int Application::run() {
    try {
        const Config config("Config.json");
        Game game(LevelBuilder().build(config), config.getGame().energy_per_turn,
            Config::resolveSeed(config.getGame().seed), config.getAbilities());
        ConsoleSession console;
        ConsoleInput input;
        ConsoleRenderer renderer;
        ActionResult lastAction = ActionResult::NoEffect;
        std::optional<AbilityResult> abilityResult;
        UiState ui;

        const auto chooseAbility = [&](bool rankReward) {
            while (true) {
                const auto layout = renderer.renderAbilityChoice(game, rankReward);
                const auto event = input.readEvent();
                if (event.command == Command::Quit || event.kind == InputKind::Cancel) return false;
                const auto slot = selectedSlot(event, layout);
                if (!slot || *slot >= abilityTypes.size()) continue;
                const auto type = abilityTypes[*slot];
                if (rankReward ? game.chooseRankReward(type) : game.chooseInitialAbility(type)) return true;
            }
        };

        if (game.status() == GameStatus::InProgress && !chooseAbility(false)) return 0;

        const RobotId playerId = game.state().playerId();
        const Robot& player = game.state().robot(playerId);
        while (game.status() == GameStatus::InProgress) {
            game.beginRobotTurn(playerId);
            std::optional<std::size_t> abilitySlot;
            std::optional<Position> cursor;
            for (int actions = 0; actions < player.speed() && game.status() == GameStatus::InProgress;) {
                const auto layout = renderer.render(game, lastAction, abilityResult, cursor, ui);
                const auto event = input.readEvent();
                if (event.command == Command::Quit) return 0;
                if (event.kind == InputKind::Cancel) {
                    if (ui.choosingItem) {
                        ui.choosingItem = false;
                        continue;
                    }
                    if (!cursor) return 0;
                    cursor.reset();
                    abilitySlot.reset();
                    continue;
                }

                if (event.kind == InputKind::CycleDisplay) {
                    ui.display = nextDisplayMode(ui.display);
                    continue;
                }
                if (event.kind == InputKind::ToggleInventory) {
                    ui.choosingItem = !ui.choosingItem;
                    continue;
                }

                const Inventory* inventory = player.inventory();
                const std::size_t itemCount = inventory ? inventory->size() : 0;
                const std::size_t lastPage = itemCount == 0 ? 0 : (itemCount - 1) / inventoryPageSize;
                if (event.kind == InputKind::PreviousInventoryPage) {
                    if (ui.inventoryPage > 0) --ui.inventoryPage;
                    continue;
                }
                if (event.kind == InputKind::NextInventoryPage) {
                    if (ui.inventoryPage < lastPage) ++ui.inventoryPage;
                    continue;
                }

                std::optional<std::size_t> item;
                if (event.kind == InputKind::Click) item = layout.itemAt(event.x, event.y);
                if (ui.choosingItem && event.kind == InputKind::Digit) {
                    item = ui.inventoryPage * inventoryPageSize + static_cast<std::size_t>(event.slot);
                }
                if (item) {
                    ui.itemUsed = game.usePlayerItem(*item);
                    if (*ui.itemUsed && ui.inventoryPage > 0 && (itemCount - 1) % inventoryPageSize == 0) {
                        --ui.inventoryPage;
                    }
                    ui.choosingItem = false;
                    continue;
                }
                if (ui.choosingItem) continue;

                std::optional<std::size_t> useSlot;
                std::optional<Position> target;
                const auto slot = selectedSlot(event, layout);
                if (slot && *slot < player.abilityCount()) {
                    if (player.ability(*slot).requiresTarget()) {
                        abilitySlot = *slot;
                        cursor = game.state().positionOf(playerId);
                        abilityResult.reset();
                        continue;
                    }
                    useSlot = slot;
                } else if (cursor) {
                    if (event.kind == InputKind::Click) {
                        target = layout.mapCellAt(event.x, event.y);
                    } else if (event.kind == InputKind::Confirm) {
                        target = cursor;
                    } else if (const auto direction = moveDirection(event.command)) {
                        const Position next = cursor->shifted(*direction);
                        const int dx = next.x() - layout.camera.x();
                        const int dy = next.y() - layout.camera.y();
                        if (dx >= 0 && dy >= 0 && dx < layout.map.width / layout.cellSize
                            && dy < layout.map.height / layout.cellSize) {
                            cursor = next;
                        }
                    }
                    if (target) useSlot = abilitySlot;
                } else if (event.kind == InputKind::Command) {
                    lastAction = game.executePlayerCommand(event.command);
                    ui.itemUsed.reset();
                    abilityResult.reset();
                    if (consumesTurn(lastAction)) ++actions;
                }

                if (useSlot) {
                    ui.itemUsed.reset();
                    abilityResult = game.executePlayerAbility(*useSlot, target);
                    abilitySlot.reset();
                    cursor.reset();
                }
                while (game.pendingRankRewards() > 0) {
                    if (!chooseAbility(true)) return 0;
                }
            }

            game.finishRobotTurn(playerId);
            if (game.status() != GameStatus::InProgress) break;

            napms(config.getGame().turn_delay);
            for (const RobotId id : game.state().robotIds()) {
                if (id == playerId || !game.state().robot(id).isAlive()) continue;
                game.beginRobotTurn(id);
                for (int i = 0; i < game.state().robot(id).speed() && game.status() == GameStatus::InProgress; ++i) {
                    game.executeComputerTurn(id);
                    renderer.render(game, lastAction, abilityResult, {}, ui);
                    napms(config.getGame().turn_delay);
                }
                game.finishRobotTurn(id);
                if (game.status() != GameStatus::InProgress) break;
            }
            game.finishRound(config);
        }
        if (game.status() != GameStatus::Stopped) {
            renderer.render(game, lastAction, abilityResult, {}, ui);
            input.readCommand();
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Game error: " << error.what() << '\n';
        return 1;
    }
}
