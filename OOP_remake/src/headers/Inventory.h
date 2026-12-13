#ifndef OOP_INVENTORY_H
#define OOP_INVENTORY_H
#include <cstddef>
#include <vector>
#include <string_view>

class Robot;

#include "Item.h"

class Inventory {
public:
    std::size_t size() const { return items_.size(); }
    const Item& at(std::size_t index) const { return items_.at(index); }
    bool add(Item item);
    bool use(std::size_t index, Robot& robot);

private:
    std::vector<Item> items_;
};

#endif // OOP_INVENTORY_H
