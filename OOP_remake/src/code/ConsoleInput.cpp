#include "../headers/ConsoleInput.h"
#include <curses.h>

Command ConsoleInput::readCommand() const {
	switch (getch()) {
	case KEY_UP: case 'w': case 'W': return Command::MoveUp;
	case KEY_DOWN: case 's': case 'S': return Command::MoveDown;
	case KEY_LEFT: case 'a': case 'A': return Command::MoveLeft;
	case KEY_RIGHT: case 'd': case 'D': return Command::MoveRight;
	case ' ': case '.': return Command::Wait;
	case 27: case 'q': case 'Q': return Command::Quit;
	default: return Command::None;
	}
	
}
