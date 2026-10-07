#include "../headers/Cell.h"
#include <stdexcept>

Cell::Cell(CellType type) {
	switch (type) {
	case CellType::Empty:
	case CellType::Hard:
	case CellType::Harder:
	case CellType::Hardest:
	case CellType::Wall:
		type_ = type;
		return;
	default:
		throw std::invalid_argument("Invalid CellType");
	}
}

bool Cell::isPassable() const {
	switch (type()) {
	case CellType::Empty:
	case CellType::Hard:
	case CellType::Harder:
	case CellType::Hardest:
		return true;
	}
	return false;
}

int Cell::hardDeg() const {
	switch (type_) {
	case CellType::Wall: return 0;
	case CellType::Empty: return 1;
	case CellType::Hard: return 2;
	case CellType::Harder: return 3;
	case CellType::Hardest: return 4;
	default: throw std::logic_error("Unknown cell type");
	}
}
