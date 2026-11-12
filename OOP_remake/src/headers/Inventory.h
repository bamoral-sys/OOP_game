#pragma once
#include <cstddef>
#include <vector>
#include <string_view>

class Robot;

enum class ItemType { Health, Energy, AttackBoost };

struct Item {
    ItemType type;
    int amount;
    int duration = 0;
    bool isValid() const;
    std::string_view name() const;
};

class Inventory {
public:
    std::size_t size() const { return items_.size(); }
    const Item& at(std::size_t index) const { return items_.at(index); }
    bool add(Item item);
    bool use(std::size_t index, Robot& robot);

private:
    std::vector<Item> items_;
};
