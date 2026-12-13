#ifndef OOP_INPUT_EVENT_H
#define OOP_INPUT_EVENT_H
#include "ConsoleUi.h"

struct InputEvent {
    InputKind kind = InputKind::None;
    Command command = Command::None;
    int slot = -1;
    int x = 0;
    int y = 0;
};

#endif // OOP_INPUT_EVENT_H
