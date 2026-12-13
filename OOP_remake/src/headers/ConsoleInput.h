#ifndef OOP_CONSOLEINPUT_H
#define OOP_CONSOLEINPUT_H
#include "GameTypes.h"
#include "Config.h"
#include <map>
#include "InputEvent.h"

class ConsoleInput
{
public:
	explicit ConsoleInput(const Config& config);
    Command readCommand() const;
	InputEvent readEvent() const;
    void resetBeforeNextRead() const { resetPending_ = true; }
private:
    std::map<int, std::string> bindings_;
    mutable bool resetPending_ = false;
};

#endif
