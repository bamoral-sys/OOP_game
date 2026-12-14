#include "../headers/RendererCore.h"
#include "../headers/AbilityFactory.h"
#include "../headers/ConsoleColors.h"
#include <curses.h>
#include <algorithm>
#include <sstream>

std::string RendererCore::message(ActionResult result, int experiencePerKill) const {
	switch (result) {
	case ActionResult::Moved: return "Moved.";
	case ActionResult::Attacked: return "Enemy attacked.";
	case ActionResult::Healed: return "Ally healed.";
	case ActionResult::TargetDestroyed: return "Enemy destroyed. +" + std::to_string(experiencePerKill) + " XP.";
	case ActionResult::Waited: return "Turn passed.";
	case ActionResult::Slowed: return "Slowed: movement blocked.";
	case ActionResult::Blocked: return "A wall blocks the way.";
	case ActionResult::OutOfBounds: return "Outside the map.";
	default: return "";
	}
}

namespace {
const char* displayName(DisplayMode mode) {
	switch (mode) {
	case DisplayMode::Enemies: return "Enemies";
	case DisplayMode::Walls: return "Walls";
	case DisplayMode::StatusCells: return "Status cells";
	default: return "Standard";
	}
}

const char* abilityMessage(AbilityResult result) {
	switch (result) {
	case AbilityResult::TurnLimit: return "One ability per turn is allowed.";
	case AbilityResult::Used: return "Ability used.";
	case AbilityResult::NotEnoughEnergy: return "Not enough energy.";
	case AbilityResult::InvalidTarget: return "Invalid target.";
	case AbilityResult::OutOfRange: return "Target is out of range.";
	case AbilityResult::Blocked: return "Target cell is blocked.";
	case AbilityResult::Overloaded: return "Overloaded: ability cancelled.";
	default: return "Ability unavailable.";
	}
}
}

ViewLayout RendererCore::renderAbilityChoice(const Battle& game, bool rankReward) const {
	erase();
	ViewLayout layout;
	const auto writeLine = [](int row, const std::string& text) {
		if (row < LINES && COLS > 1) {
			mvaddnstr(row, 0, text.c_str(), COLS - 1);
		}
	};

	const Robot& player = game.state().robot(game.state().playerId());
	const int rewardRank = player.rank() - game.pendingRankRewards() + 1;
	writeLine(0, rankReward ? "Rank " + std::to_string(rewardRank) + " reward" : "Choose a starting ability");
	for (std::size_t index = 0; index < abilityTypes.size(); ++index) {
		const AbilityType type = abilityTypes[index];
		const auto owned = player.abilityIndex(type);
		const auto ability = makeAbility(type, game.abilityConfig());
		const int row = static_cast<int>(index) + 1;
		const std::string label = std::to_string(index + 1)
			+ (owned ? (game.upgradesDisabled() ? "  Skip (upgrades disabled) " : "  Upgrade ") : "  Learn ") + std::string(ability->name())
			+ " (" + std::to_string(owned ? player.ability(*owned).energyCost() : ability->energyCost()) + " energy)";
		writeLine(row, label);
		if (row < LINES && COLS > 1) {
			layout.abilityButtons.push_back({{0, row, std::min(COLS - 1, static_cast<int>(label.size())), 1}, index});
		}
	}
	writeLine(5, "Select ability. Menu/save/load are available.");
    const auto statuses = statusLines(player);
    writeLine(7, statuses.empty() ? "Statuses: none" : "Statuses");
    for (std::size_t index = 0; index < statuses.size(); ++index) {
        writeLine(8 + static_cast<int>(index), statuses[index]);
    }
	refresh();
	return layout;
}

