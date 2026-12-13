#ifndef OOP_I_STATUS_H
#define OOP_I_STATUS_H
#include "GameTypes.h"

class Robot;

class IStatus {
public:
    virtual ~IStatus() = 0;
    virtual StatusTypes type() const = 0;
    virtual int amount() const = 0;
    virtual bool merge(const IStatus& other) = 0;
    virtual void onTurnEnd(Robot& owner) = 0;
    virtual bool expired() const = 0;
};

inline IStatus::~IStatus() = default;

#endif // OOP_I_STATUS_H
