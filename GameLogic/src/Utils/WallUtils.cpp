#include "pch.h"
#include "Utils/WallUtils.h"

namespace GameLogic::Utils
{
	bool IsValidIndex(size_t row, size_t col, size_t rowCount, size_t colCount)
	{
		return row < rowCount && col < colCount;
	}

	size_t GetWallCellIndex(size_t row, size_t col)
	{
		return row * Constants::WALL_COLS + col;
	}

	Bounds GetWallCellBounds(const WallState& wall, size_t row, size_t col)
	{
		const float x = wall.position.x + static_cast<float>(col) * Constants::CELL_SIZE;
		const float y = wall.position.y + static_cast<float>(row) * Constants::CELL_SIZE;
		return GetBounds(Vector2(x, y), Constants::CELL_SIZE);
	}
}
