#include "../headers/ConsoleSession.h"
#include "../headers/ConsoleColors.h"
#include <curses.h>
#include <stdexcept>
#include <array>

ConsoleSession::ConsoleSession() {
    if (initscr() == nullptr) {
        throw std::runtime_error("Cannot initialize PDCurses");
    }
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    mousemask(BUTTON1_CLICKED, nullptr);
    curs_set(0);
    if (has_colors() && start_color() != ERR) {
        short gray = COLOR_WHITE;
        short brown = COLOR_YELLOW;
        short darkBrown = COLOR_YELLOW;
        if (can_change_color() && COLORS > 10) {
            if (init_color(8, 550, 550, 550) != ERR) gray = 8;
            if (init_color(9, 650, 350, 150) != ERR) brown = 9;
            if (init_color(10, 350, 180, 80) != ERR) darkBrown = 10;
        }
        // Visuals.json uses a stable order independent of the curses implementation.
        const std::array<short, 8> fileColors{COLOR_BLACK, COLOR_RED, COLOR_GREEN, COLOR_YELLOW,
            COLOR_BLUE, COLOR_MAGENTA, COLOR_CYAN, COLOR_WHITE};
        for (short color = 0; color < 8; ++color) init_pair(16 + color, fileColors[color], COLOR_BLACK);
        init_pair(ConsoleColors::Enemy, COLOR_RED, COLOR_BLACK);
        init_pair(ConsoleColors::Ally, COLOR_BLUE, COLOR_BLACK);
        init_pair(ConsoleColors::Easy, gray, COLOR_BLACK);
        init_pair(ConsoleColors::Degree1, COLOR_GREEN, COLOR_BLACK);
        init_pair(ConsoleColors::Degree2, brown, COLOR_BLACK);
        init_pair(ConsoleColors::Degree3, darkBrown, COLOR_BLACK);
        init_pair(ConsoleColors::WallHighlight, COLOR_BLACK, COLOR_YELLOW);
        init_pair(ConsoleColors::StatusHighlight, COLOR_BLACK, COLOR_CYAN);
    }
}
