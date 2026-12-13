#ifndef OOP_APPLICATION_H
#define OOP_APPLICATION_H
#include "Game.h"
#include "SaveRepository.h"
#include "ConsoleInput.h"
#include "ConsoleRenderer.h"
#include <memory>

class Application {
public:
    int run();
private:
    int chooseMenu(const std::string& title, const std::vector<std::string>& choices,
        const ConsoleInput& input, const RendererCore& renderer, const std::string& message) const;
    std::unique_ptr<IGame> newGame(GameMode mode, Difficulty difficulty, const Config& config, IEventLog& log) const;
    std::unique_ptr<IGame> loadGame(IEventLog& log) const;
    void play(std::unique_ptr<IGame>& game, const ConsoleInput& input, const RendererCore& renderer,
        IEventLog& log, int turnDelayMs) const;
    SaveRepository saves_;
};

#endif // OOP_APPLICATION_H
