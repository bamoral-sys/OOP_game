#include "../headers/Cell.h"

bool Cell::addStatus(StatusSpec status) {
	if (statuses_.size() >= 2 || !status.isValid()) return false;
	statuses_.push_back(status);
	return true;
}

bool Cell::removeStatus(std::size_t index) {
	if (index >= statuses_.size()) return false;
	statuses_.erase(statuses_.begin() + static_cast<std::ptrdiff_t>(index));
	return true;
}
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
