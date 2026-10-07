#ifndef OOP_CELL_H
#define OOP_CELL_H

#include "GameTypes.h"

class Cell
{
public:
	explicit Cell(CellType type);

	bool isPassable() const;
	int hardDeg() const;
	CellType type() const { return type_; };

private:
	CellType type_;
};

#endif