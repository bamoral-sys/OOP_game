#include "../headers/Application.h"
#include "../headers/ConsoleSession.h"
#include <iostream>
#include "../headers/Logger.h"
#include "../headers/StandardPalette.h"
#include "../headers/FilePalette.h"
#include "../headers/SingleLogFile.h"
#include "../headers/SplitLogFiles.h"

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

int Application::chooseMenu(const std::string& title, const std::vector<std::string>& choices,
    const ConsoleInput& input, const RendererCore& renderer, const std::string& message) const {
    int selected = 0;
    while (true) {
        renderer.menu(title, choices, selected, message);
        const auto event = input.readEvent();
        if (event.kind == InputKind::Cancel || event.command == Command::Quit) return -1;
        if (event.command == Command::MoveUp) selected = (selected + static_cast<int>(choices.size()) - 1) % choices.size();
        if (event.command == Command::MoveDown) selected = (selected + 1) % choices.size();
        if (event.kind == InputKind::Confirm) return selected;
        if (event.kind == InputKind::Digit && event.slot < static_cast<int>(choices.size())) return event.slot;
        if (event.kind == InputKind::Click && event.y >= 3 && event.y < 3 + static_cast<int>(choices.size())) return event.y - 3;
    }
}

std::unique_ptr<IGame> Application::newGame(GameMode mode, Difficulty difficulty, const Config& config, IEventLog& log) const {
    switch (mode) {
    case GameMode::Fixed: return std::make_unique<Game<FixedLevels>>(config, difficulty, log);
    case GameMode::Random: return std::make_unique<Game<RandomLevels<5>>>(config, difficulty, log);
    case GameMode::Endless: return std::make_unique<Game<EndlessLevels>>(config, difficulty, log);
    }
    throw std::runtime_error("Unknown game mode");
}

std::unique_ptr<IGame> Application::loadGame(IEventLog& log) const {
    log.write(LogLevel::Program, "Loading save.json");
    const auto data = saves_.load("save.json");
    Config config(data.at("config"));
    config.restoreLevels(data.at("levels"));
    const auto mode = static_cast<GameMode>(data.at("mode").get<int>());
    std::unique_ptr<IGame> candidate;
    switch (mode) {
    case GameMode::Fixed: candidate = std::make_unique<Game<FixedLevels>>(config, data, log); break;
    case GameMode::Random: candidate = std::make_unique<Game<RandomLevels<5>>>(config, data, log); break;
    case GameMode::Endless: candidate = std::make_unique<Game<EndlessLevels>>(config, data, log); break;
    default: throw std::runtime_error("Unknown saved mode");
    }
    log.write(LogLevel::Program, "Game loaded");
    return candidate;
}

