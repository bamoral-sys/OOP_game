#include "../headers/ConsoleInput.h"
#include <curses.h>

namespace {
Command commandForKey(int key) {
	switch (key) {
	case KEY_UP: case 'w': case 'W': return Command::MoveUp;
	case KEY_DOWN: case 's': case 'S': return Command::MoveDown;
	case KEY_LEFT: case 'a': case 'A': return Command::MoveLeft;
	case KEY_RIGHT: case 'd': case 'D': return Command::MoveRight;
	case ' ': case '.': return Command::Wait;
	case 27: case 'q': case 'Q': return Command::Quit;
	default: return Command::None;
	}
}
}

InputEvent ConsoleInput::readEvent() const {
	const int key = getch();
	if (key >= '1' && key <= '9') return {InputKind::Digit, Command::None, key - '1'};
	if (key == 'v' || key == 'V') return {InputKind::CycleDisplay};
	if (key == 'i' || key == 'I') return {InputKind::ToggleInventory};
	if (key == '[') return {InputKind::PreviousInventoryPage};
	if (key == ']') return {InputKind::NextInventoryPage};
	if (key == 27) return {InputKind::Cancel};
	if (key == '\n' || key == '\r' || key == KEY_ENTER) return {InputKind::Confirm};
	if (key == KEY_RESIZE) {
		resize_term(0, 0);
		return {InputKind::Resize};
	}
	if (key == KEY_MOUSE) {
		MEVENT mouse{};
		if (nc_getmouse(&mouse) == OK && (mouse.bstate & BUTTON1_CLICKED)) {
			return {InputKind::Click, Command::None, -1, mouse.x, mouse.y};
		}
		return {};
	}

	const Command command = commandForKey(key);
	if (command == Command::None) return {};
	return {InputKind::Command, command};
}

Command ConsoleInput::readCommand() const {
	return commandForKey(getch());
}
