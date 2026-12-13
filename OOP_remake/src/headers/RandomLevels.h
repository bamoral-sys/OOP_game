#ifndef OOP_RANDOM_LEVELS_H
#define OOP_RANDOM_LEVELS_H
#include "Config.h"
#include "LevelGeneration.h"

template<std::size_t Count>
class RandomLevels {
public:
    static_assert(Count > 0, "A campaign must have at least one level");
    static constexpr GameMode mode = GameMode::Random;
    std::size_t levelCount(const Config&) const { return Count; }
    bool hasLevel(std::size_t index, const Config&) const { return index < Count; }
    void validate(const Config&, Difficulty) const {}
    GameState build(std::size_t index, const Config& config, Difficulty difficulty, unsigned int seed) const {
        return generateLevel(index, config, difficulty, seed);
    }
};

#endif // OOP_RANDOM_LEVELS_H
