#ifndef OOP_ITEM_H
#define OOP_ITEM_H
#include <string_view>

enum class ItemType { Health, Energy, AttackBoost };

struct Item {
    ItemType type;
    int amount;
    int duration = 0;
    bool isValid() const;
    std::string_view name() const;
};

#endif // OOP_ITEM_H
