#ifndef OOP_CONSOLE_SESSION_H
#define OOP_CONSOLE_SESSION_H
#include <curses.h>

class ConsoleSession {
public:
    ConsoleSession();
    ~ConsoleSession() { endwin(); }
    ConsoleSession(const ConsoleSession&) = delete;
    ConsoleSession& operator=(const ConsoleSession&) = delete;
};
#endif