void Application::play(std::unique_ptr<IGame>& game, const ConsoleInput& input, const RendererCore& renderer,
    IEventLog& log, int turnDelayMs) const {
    ActionResult lastAction = ActionResult::NoEffect;
    std::optional<AbilityResult> abilityResult;
    std::optional<std::size_t> abilitySlot;
    std::optional<Position> cursor;
    UiState ui;
    std::string message;
    input.resetBeforeNextRead();
    while (game->status() == GameStatus::InProgress || game->battle().pendingRankRewards() > 0) {
        const bool choosing = game->needsInitialAbility() || game->battle().pendingRankRewards() > 0;
        const auto layout = choosing ? renderer.renderAbilityChoice(game->battle(), !game->needsInitialAbility())
            : renderer.render(game->battle(), lastAction, abilityResult, cursor, ui);
        renderer.notice(game->description() + " | " + message);
        game->setStepCallback([&renderer, &input, ui, turnDelayMs](const Battle& battle, std::optional<RobotId> actor) {
            renderer.render(battle, ActionResult::NoEffect, {}, {}, ui);
            renderer.notice(actor ? "Robot " + std::to_string(*actor) + " turn" : "Round completed");
            napms(turnDelayMs);
            input.resetBeforeNextRead();
        });
        const auto event = input.readEvent();
        if (event.command == Command::Quit) { log.write(LogLevel::Program, "Return to menu"); return; }
        if (event.kind == InputKind::Save || event.kind == InputKind::Load) {
            try {
                if (event.kind == InputKind::Save) {
                    log.write(LogLevel::Program, "Saving save.json");
                    saves_.save("save.json", game->snapshot());
                    message = "Saved";
                    log.write(LogLevel::Program, "Game saved");
                } else {
                    auto candidate = loadGame(log);
                    game = std::move(candidate);
                    ui = {};
                    abilitySlot.reset();
                    cursor.reset();
                    abilityResult.reset();
                    lastAction = ActionResult::NoEffect;
                    message = "Loaded";
                    input.resetBeforeNextRead();
                }
            } catch (const std::exception& error) {
                message = error.what();
                log.write(LogLevel::ProgramError, message);
            }
            continue;
        }
        if (choosing) {
            if (event.kind == InputKind::Cancel) { log.write(LogLevel::Program, "Return to menu"); return; }
            const auto slot = selectedSlot(event, layout);
            if (slot && *slot < abilityTypes.size() && game->chooseAbility(abilityTypes[*slot])) {
                message.clear();
                input.resetBeforeNextRead();
            }
            continue;
        }
        if (event.kind == InputKind::Cancel) {
            if (ui.choosingItem) ui.choosingItem = false;
            else if (cursor) { cursor.reset(); abilitySlot.reset(); }
            else { log.write(LogLevel::Program, "Return to menu"); return; }
            continue;
        }
        if (event.kind == InputKind::CycleDisplay) { ui.display = nextDisplayMode(ui.display); continue; }
        if (event.kind == InputKind::ToggleInventory) { ui.choosingItem = !ui.choosingItem; continue; }
        const auto& state = game->battle().state();
        const auto& player = state.robot(state.playerId());
        const auto* inventory = player.inventory();
        const auto itemCount = inventory ? inventory->size() : 0;
        const auto lastPage = itemCount == 0 ? 0 : (itemCount - 1) / inventoryPageSize;
        if (event.kind == InputKind::PreviousInventoryPage) { if (ui.inventoryPage > 0) --ui.inventoryPage; continue; }
        if (event.kind == InputKind::NextInventoryPage) { if (ui.inventoryPage < lastPage) ++ui.inventoryPage; continue; }
        std::optional<std::size_t> item;
        if (event.kind == InputKind::Click) item = layout.itemAt(event.x, event.y);
        if (ui.choosingItem && event.kind == InputKind::Digit) item = ui.inventoryPage * inventoryPageSize + event.slot;
        if (item) {
            ui.itemUsed = game->useItem(*item);
            if (*ui.itemUsed) message.clear();
            if (*ui.itemUsed && ui.inventoryPage > 0 && (itemCount - 1) % inventoryPageSize == 0) --ui.inventoryPage;
            ui.choosingItem = false;
            continue;
        }
        if (ui.choosingItem) continue;
        std::optional<std::size_t> useSlot;
        std::optional<Position> target;
        // While a target is selected, clicks on the map confirm the target.
        if (cursor) {
            if (event.kind == InputKind::Click) target = layout.mapCellAt(event.x, event.y);
            else if (event.kind == InputKind::Confirm) target = cursor;
            else if (const auto direction = moveDirection(event.command)) {
                const auto next = cursor->shifted(*direction);
                if (state.field().isInside(next)) cursor = next;
            }
            if (target) useSlot = abilitySlot;
        } else {
            const auto slot = selectedSlot(event, layout);
            if (slot && *slot < player.abilityCount()) {
                if (player.ability(*slot).requiresTarget()) {
                    abilitySlot = slot;
                    cursor = state.positionOf(state.playerId());
                    abilityResult.reset();
                    continue;
                }
                useSlot = slot;
            } else if (event.kind == InputKind::Command) {
                lastAction = game->execute(event.command);
                if (consumesTurn(lastAction)) message.clear();
                ui.itemUsed.reset();
                abilityResult.reset();
            }
        }
        if (useSlot) {
            ui.itemUsed.reset();
            abilityResult = game->useAbility(*useSlot, target);
            if (*abilityResult == AbilityResult::Used || *abilityResult == AbilityResult::Overloaded) message.clear();
            abilitySlot.reset();
            cursor.reset();
        }
    }
    renderer.render(game->battle(), lastAction, abilityResult, {}, ui);
    renderer.notice(game->status() == GameStatus::Victory ? "Campaign completed. Confirm to return to menu." : "Defeat. Confirm to return to menu.");
    log.write(LogLevel::Game, game->status() == GameStatus::Victory ? "Campaign victory" : "Player defeated");
    while (true) {
        const auto event = input.readEvent();
        if (event.kind == InputKind::Confirm || event.kind == InputKind::Cancel || event.command == Command::Quit) break;
    }
}

int Application::run() {
    try {
        Config config("src/configs/Config.json");
        config.readControls("src/configs/Controls.json");
        config.readVisuals("src/configs/Visuals.json");
        config.readLogging("src/configs/Logging.json");
        std::string levelError;
        try { config.readLevels("src/configs/Levels.json"); }
        catch (const std::exception& error) { levelError = error.what(); }
        ConsoleSession console;
        ConsoleInput input(config);
        ConsoleRenderer<StandardPalette> standard(config);
        ConsoleRenderer<FilePalette> custom(config);
        const RendererCore* renderer = &standard;
        Logger<SingleLogFile> single(config.logging());
        Logger<SplitLogFiles> split(config.logging());
        IEventLog& log = config.logging().splitFiles ? static_cast<IEventLog&>(split) : static_cast<IEventLog&>(single);
        log.write(LogLevel::Program, "Application started");
        std::string message;
        for (const auto& warning : config.warnings()) { message += warning + " "; log.write(LogLevel::ProgramError, warning); }
        if (!levelError.empty()) log.write(LogLevel::ProgramError, levelError);
        while (true) {
            const int selection = chooseMenu("Robot game", {"New game", "Load game", "Change visuals", "Exit"}, input, *renderer,
                config.menuHelp(true) + (message.empty() ? "" : "\n\n" + message));
            if (selection < 0 || selection == 3) break;
            if (selection == 2) { renderer = renderer == &standard ? static_cast<const RendererCore*>(&custom) : &standard; message = "Visuals changed"; continue; }
            try {
                std::unique_ptr<IGame> game;
                if (selection == 1) game = loadGame(log);
                else {
                    const int mode = chooseMenu("Game mode", {"Fixed maps", "Random campaign (5 levels)", "Endless"}, input, *renderer, config.menuHelp(false));
                    if (mode < 0) continue;
                    if (mode == 0 && !levelError.empty()) throw std::runtime_error(levelError);
                    const int difficulty = chooseMenu("Difficulty", {"Easy - no modifiers", "Normal - one random modifier", "Hard - three random modifiers"}, input, *renderer, config.menuHelp(false));
                    if (difficulty < 0) continue;
                    game = newGame(static_cast<GameMode>(mode), static_cast<Difficulty>(difficulty), config, log);
                }
                play(game, input, *renderer, log, config.getGame().turn_delay);
                message.clear();
            } catch (const std::exception& error) {
                message = error.what();
                log.write(LogLevel::ProgramError, message);
            }
            if (single.failed() || split.failed()) message += " Cannot write log file.";
        }
        log.write(LogLevel::Program, "Application closed");
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Game error: " << error.what() << '\n';
        return 1;
    }
}
