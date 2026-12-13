#ifndef OOP_SLOW_STATUS_H
#define OOP_SLOW_STATUS_H
#include "IStatus.h"

class SlowStatus final : public IStatus {
public:
    int turns() const { return turns_; };
    explicit SlowStatus(int turns);
    StatusTypes type() const override { return StatusTypes::Slow; }
    int amount() const override { return turns_; }
    bool merge(const IStatus& other) override;
    void onTurnEnd(Robot& owner) override;
    bool expired() const override { return turns_ == 0; }

private:
    friend class SaveCodec;
    int turns_;
};

#endif // OOP_SLOW_STATUS_H
