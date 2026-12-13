#include "../headers/LevelGeneration.h"
#include "../headers/LevelBuilder.h"
#include <algorithm>

GameState generateLevel(std::size_t index, const Config& config, Difficulty difficulty, unsigned int seed) {
    const Config settings = config.forLevel(index, difficulty, seed);
    GameState state = LevelBuilder().build(settings);
    std::vector<Position> freeCells;
    for (int y = 0; y < state.field().height(); ++y) {
        for (int x = 0; x < state.field().width(); ++x) {
            Position position(x, y);
            if (state.field().isPassable(position)) freeCells.push_back(position);
        }
    }
    std::mt19937 generator(seed);
    std::shuffle(freeCells.begin(), freeCells.end(), generator);
    const std::size_t percent = std::min<std::size_t>(90, 20 + std::min<std::size_t>(index, 14) * 5);
    const auto count = freeCells.size() * percent / 100;
    std::size_t existing = 0;
    for (const auto& position : freeCells) if (state.field().cellAt(position).hasStatuses()) ++existing;
    for (const auto& position : freeCells) {
        if (existing >= count) break;
        auto& cell = state.field().cellAt(position);
        if (cell.hasStatuses()) continue;
        const int type = std::uniform_int_distribution<int>(0, 3)(generator);
        const StatusSpec pool[] = {{StatusTypes::Slow, 1, {}}, {StatusTypes::Overload, 0, {}},
            {StatusTypes::Fire, 2, {}, 3}, {StatusTypes::Shield, 10, {}}};
        cell.addStatus(pool[type]);
        ++existing;
    }
    return state;
}

