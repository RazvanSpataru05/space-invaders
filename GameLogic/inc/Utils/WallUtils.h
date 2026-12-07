#pragma once

#include "API/Structs/WallState.h"
#include "API/Utils/GameConstants.h"

#include "Structs/Bounds.h"

#include <cstddef>

namespace GameLogic::Utils
{
	bool IsValidIndex(size_t row, size_t col, size_t rowCount, size_t colCount);

	size_t GetWallCellIndex(size_t row, size_t col);

	Bounds GetWallCellBounds(const WallState& wall, size_t row, size_t col);

	// Calls cellAction(row, col, cellBounds) for every intact cell of the wall.
	// Stops as soon as cellAction returns true and reports whether that happened.
	template <typename CellAction>
	bool ForEachIntactWallCell(const WallState& wall, CellAction&& cellAction)
	{
		for (size_t row = 0; row < Constants::WALL_ROWS; ++row)
		{
			for (size_t col = 0; col < Constants::WALL_COLS; ++col)
			{
				if (wall.cells[GetWallCellIndex(row, col)]
					&& cellAction(row, col, GetWallCellBounds(wall, row, col)))
				{
					return true;
				}
			}
		}
		return false;
	}
}
