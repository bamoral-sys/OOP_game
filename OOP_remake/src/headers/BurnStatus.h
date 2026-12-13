#ifndef OOP_BURN_STATUS_H
#define OOP_BURN_STATUS_H
#include "IStatus.h"

class BurnStatus final : public IStatus {
public:
    int turns() const { return turns_; };
    BurnStatus(int turns, int damage);
    StatusTypes type() const override { return StatusTypes::Fire; }
    int amount() const override { return turns_; }
    bool merge(const IStatus& other) override;
    void onTurnEnd(Robot& owner) override;
    bool expired() const override { return turns_ == 0; }

private:
    friend class SaveCodec;
    int turns_;
    int damage_;
};

#endif // OOP_BURN_STATUS_H
