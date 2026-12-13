#ifndef OOP_SHIELD_STATUS_H
#define OOP_SHIELD_STATUS_H
#include "IStatus.h"

class ShieldStatus final : public IStatus {
public:
    int capacity() const { return capacity_; };
    explicit ShieldStatus(int capacity);
    StatusTypes type() const override { return StatusTypes::Shield; }
    int amount() const override { return capacity_; }
    bool merge(const IStatus& other) override;
    void onTurnEnd(Robot& /*owner*/) override {}
    bool expired() const override { return capacity_ == 0; }
    int absorb(int damage);

private:
    friend class SaveCodec;
    int capacity_;
};

#endif // OOP_SHIELD_STATUS_H
