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
	constexpr int cameraRadius = 10;
	constexpr int viewportSize = cameraRadius * 2 + 1;
	constexpr int cellSize = 2;
	// Wide terminals use a sidebar; narrow terminals use a compact footer.
	const bool sidebar = COLS >= 60 && LINES >= 20;
	constexpr int panelWidth = 30;
	const int availableColumns = COLS - (sidebar ? panelWidth + 2 : 0);
	const int availableRows = LINES - (sidebar ? 0 : 7);
	if (availableColumns < cellSize || availableRows < cellSize) {
		mvaddnstr(0, 0, "Terminal too small. Q: exit.", std::max(0, COLS - 1));
		refresh();
		return;
	}
	// Prefer odd dimensions to put the player exactly in the middle.
	const auto visibleSize = [](int available, int fieldSize) {
		int size = std::min({viewportSize, fieldSize, available / cellSize});
		if (size > 1 && size % 2 == 0) --size;
		return size;
	};
	const int visibleWidth = visibleSize(availableColumns, field.width());
	const int visibleHeight = visibleSize(availableRows, field.height());
	const auto& player = state.robot(state.playerId());
	const Position playerPosition = state.positionOf(state.playerId());
	// Clamp each axis independently so the camera never shows cells outside the field.
	const int cameraX = std::clamp(playerPosition.x() - visibleWidth / 2, 0, field.width() - visibleWidth);
	const int cameraY = std::clamp(playerPosition.y() - visibleHeight / 2, 0, field.height() - visibleHeight);
	for (int y = 0; y < visibleHeight; ++y) {
		for (int x = 0; x < visibleWidth; ++x) {
			const Position position(cameraX + x, cameraY + y);
			const auto color = has_colors() ? COLOR_PAIR(cellColor(state, position)) : A_NORMAL;
			const auto symbol = static_cast<chtype>(cellSymbol(state, position)) | color;
			for (int dy = 0; dy < cellSize; ++dy) {
				for (int dx = 0; dx < cellSize; ++dx) {
					mvaddch(y * cellSize + dy, x * cellSize + dx, symbol);
				}
			}
		}
	}
	const int panelX = sidebar ? visibleWidth * cellSize + 2 : 0;
	const int panelY = sidebar ? 0 : visibleHeight * cellSize;
	const auto writeLine = [&](int line, const std::string& text) {
		const int row = panelY + line;
		if (row < LINES) {
			mvaddnstr(row, panelX, text.c_str(), std::max(0, COLS - panelX - 1));
		}
	};
	writeLine(0, "HP " + std::to_string(player.health()) + "/" + std::to_string(player.maxHealth())
		+ " | Energy " + std::to_string(player.energy()) + "/" + std::to_string(player.maxEnergy()));
	writeLine(1, "Attack " + std::to_string(player.attack()) + " | Rank " + std::to_string(player.rank()));
	writeLine(2, "XP " + std::to_string(player.experience()) + "/" + std::to_string(player.experienceToNextRank()));
	writeLine(3, "Position " + std::to_string(playerPosition.x()) + ", " + std::to_string(playerPosition.y())
		+ " | View " + std::to_string(visibleWidth) + "x" + std::to_string(visibleHeight));
	writeLine(4, sidebar ? "Arrows/WASD: move or interact" : "WASD/arrows: move | Space: wait | Q: quit");
	if (sidebar) {
		writeLine(5, "Space: wait | Q/Esc: quit");
		writeLine(7, "@ player | E enemy | A ally");
		writeLine(8, "Z factory | # wall | ? unknown");
		writeLine(9, "` rough | ~ harder | $ hardest");
	}
	const int messageRow = sidebar ? 11 : 5;
	writeLine(messageRow, message(lastAction, state.experiencePerKill()));
	if (game.status() == GameStatus::Victory) {
		writeLine(messageRow + 1, "VICTORY! Press any key.");
	} else if (game.status() == GameStatus::Defeat) {
		writeLine(messageRow + 1, "DEFEAT. Press any key.");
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
