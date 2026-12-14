#include "../headers/ConsoleInput.h"
#include <curses.h>
#include <cctype>

namespace {
int keyCode(const std::string& name) {
    if (name.size() == 1) return name[0];
    if (name == "UP") return KEY_UP;
    if (name == "DOWN") return KEY_DOWN;
    if (name == "LEFT") return KEY_LEFT;
    if (name == "RIGHT") return KEY_RIGHT;
    if (name == "SPACE") return ' ';
    if (name == "ENTER") return '\n';
    if (name == "ESC") return 27;
    if (name == "F5") return KEY_F(5);
    if (name == "F9") return KEY_F(9);
    return ERR;
}
}

ConsoleInput::ConsoleInput(const Config& config) {
    for (const auto& entry : config.controls()) bindings_.emplace(keyCode(entry.second), entry.first);
}

InputEvent ConsoleInput::readEvent() const {
    if (resetPending_) {
        flushinp();
        resetPending_ = false;
    }
    int key = getch();
    if (key == KEY_RESIZE) { resize_term(0, 0); return {InputKind::Resize}; }
    if (key == KEY_MOUSE) {
        MEVENT mouse{};
        if (nc_getmouse(&mouse) == OK && (mouse.bstate & BUTTON1_CLICKED))
            return {InputKind::Click, Command::None, -1, mouse.x, mouse.y};
        return {};
    }
    if (key >= 'A' && key <= 'Z') key = std::tolower(key);
    if (key == '\r' || key == KEY_ENTER) key = '\n';
    const auto found = bindings_.find(key);
    if (found == bindings_.end()) return {};
    const auto& command = found->second;
    if (command == "up") return {InputKind::Command, Command::MoveUp};
    if (command == "down") return {InputKind::Command, Command::MoveDown};
    if (command == "left") return {InputKind::Command, Command::MoveLeft};
    if (command == "right") return {InputKind::Command, Command::MoveRight};
    if (command == "wait") return {InputKind::Command, Command::Wait};
    if (command == "menu") return {InputKind::Command, Command::Quit};
    if (command == "save") return {InputKind::Save};
    if (command == "load") return {InputKind::Load};
    if (command == "confirm") return {InputKind::Confirm};
    if (command == "cancel") return {InputKind::Cancel};
    if (command == "view") return {InputKind::CycleDisplay};
    if (command == "inventory") return {InputKind::ToggleInventory};
    if (command == "previous") return {InputKind::PreviousInventoryPage};
    if (command == "next") return {InputKind::NextInventoryPage};
    if (command.size() == 5 && command.substr(0,4) == "slot")
        return {InputKind::Digit, Command::None, command[4] - '1'};
    return {};
}

Command ConsoleInput::readCommand() const { return readEvent().command; }
