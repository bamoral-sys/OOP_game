#include "../headers/Position.h"
#include <stdexcept>

Position Position::shifted(Direction direction) const {
	switch (direction) {
	case Direction::Up: return shifted(0, -1);
	case Direction::Down: return shifted(0, 1);
	case Direction::Left: return shifted(-1, 0);
	case Direction::Right: return shifted(1, 0);
	default: throw std::invalid_argument("Invalid movement direction");
	}
}