ViewLayout RendererCore::render(const Battle& game, ActionResult lastAction,
	std::optional<AbilityResult> abilityResult, std::optional<Position> cursor, const UiState& ui) const {
	erase();
	ViewLayout layout;
	const auto& state = game.state();
	const auto& field = state.field();
	constexpr int cameraRadius = 10;
	constexpr int viewportSize = cameraRadius * 2 + 1;
	constexpr int cellSize = 2;
	constexpr int inventoryWidth = 18;
	const bool sidebar = COLS >= 76 && LINES >= 20;
	constexpr int panelWidth = 30;
	const auto& player = state.robot(state.playerId());
	const auto statuses = statusLines(player);
    const int statusRows = 1 + static_cast<int>(statuses.size());
    const int panelRows = 9 + statusRows + static_cast<int>(player.abilityCount());
	const int availableColumns = COLS - inventoryWidth - (sidebar ? panelWidth + 2 : 0);
	const int availableRows = LINES - (sidebar ? 0 : panelRows + 1);
	if (availableColumns < cellSize || availableRows < cellSize) {
		mvaddnstr(0, 0, "Terminal too small. Use menu key.", std::max(0, COLS - 1));
		refresh();
		return layout;
	}
	const auto visibleSize = [](int available, int fieldSize) {
		int size = std::min({viewportSize, fieldSize, available / cellSize});
		if (size > 1 && size % 2 == 0) --size;
		return size;
	};
	const int visibleWidth = visibleSize(availableColumns, field.width());
	const int visibleHeight = visibleSize(availableRows, field.height());
	const Position playerPosition = state.positionOf(state.playerId());
	const int cameraX = std::clamp(playerPosition.x() - visibleWidth / 2, 0, field.width() - visibleWidth);
	const int cameraY = std::clamp(playerPosition.y() - visibleHeight / 2, 0, field.height() - visibleHeight);
	layout.map = {inventoryWidth, 0, visibleWidth * cellSize, visibleHeight * cellSize};
	layout.camera = Position(cameraX, cameraY);
	layout.cellSize = cellSize;
	for (int y = 0; y < visibleHeight; ++y) {
		for (int x = 0; x < visibleWidth; ++x) {
			const Position position(cameraX + x, cameraY + y);
			auto pair = cellColor(state, position, ui.display);
            char displaySymbol = cellSymbol(state, position);
            if (ui.display == DisplayMode::StatusCells && state.isVisibleToPlayer(position)
                && state.field().cellAt(position).hasStatuses() && !state.robotAt(position) && !state.factoryAt(position)
                && styles_[3].count('!')) displaySymbol = '!';
            const auto& palette = styles_.at(static_cast<std::size_t>(ui.display));
            const auto style = palette.find(displaySymbol);
            if (style != palette.end()) {
                displaySymbol = style->second.symbol;
                pair = static_cast<short>(16 + style->second.color);
            }
			const auto color = has_colors() ? COLOR_PAIR(pair)
				: (ui.display != DisplayMode::Standard && pair != ConsoleColors::Neutral ? A_BOLD : A_NORMAL);
			const auto highlight = cursor && *cursor == position ? A_REVERSE : A_NORMAL;
			const auto symbol = static_cast<chtype>(displaySymbol) | color | highlight;
			for (int dy = 0; dy < cellSize; ++dy) {
				for (int dx = 0; dx < cellSize; ++dx) {
					mvaddch(layout.map.y + y * cellSize + dy, layout.map.x + x * cellSize + dx, symbol);
				}
			}
		}
	}
	const auto writeInventoryLine = [](int row, const std::string& label) {
		if (row < LINES) mvaddnstr(row, 0, label.c_str(), inventoryWidth - 1);
	};
	const Inventory* inventory = player.inventory();
	const std::size_t firstItem = ui.inventoryPage * inventoryPageSize;
	writeInventoryLine(0, ui.choosingItem ? "Choose item slot" : "Inventory");
	if (!inventory || inventory->size() == 0) {
		writeInventoryLine(1, "(empty)");
	} else {
		writeInventoryLine(1, "Page " + std::to_string(ui.inventoryPage + 1));
		for (std::size_t slot = 0; slot < inventoryPageSize && firstItem + slot < inventory->size(); ++slot) {
			const int row = static_cast<int>(slot) + 2;
			if (row >= LINES) break;
			const std::string label = "[" + std::to_string(slot + 1) + " "
				+ std::string(inventory->at(firstItem + slot).name()) + "]";
			writeInventoryLine(row, label);
			layout.inventoryButtons.push_back({{0, row,
				std::min(inventoryWidth - 1, static_cast<int>(label.size())), 1}, firstItem + slot});
		}
	}
	const int panelX = sidebar ? layout.map.x + layout.map.width + 2 : inventoryWidth;
	const int panelY = sidebar ? 0 : visibleHeight * cellSize;
	const auto writeLine = [&](int line, const std::string& text) {
		const int row = panelY + line;
		if (row < LINES - 1) {
			mvaddnstr(row, panelX, text.c_str(), std::max(0, COLS - panelX - 1));
		}
	};
	writeLine(0, "HP " + std::to_string(player.health()) + "/" + std::to_string(player.maxHealth())
		+ " | Energy " + std::to_string(player.energy()) + "/" + std::to_string(player.maxEnergy()));
	writeLine(1, "Attack " + std::to_string(player.attack()) + " | Rank " + std::to_string(player.rank()));
	writeLine(2, "XP " + std::to_string(player.experience()) + "/" + std::to_string(player.experienceToNextRank()));
    int line = 3;
    writeLine(line++, statuses.empty() ? "Statuses: none" : "Statuses");
    for (const auto& status : statuses) writeLine(line++, status);
	writeLine(line++, "Position " + std::to_string(playerPosition.x()) + ", " + std::to_string(playerPosition.y())
		+ " | View " + std::to_string(visibleWidth) + "x" + std::to_string(visibleHeight));
	writeLine(line++, movementHelp_);
    writeLine(line++, sessionHelp_);
	writeLine(line++, std::string("View: ") + displayName(ui.display));
	const int firstAbilityRow = line;
	for (std::size_t index = 0; index < player.abilityCount(); ++index) {
		const IAbility& ability = player.ability(index);
		const int line = firstAbilityRow + static_cast<int>(index);
		const std::string label = "[" + std::to_string(index + 1) + "] "
			+ std::string(ability.name()) + " (" + std::to_string(ability.energyCost()) + " energy)";
		writeLine(line, label);
		if (panelY + line < LINES && COLS > panelX + 1) {
			layout.abilityButtons.push_back({{panelX, panelY + line,
				std::min(COLS - panelX - 1, static_cast<int>(label.size())), 1}, index});
		}
	}
	const int messageRow = firstAbilityRow + static_cast<int>(player.abilityCount());
	if (ui.itemUsed) {
		writeLine(messageRow, *ui.itemUsed ? "Item used." : "Item cannot be used.");
	} else {
		writeLine(messageRow, abilityResult ? abilityMessage(*abilityResult) : message(lastAction, state.experiencePerKill()));
	}
	if (cursor) writeLine(messageRow + 1, "Confirm target or cancel selection.");
	if (game.status() == GameStatus::Victory) {
		writeLine(messageRow + 1, "VICTORY! Press any key.");
	} else if (game.status() == GameStatus::Defeat) {
		writeLine(messageRow + 1, "DEFEAT. Press any key.");
	}
	refresh();
	return layout;
}

