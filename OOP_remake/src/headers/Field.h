#ifndef OOP_FIELD_H
#define OOP_FIELD_H

#include "Position.h"
#include "Cell.h"
struct Field_config;
#include <vector>
#include <random>

class Field
{
public:
	explicit Field(const Field_config& config);

	void generateMap(
		int wallPercent,
		const std::vector<int> hardPercent,
		unsigned int seed
	);

	int width() const {
		return width_;
	};
	int height() const {
		return height_;
	};

	bool isInside(const Position& position) const { return position.x() >= 0 && position.x() < width_ && position.y() >= 0 && position.y() < height_; }
	bool isPassable(const Position& position) const { return cellAt(position).isPassable(); }
	int hardDeg(const Position& position) const { return cellAt(position).hardDeg(); }
	const Cell& cellAt(const Position& position) const;
	Cell& cellAt(const Position& position);

private:
    friend class SaveCodec;
	int width_;
	int height_;
	std::vector<Cell> cells_;
};

#endif

