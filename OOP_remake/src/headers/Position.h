#ifndef OOP_POSITION_H
#define OOP_POSITION_H
#include "GameTypes.h"


class Position {
public:
	Position(int x, int y) : x_(x), y_(y) {}

	int x() const {
		return x_;
	}
	int y() const {
		return y_;
	}

	Position shifted(int dx, int dy) const { return Position(x() + dx, y() + dy); }
	Position shifted(Direction direction) const;
	bool operator==(const Position& other) const { return x() == other.x() && y() == other.y(); }

private:
	int x_;
	int y_;
};

#endif 
