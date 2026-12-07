#include "pch.h"
#include "Utils/WallUtils.h"

namespace Constants = GameLogic::Utils::Constants;
namespace Utils = GameLogic::Utils;

TEST(WallUtilsTests, CellIndexIsRowMajor)
{
	EXPECT_EQ(Utils::GetWallCellIndex(0, 0), 0u);
	EXPECT_EQ(Utils::GetWallCellIndex(0, 5), 5u);
	EXPECT_EQ(Utils::GetWallCellIndex(2, 3), 2 * Constants::WALL_COLS + 3);
}

TEST(WallUtilsTests, CellBoundsAreOffsetFromTheWallByCellSize)
{
	const GameLogic::WallState wall{ GameLogic::Vector2{ 100.0f, 200.0f } };

	const Bounds bounds = Utils::GetWallCellBounds(wall, 2, 3);

	EXPECT_FLOAT_EQ(bounds.x, 100.0f + 3 * Constants::CELL_SIZE);
	EXPECT_FLOAT_EQ(bounds.y, 200.0f + 2 * Constants::CELL_SIZE);
	EXPECT_FLOAT_EQ(bounds.width, Constants::CELL_SIZE);
	EXPECT_FLOAT_EQ(bounds.height, Constants::CELL_SIZE);
}

TEST(WallUtilsTests, VisitsEveryIntactCellOnce)
{
	GameLogic::WallState wall{ GameLogic::Vector2{ 0.0f, 0.0f } };
	wall.cells[Utils::GetWallCellIndex(0, 0)] = false;
	wall.cells[Utils::GetWallCellIndex(4, 7)] = false;

	size_t visited = 0;
	const bool stopped = Utils::ForEachIntactWallCell(wall, [&](size_t, size_t, const Bounds&)
		{
			++visited;
			return false;
		});

	EXPECT_FALSE(stopped);
	EXPECT_EQ(visited, Constants::WALL_ROWS * Constants::WALL_COLS - 2);
}

TEST(WallUtilsTests, SkipsDestroyedCells)
{
	GameLogic::WallState wall{};	// every cell destroyed

	bool visitedAny = false;
	Utils::ForEachIntactWallCell(wall, [&](size_t, size_t, const Bounds&)
		{
			visitedAny = true;
			return false;
		});

	EXPECT_FALSE(visitedAny);
}

TEST(WallUtilsTests, StopsAtTheFirstCellThatAsksToStop)
{
	const GameLogic::WallState wall{ GameLogic::Vector2{ 0.0f, 0.0f } };

	size_t visited = 0;
	size_t stopRow = 0, stopCol = 0;
	const bool stopped = Utils::ForEachIntactWallCell(wall, [&](size_t row, size_t col, const Bounds&)
		{
			++visited;
			stopRow = row;
			stopCol = col;
			return visited == 3;
		});

	EXPECT_TRUE(stopped);
	EXPECT_EQ(visited, 3u);
	EXPECT_EQ(stopRow, 0u);
	EXPECT_EQ(stopCol, 2u);
}
