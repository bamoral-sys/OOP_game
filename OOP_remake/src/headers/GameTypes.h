#ifndef OOP_GAMETYPES_H
#define OOP_GAMETYPES_H

#include <cstddef>


using RobotId = std::size_t;

enum class Team {
	Allies,
	Enemies
};

enum class Direction {
	Up,
	Down,
	Left,
	Right
};

enum class Command {
	MoveUp,
	MoveDown,
	MoveLeft,
	MoveRight,
	Wait,
	Quit,
	None
};

enum class InteractionResult {
	Attacked,
	Healed,
	TargetDestroyed,
	NoEffect
};

enum class ActionResult {
	Moved,
	Attacked,
	Healed,
	TargetDestroyed,
	Waited,
	OutOfBounds,
	Blocked,
	InvalidRobot,
	NoEffect,
	GameFinished,
	Tried,
	Slowed
};

enum class GameStatus {
	InProgress,
	Victory,
	Defeat,
	Stopped
};

inline bool consumesTurn(ActionResult result) {
	return result == ActionResult::Moved || result == ActionResult::Attacked
		|| result == ActionResult::Healed || result == ActionResult::TargetDestroyed
		|| result == ActionResult::Waited || result == ActionResult::Tried
		|| result == ActionResult::Slowed;
}

enum class CellType {
	Wall,
	Empty,
	Hard,
	Harder,
	Hardest
};

enum class StatsType {
	Standart,
	Player
};

enum class FactoryActionResult {
	Placed,
	NoEffect
};

enum class StatusTypes
{
	Fire,
	Slow,
	Overload,
	Shield,
	ItemDrop
};

#endif // !OOP_GAMETYPES_H
