#include "../headers/AbilityFactory.h"
#include "../headers/AreaStrikeAbility.h"
#include "../headers/RangedStrikeAbility.h"
#include "../headers/HealAbility.h"
#include "../headers/TeleportAbility.h"
#include <algorithm>
#include <cstdlib>
#include <stdexcept>

bool isWithinAbilityRange(Position origin, Position target, int radius) {
    return radius >= 0
        && std::abs(static_cast<long long>(origin.x()) - target.x()) <= radius
        && std::abs(static_cast<long long>(origin.y()) - target.y()) <= radius;
}

std::unique_ptr<IAbility> makeAbility(AbilityType type, const AbilityConfig& config) {
    switch (type) {
    case AbilityType::AreaStrike: return std::make_unique<AreaStrikeAbility>(config.areaStrike);
    case AbilityType::RangedStrike: return std::make_unique<RangedStrikeAbility>(config.rangedStrike);
    case AbilityType::Heal: return std::make_unique<HealAbility>(config.heal);
    case AbilityType::Teleport: return std::make_unique<TeleportAbility>(config.teleport);
    }
    throw std::invalid_argument("Unknown ability type");
}

