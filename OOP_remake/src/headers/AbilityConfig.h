#ifndef OOP_ABILITY_CONFIG_H
#define OOP_ABILITY_CONFIG_H
#include "AreaStrikeConfig.h"
#include "RangedStrikeConfig.h"
#include "HealConfig.h"
#include "TeleportConfig.h"

struct AbilityConfig {
    using AreaStrike = AreaStrikeConfig;
    AreaStrike areaStrike;
    using RangedStrike = RangedStrikeConfig;
    RangedStrike rangedStrike;
    using Heal = HealConfig;
    Heal heal;
    using Teleport = TeleportConfig;
    Teleport teleport;
};

#endif // OOP_ABILITY_CONFIG_H
