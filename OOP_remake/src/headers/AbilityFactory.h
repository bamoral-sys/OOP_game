#ifndef OOP_ABILITY_FACTORY_H
#define OOP_ABILITY_FACTORY_H
#include "IAbility.h"
#include "AbilityConfig.h"
#include <array>
#include <memory>

inline constexpr std::array abilityTypes{
    AbilityType::AreaStrike, AbilityType::RangedStrike,
    AbilityType::Heal, AbilityType::Teleport
};

bool isWithinAbilityRange(Position origin, Position target, int radius);

std::unique_ptr<IAbility> makeAbility(AbilityType type, const AbilityConfig& config);

#endif // OOP_ABILITY_FACTORY_H