std::vector<std::string> RendererCore::statusLines(const Robot& player) const {
    std::vector<std::string> lines;
    const int fire = player.statusAmount(StatusTypes::Fire);
    const int slow = player.statusAmount(StatusTypes::Slow);
    const int shield = player.statusAmount(StatusTypes::Shield);
    const int overload = player.statusAmount(StatusTypes::Overload);
    const int items = player.statusAmount(StatusTypes::ItemDrop);
    if (fire > 0) lines.push_back("Fire: " + std::to_string(fire) + " turns");
    if (slow > 0) lines.push_back("Slow: " + std::to_string(slow) + " turns");
    if (shield > 0) lines.push_back("Shield: " + std::to_string(shield) + " HP");
    if (overload > 0) lines.push_back("Overload: " + std::to_string(overload) + " charges");
    if (items > 0) lines.push_back("Item drop: " + std::to_string(items) + " units");
    if (player.attackBonusTurns() > 0) {
        lines.push_back("Attack +" + std::to_string(player.attackBonus())
            + ": " + std::to_string(player.attackBonusTurns()) + " turns");
    }
    return lines;
}

short RendererCore::cellColor(const GameState& state, Position position, DisplayMode mode) const {
	const bool visible = state.isVisibleToPlayer(position);
	if (mode == DisplayMode::Walls) {
		return state.isWallKnown(position) || (visible && !state.field().isPassable(position))
			? ConsoleColors::WallHighlight : ConsoleColors::Neutral;
	}
	if (!visible) {
		return ConsoleColors::Neutral;
	}
	if (mode == DisplayMode::StatusCells) {
		return state.field().cellAt(position).hasStatuses()
			? ConsoleColors::StatusHighlight : ConsoleColors::Neutral;
	}
	const auto& player = state.robot(state.playerId());
	const short friendly = mode == DisplayMode::Enemies ? ConsoleColors::Neutral : ConsoleColors::Ally;
	if (const auto id = state.robotAt(position)) {
		return player.isEnemyOf(state.robot(*id)) ? ConsoleColors::Enemy : friendly;
	}
	if (const auto factory = state.factoryAt(position)) {
		return state.factory(*factory).team() != player.team() ? ConsoleColors::Enemy : friendly;
	}
	if (mode == DisplayMode::Enemies) return ConsoleColors::Neutral;
	switch (state.field().cellAt(position).type()) {
	case CellType::Empty: return ConsoleColors::Easy;
	case CellType::Hard: return ConsoleColors::Degree1;
	case CellType::Harder: return ConsoleColors::Degree2;
	case CellType::Hardest: return ConsoleColors::Degree3;
	default: return ConsoleColors::Neutral;
	}
}

char RendererCore::cellSymbol(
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
		return state.factory(*state.factoryAt(position)).team() == player.team() ? 'z' : 'Z';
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

void RendererCore::notice(const std::string& text) const {
    if (LINES > 0) mvaddnstr(LINES - 1, 0, text.c_str(), std::max(0, COLS - 1));
    refresh();
}

void RendererCore::menu(const std::string& title, const std::vector<std::string>& choices, int selected, const std::string& message) const {
    erase();
    mvaddnstr(1, 2, title.c_str(), std::max(0, COLS - 3));
    for (std::size_t i = 0; i < choices.size(); ++i) {
        if (static_cast<int>(i) + 3 >= LINES) break;
        if (static_cast<int>(i) == selected) attron(A_REVERSE);
        mvaddnstr(static_cast<int>(i) + 3, 2, choices[i].c_str(), std::max(0, COLS - 3));
        if (static_cast<int>(i) == selected) attroff(A_REVERSE);
    }
    int row = static_cast<int>(choices.size()) + 5;
    std::istringstream instructions(message);
    std::string line;
    const auto width = static_cast<std::size_t>(std::max(1, COLS - 4));
    while (std::getline(instructions, line) && row < LINES) {
        if (line.empty()) {
            ++row;
            continue;
        }
        for (std::size_t offset = 0; offset < line.size() && row < LINES; offset += width) {
            mvaddnstr(row++, 2, line.c_str() + offset, static_cast<int>(width));
        }
    }
    refresh();
}
