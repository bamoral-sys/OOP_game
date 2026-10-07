#ifndef OOP_LEVEL_BUILDER_H
#define OOP_LEVEL_BUILDER_H
#include "GameState.h"
#include "RankStats.h"
#include "GameTypes.h"
class Config;

class LevelBuilder {
public:
    GameState build(const Config& config) const;
private:
    
    void spawnFactories(GameState& state, const Config& config) const;
    void spawnRobots(GameState& state, const Config& config) const;
};
#endif
