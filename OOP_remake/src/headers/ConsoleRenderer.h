#ifndef OOP_CONSOLERENDERER_H
#define OOP_CONSOLERENDERER_H
#include "Game.h"
#include "ConsoleUi.h"
#include <string>

class ConsoleRenderer{
public:
	ViewLayout render(const Game& game, ActionResult lastAction,
		std::optional<AbilityResult> abilityResult = {}, std::optional<Position> cursor = {},
		const UiState& ui = {}) const;
	ViewLayout renderAbilityChoice(const Game& game, bool rankReward) const;
private:
	short cellColor(const GameState& state, Position position, DisplayMode mode) const;
	char cellSymbol(const GameState& state, Position position) const;
	std::string message(ActionResult result, int experiencePerKill) const;
};

#endif // !OOP_CONSOLERENDERER_H

