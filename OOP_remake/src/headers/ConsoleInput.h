#ifndef OOP_CONSOLEINPUT_H
#define OOP_CONSOLEINPUT_H
#include "GameTypes.h"
#include "ConsoleUi.h"

class ConsoleInput
{
public:
	Command readCommand() const;
	InputEvent readEvent() const;
};

#endif
