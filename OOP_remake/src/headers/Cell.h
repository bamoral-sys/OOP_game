#ifndef OOP_CELL_H
#define OOP_CELL_H

#include "GameTypes.h"
#include "IStatus.h"
#include "StatusSpec.h"
#include "Inventory.h"
#include <vector>

class Cell
{
public:
	explicit Cell(CellType type);

	bool isPassable() const;
	int hardDeg() const;
	CellType type() const { return type_; };
	bool hasStatuses() const { return !statuses_.empty(); }
	const std::vector<StatusSpec>& statuses() const { return statuses_; }
	bool addStatus(StatusSpec status);
	bool removeStatus(std::size_t index);

private:
	CellType type_;
	std::vector<StatusSpec> statuses_;
};

#endif
