#ifndef OOP_RENDERER_CORE_H
#define OOP_RENDERER_CORE_H
#include "Battle.h"
#include "UiState.h"
#include "ViewLayout.h"
#include "VisualStyle.h"
#include <string>

class RendererCore{
public:
    explicit RendererCore(VisualStyles styles = {}, std::string movementHelp = {}, std::string sessionHelp = {})
        : styles_(std::move(styles)), movementHelp_(std::move(movementHelp)), sessionHelp_(std::move(sessionHelp)) {}
    void notice(const std::string& text) const;
    void menu(const std::string& title, const std::vector<std::string>& choices, int selected, const std::string& message) const;
	ViewLayout render(const Battle& game, ActionResult lastAction,
		std::optional<AbilityResult> abilityResult = {}, std::optional<Position> cursor = {},
		const UiState& ui = {}) const;
	ViewLayout renderAbilityChoice(const Battle& game, bool rankReward) const;
private:
    VisualStyles styles_;
    std::string movementHelp_;
    std::string sessionHelp_;
	short cellColor(const GameState& state, Position position, DisplayMode mode) const;
	char cellSymbol(const GameState& state, Position position) const;
	std::string message(ActionResult result, int experiencePerKill) const;
    std::vector<std::string> statusLines(const Robot& player) const;
};

#endif // OOP_RENDERER_CORE_H
