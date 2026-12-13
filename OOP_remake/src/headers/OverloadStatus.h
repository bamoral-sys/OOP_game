#ifndef OOP_OVERLOAD_STATUS_H
#define OOP_OVERLOAD_STATUS_H
#include "IStatus.h"

class OverloadStatus final : public IStatus {
public:
    StatusTypes type() const override { return StatusTypes::Overload; }
    int amount() const override { return consumed_ ? 0 : 1; }
    bool merge(const IStatus& other) override;
    void onTurnEnd(Robot& /*owner*/) override {}
    bool expired() const override { return consumed_; }
    void consume() { consumed_ = true; }

private:
    friend class SaveCodec;
    
    bool consumed_ = false;
};

#endif // OOP_OVERLOAD_STATUS_H
