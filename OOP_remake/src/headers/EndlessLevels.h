#ifndef OOP_ENDLESS_LEVELS_H
#define OOP_ENDLESS_LEVELS_H
#include "Config.h"
#include "LevelGeneration.h"

class EndlessLevels {
public:
    static constexpr GameMode mode = GameMode::Endless;
    std::size_t levelCount(const Config&) const { return 0; }
    bool hasLevel(std::size_t, const Config&) const { return true; }
    void validate(const Config&, Difficulty) const {}
    GameState build(std::size_t index, const Config& config, Difficulty difficulty, unsigned int seed) const {
        return generateLevel(index, config, difficulty, seed);
    }
};

#endif // OOP_ENDLESS_LEVELS_H
