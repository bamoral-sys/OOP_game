#include "../headers/ConsoleRenderer.h"
#include "../headers/ConsoleColors.h"
#include <curses.h>
#include <algorithm>



std::string ConsoleRenderer::message(ActionResult result, int experiencePerKill) const {
	switch (result) {
	case ActionResult::Moved: return "Moved.";
	case ActionResult::Attacked: return "Enemy attacked.";
	case ActionResult::Healed: return "Ally healed.";
	case ActionResult::TargetDestroyed: return "Enemy destroyed. +" + std::to_string(experiencePerKill) + " XP.";
	case ActionResult::Waited: return "Turn passed.";
	case ActionResult::Blocked: return "A wall blocks the way.";
	case ActionResult::OutOfBounds: return "Outside the map.";
	default: return "";
	}
}

void ConsoleRenderer::render(const Game& game, ActionResult lastAction) const {
	erase();
	const auto& state = game.state();
	const auto& field = state.field();
	if (LINES < field.height() + 7 || COLS < std::max(78, field.width())) {
		mvprintw(0, 0, "Enlarge terminal to at least %d columns and %d rows. Q: exit.", std::max(78, field.width()), field.height() + 7);
		refresh();
		return;
	}
	const auto& player = state.robot(state.playerId());
	mvprintw(0, 0, "HP %d/%d | Energy %d/%d | Attack %d | Rank %d | XP %d/%d",
		player.health(), player.maxHealth(), player.energy(), player.maxEnergy(),
		player.attack(), player.rank(), player.experience(), player.experienceToNextRank());
	for (int y = 0; y < field.height(); ++y) {
		for (int x = 0; x < field.width(); ++x) {
			const Position position(x, y);
			const auto color = has_colors() ? COLOR_PAIR(cellColor(state, position)) : A_NORMAL;
			mvaddch(y + 2, x, static_cast<chtype>(cellSymbol(state, position)) | color);
		}
	}
	const int row = field.height() + 2;
	mvaddstr(row, 0, "@ player | E enemy | A ally | Z factory | # wall | ~ rough | . empty");
	mvaddstr(row + 1, 0, "Arrows/WASD: move or interact | Space: wait | Q/Esc: quit");
	mvaddstr(row + 2, 0, message(lastAction, state.experiencePerKill()).c_str());
	if (game.status() == GameStatus::Victory) {
		mvaddstr(row + 3, 0, "VICTORY! Press any key to close.");
	} else if (game.status() == GameStatus::Defeat) {
		mvaddstr(row + 3, 0, "DEFEAT. Press any key to close.");
	}
	refresh();
}

short ConsoleRenderer::cellColor(const GameState& state, Position position) const {
	if (!state.isVisibleToPlayer(position)) {
		return ConsoleColors::Neutral;
	}
	const auto& player = state.robot(state.playerId());
	if (const auto id = state.robotAt(position)) {
		return player.isEnemyOf(state.robot(*id)) ? ConsoleColors::Enemy : ConsoleColors::Ally;
	}
	if (const auto factory = state.factoryAt(position)) {
		return state.factory(*factory).team() != player.team() ? ConsoleColors::Enemy : ConsoleColors::Ally;
	}
	switch (state.field().cellAt(position).type()) {
	case CellType::Empty: return ConsoleColors::Easy;
	case CellType::Hard: return ConsoleColors::Degree1;
	case CellType::Harder: return ConsoleColors::Degree2;
	case CellType::Hardest: return ConsoleColors::Degree3;
	default: return ConsoleColors::Neutral;
	}
}

char ConsoleRenderer::cellSymbol(
	const GameState& state, Position position) const
{
	// Сначала проверяем знания игрока.
	if (!state.isVisibleToPlayer(position)) {
		return state.isWallKnown(position) ? '#' : '?';
	}

	const auto& player = state.robot(state.playerId());

	if (const auto id = state.robotAt(position)) {
		return *id == state.playerId()
			? '@'
			: (player.isEnemyOf(state.robot(*id)) ? 'E' : 'A');
	}

	if (state.factoryAt(position)) {
		return 'Z';
	}

	switch (state.field().cellAt(position).type()) {
	case CellType::Wall: return '#';
	case CellType::Empty: return '.';
	case CellType::Hard: return '`';
	case CellType::Harder: return '~';
	case CellType::Hardest: return '$';
	default: return '#';
	}
}
