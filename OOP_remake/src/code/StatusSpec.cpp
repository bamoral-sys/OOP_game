#include "../headers/StatusSpec.h"
#include "../headers/SlowStatus.h"
#include "../headers/OverloadStatus.h"
#include "../headers/BurnStatus.h"
#include "../headers/ShieldStatus.h"
#include "../headers/ItemDropStatus.h"
#include <stdexcept>

bool StatusSpec::isValid() const {
    if (type != StatusTypes::Fire && damage != 0) return false;
    switch (type) {
    case StatusTypes::Slow:
    case StatusTypes::Shield: return amount > 0 && !item;
    case StatusTypes::Fire: return amount > 0 && damage > 0 && !item;
    case StatusTypes::Overload: return amount == 0 && !item;
    case StatusTypes::ItemDrop: return amount == 0 && item && item->isValid();
    }
    return false;
}

std::unique_ptr<IStatus> StatusSpec::create() const {
    if (!isValid()) throw std::invalid_argument("Invalid status specification");
    switch (type) {
    case StatusTypes::Slow: return std::make_unique<SlowStatus>(amount);
    case StatusTypes::Fire: return std::make_unique<BurnStatus>(amount, damage);
    case StatusTypes::Shield: return std::make_unique<ShieldStatus>(amount);
    case StatusTypes::Overload: return std::make_unique<OverloadStatus>();
    case StatusTypes::ItemDrop: return std::make_unique<ItemDropStatus>(*item);
    }
    throw std::invalid_argument("Unknown status type");
}
