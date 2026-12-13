#ifndef OOP_ITEM_DROP_STATUS_H
#define OOP_ITEM_DROP_STATUS_H
#include "IStatus.h"
#include "Item.h"

class GameState;

class ItemDropStatus final : public IStatus {
public:
    explicit ItemDropStatus(Item item);
    StatusTypes type() const override { return StatusTypes::ItemDrop; }
    int amount() const override { return consumed_ ? 0 : item_.amount; }
    bool merge(const IStatus& other) override;
    void onTurnEnd(Robot& owner) override;
    bool expired() const override { return consumed_; }
    void onApply(GameState& state, RobotId owner);

private:
    friend class SaveCodec;
    Item item_;
    bool consumed_ = false;
};

#endif // OOP_ITEM_DROP_STATUS_H
