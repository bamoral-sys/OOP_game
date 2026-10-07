#include "../src/headers/Application.h"
#include "../src/headers/ConsoleInput.h"
#include "../src/headers/ConsoleRenderer.h"
#include "../src/headers/ConsoleSession.h"
#include <cassert>
#include <iostream>

// Test console replaces keyboard input and rendering to exercise run() directly.
namespace {
    int playerSpeed = 0;
    int reads = 0;
    int waits = 0;
    int flushes = 0;
    int delays = 0;
    int renders = 0;
    bool stopped = false;
}

ConsoleSession::ConsoleSession() {}

extern "C" int endwin() { return OK; }
extern "C" int flushinp() { ++flushes; return OK; }
extern "C" int napms(int) { ++delays; return OK; }

Command ConsoleInput::readCommand() const {
    ++reads;
    if (reads <= playerSpeed) return Command::None;
    if (reads <= 2 * playerSpeed) return Command::Wait;
    return Command::Quit;
}

void ConsoleRenderer::render(const Game& game, ActionResult lastAction) const {
    ++renders;
    if (playerSpeed == 0) playerSpeed = game.state().robot(game.state().playerId()).speed();
    // Ignored input must not trigger computer turns or factory delays.
    if (flushes == 1) assert(delays == 0);
    if (delays == 0 && lastAction == ActionResult::Waited) ++waits;
    stopped = game.status() == GameStatus::Stopped;
}

int main() {
    assert(Application().run() == 0);
    assert(stopped);
    assert(reads == 2 * playerSpeed + 1 && waits == playerSpeed);
    assert(flushes == 3 && delays > 1);
    // Three initial frames, player actions, quit, and one frame per computer action.
    assert(renders == 3 + playerSpeed + 1 + delays - 1);

    assert(Position(5, 5).shifted(Direction::Up) == Position(5, 4));
    assert(Position(5, 5).shifted(Direction::Down) == Position(5, 6));
    assert(Position(5, 5).shifted(Direction::Left) == Position(4, 5));
    assert(Position(5, 5).shifted(Direction::Right) == Position(6, 5));
    assert(Cell(CellType::Wall).hardDeg() == 0);
    assert(Cell(CellType::Empty).hardDeg() == 1);
    assert(Cell(CellType::Hard).hardDeg() == 2);
    assert(Cell(CellType::Harder).hardDeg() == 3);
    assert(Cell(CellType::Hardest).hardDeg() == 4);
    std::cout << "Round integration checks passed\n";
}
