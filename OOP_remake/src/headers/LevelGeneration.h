#ifndef OOP_LEVEL_GENERATION_H
#define OOP_LEVEL_GENERATION_H
#include "GameState.h"
#include "Config.h"

GameState generateLevel(std::size_t index, const Config& config, Difficulty difficulty, unsigned int seed);

#endif // OOP_LEVEL_GENERATION_H
