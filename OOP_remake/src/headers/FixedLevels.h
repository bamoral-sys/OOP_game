#ifndef OOP_FIXED_LEVELS_H
#define OOP_FIXED_LEVELS_H
#include "Config.h"
#include "LevelGeneration.h"

class FixedLevels {
public:
    static constexpr GameMode mode = GameMode::Fixed;
    std::size_t levelCount(const Config& config) const { return config.levels().size(); }
    bool hasLevel(std::size_t index, const Config& config) const { return index < config.levels().size(); }
    void validate(const Config& config, Difficulty difficulty) const;
    GameState build(std::size_t index, const Config& config, Difficulty difficulty, unsigned int seed) const;
};

#endif // OOP_FIXED_LEVELS_H
