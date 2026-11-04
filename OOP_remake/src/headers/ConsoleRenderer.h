#ifndef OOP_CONSOLERENDERER_H
#define OOP_CONSOLERENDERER_H
#include "Game.h"
#include <string>

class ConsoleRenderer{
public:
	void render(const Game& game, ActionResult lastAction) const;
private:
	short cellColor(const GameState& state, Position position) const;
	char cellSymbol(const GameState& state, Position position) const;
	std::string message(ActionResult result, int experiencePerKill) const;
};

#endif // !OOP_CONSOLERENDERER_H

