#include "../headers/ConsoleUi.h"

DisplayMode nextDisplayMode(DisplayMode current) {
    switch (current) {
    case DisplayMode::Standard: return DisplayMode::Enemies;
    case DisplayMode::Enemies: return DisplayMode::Walls;
    case DisplayMode::Walls: return DisplayMode::StatusCells;
    case DisplayMode::StatusCells: return DisplayMode::Standard;
    }
    return DisplayMode::Standard;
}

