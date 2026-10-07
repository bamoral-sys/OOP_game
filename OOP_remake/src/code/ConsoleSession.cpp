#include "../headers/ConsoleSession.h"
#include <curses.h>
#include <stdexcept>

ConsoleSession::ConsoleSession() {
    if (initscr() == nullptr) {
        throw std::runtime_error("Cannot initialize PDCurses");
    }
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
}
