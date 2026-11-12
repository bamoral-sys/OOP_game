#pragma once
#include "GameTypes.h"
#include "Inventory.h"
#include <memory>
#include <optional>

class GameState;
class Robot;

class IStatus {
public:
    virtual ~IStatus() = 0;
    virtual StatusTypes type() const = 0;
    virtual bool merge(const IStatus& other) = 0;
    virtual void onTurnEnd(Robot& owner) = 0;
    virtual bool expired() const = 0;
};

inline IStatus::~IStatus() = default;

struct StatusSpec {
    StatusTypes type;
    int amount = 0;
    std::optional<Item> item;
    int damage = 0;
    bool isValid() const;
    std::unique_ptr<IStatus> create() const;
};

class SlowStatus final : public IStatus {
public:
    int turns() const { return turns_; };
    explicit SlowStatus(int turns);
    StatusTypes type() const override { return StatusTypes::Slow; }
    bool merge(const IStatus& other) override;
    void onTurnEnd(Robot& owner) override;
    bool expired() const override { return turns_ == 0; }

private:
    int turns_;
};

class OverloadStatus final : public IStatus {
public:
    StatusTypes type() const override { return StatusTypes::Overload; }
    bool merge(const IStatus& other) override;
    void onTurnEnd(Robot& /*owner*/) override {}
    bool expired() const override { return consumed_; }
    void consume() { consumed_ = true; }

private:
    
    bool consumed_ = false;
};

class BurnStatus final : public IStatus {
public:
    int turns() const { return turns_; };
    BurnStatus(int turns, int damage);
    StatusTypes type() const override { return StatusTypes::Fire; }
    bool merge(const IStatus& other) override;
    void onTurnEnd(Robot& owner) override;
    bool expired() const override { return turns_ == 0; }

private:
    int turns_;
    int damage_;
};

class ShieldStatus final : public IStatus {
public:
    int capacity() const { return capacity_; };
    explicit ShieldStatus(int capacity);
    StatusTypes type() const override { return StatusTypes::Shield; }
    bool merge(const IStatus& other) override;
    void onTurnEnd(Robot& /*owner*/) override {}
    bool expired() const override { return capacity_ == 0; }
    int absorb(int damage);

private:
    int capacity_;
};

class ItemDropStatus final : public IStatus {
public:
    explicit ItemDropStatus(Item item);
    StatusTypes type() const override { return StatusTypes::ItemDrop; }
    bool merge(const IStatus& other) override;
    void onTurnEnd(Robot& owner) override;
    bool expired() const override { return consumed_; }
    void onApply(GameState& state, RobotId owner);

private:
    Item item_;
    bool consumed_ = false;
};
