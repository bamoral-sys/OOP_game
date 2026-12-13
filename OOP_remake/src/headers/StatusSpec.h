#ifndef OOP_STATUS_SPEC_H
#define OOP_STATUS_SPEC_H
#include "IStatus.h"
#include "Item.h"
#include <memory>
#include <optional>

struct StatusSpec {
    StatusTypes type;
    int amount = 0;
    std::optional<Item> item;
    int damage = 0;
    bool isValid() const;
    std::unique_ptr<IStatus> create() const;
};

#endif // OOP_STATUS_SPEC_H
