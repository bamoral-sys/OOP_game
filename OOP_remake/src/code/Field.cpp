#include "../headers/Field.h"
#include "../headers/Config.h"
#include <limits>
#include "../headers/Cell.h"
#include <algorithm>
#include <array>
#include <random>
#include <stdexcept>
#include <vector>

Field::Field(const Field_config& config) {
	const int width = config.field_width;
	const int height = config.field_height;
	if (width < config.field_min_width || width > config.field_max_width ||
		height < config.field_min_height || height > config.field_max_height)
	{
		throw std::out_of_range("Field dimensions are outside configured limits");
	}
	if (width < 3 || height < 3 || width > std::numeric_limits<int>::max() / height) {
		throw std::out_of_range("Invalid field area");
	}
	width_ = width;
	height_ = height;

	cells_.resize(width_ * height_, Cell(CellType::Empty));
}

void Field::generateMap(int wallPercent, const std::vector<int> hardPercent, unsigned int seed) {
	constexpr std::array<CellType, 3> hardTypes{
		CellType::Hard, CellType::Harder, CellType::Hardest
	};
	if (hardPercent.size() > hardTypes.size()) {
		throw std::invalid_argument("Too many rough terrain percentages");
	}
	if (wallPercent < 0 || wallPercent >= 100) {
		throw std::invalid_argument("Wall percentage must be in [0, 99]");
	}
	int summ = 0;
	for (auto elem : hardPercent) {
		summ += elem;
		if (elem < 0 || elem >= 100 || summ >= 100 || wallPercent + summ > 100) {
			throw std::invalid_argument(
				"Wall percentage must be in [0, 99], "
				"hard percentage in [0, 100], "
				"and their sum at most 100");
		}
	}
	std::mt19937 generator(seed);

	// Количество клеток внутри рамки.
	const int interiorWidth = width_ - 2;
	const int interiorHeight = height_ - 2;
	const int interiorCount = interiorWidth * interiorHeight;

	// Оставляем минимум две соединённые проходимые клетки.
	const int openCount = std::min(interiorCount, std::max(
		2,
		interiorCount - static_cast<int>(1LL * interiorCount * wallPercent / 100)
	));
	std::vector<int> hardCountForEach{};

	for (auto elem : hardPercent) {
		hardCountForEach.emplace_back(static_cast<int>(1LL * interiorCount * elem / 100));
	}

	// Сначала вся карта состоит из стен.
	std::vector<Cell> generated(
		cells_.size(),
		Cell(CellType::Wall)
	);

	// Помечаем клетки, которые уже добавлялись в кандидаты.
	std::vector<bool> discovered(cells_.size(), false);

	std::vector<int> frontier;
	std::vector<int> opened;

	frontier.reserve(interiorCount);
	opened.reserve(openCount);

	// Выбираем стартовую клетку внутри рамки.
	std::uniform_int_distribution<int> startDistribution(
		0,
		interiorCount - 1
	);

	const int start = startDistribution(generator);
	const int startIndex =
		(start / interiorWidth + 1) * width_ +
		start % interiorWidth + 1;

	frontier.push_back(startIndex);
	discovered[startIndex] = true;

	// Расширяем связную область через случайных соседей.
	while (opened.size() <static_cast<std::size_t>(openCount)) {
		std::uniform_int_distribution<std::size_t> pick(
			0,
			frontier.size() - 1
		);

		const std::size_t selected = pick(generator);
		const int index = frontier[selected];

		// Удаляем выбранного кандидата без сдвига остальных.
		frontier[selected] = frontier.back();
		frontier.pop_back();

		generated[index] = Cell(CellType::Empty);
		opened.push_back(index);

		const std::array<int, 4> neighbors{
			index - width_,
			index + width_,
			index - 1,
			index + 1
		};

		for (const int neighbor : neighbors) {
			const int x = neighbor % width_;
			const int y = neighbor / width_;

			// Рамку не открываем, повторных кандидатов не добавляем.
			if (x > 0 && x < width_ - 1 &&
				y > 0 && y < height_ - 1 &&
				!discovered[neighbor]) {
				discovered[neighbor] = true;
				frontier.push_back(neighbor);
			}
		}
	}

	// Случайно выбираем труднопроходимые клетки.
	// Они остаются проходимыми, поэтому связность сохраняется.
	std::shuffle(opened.begin(), opened.end(), generator);
	int ix = 0;
	for (std::size_t i = 0; i < hardCountForEach.size(); ++i) {
		for (int index = 0; index < hardCountForEach[i]; ++index) {
			generated[opened.at(ix++)] = Cell(hardTypes.at(i));
		}
	}
	// Распределяем статусы по перемешанным проходимым клеткам, как рельеф.
	const std::array<StatusSpec, 7> pool{{
		{StatusTypes::Slow, 1, {}},
		{StatusTypes::Overload, 0, {}},
		{StatusTypes::Fire, 3, {}, 3},
		{StatusTypes::Shield, 10, {}},
		{StatusTypes::ItemDrop, 0, Item{ItemType::Health, 20}},
		{StatusTypes::ItemDrop, 0, Item{ItemType::Energy, 15}},
		{StatusTypes::ItemDrop, 0, Item{ItemType::AttackBoost, 5, 3}}
	}};
	std::shuffle(opened.begin(), opened.end(), generator);
	const std::size_t singleCount = opened.size() * 15 / 100;
	const std::size_t doubleCount = opened.size() * 5 / 100;
	std::uniform_int_distribution<std::size_t> pickStatus(0, pool.size() - 1);
	for (std::size_t i = 0; i < singleCount + doubleCount; ++i) {
		Cell& cell = generated[opened[i]];
		cell.addStatus(pool[pickStatus(generator)]);
		if (i >= singleCount) cell.addStatus(pool[pickStatus(generator)]);
	}
	// Заменяем карту только после успешной генерации.
	cells_.swap(generated);
}

Cell& Field::cellAt(const Position& position) {
	if (!isInside(position)) throw std::out_of_range("Invalid position");
	return cells_.at(position.y() * width() + position.x());
}

const Cell& Field::cellAt(const Position& position) const {
	if (!isInside(position)) {
		throw std::out_of_range("Invalid position");
	}
	return cells_.at(position.y() * width() + position.x());
}
