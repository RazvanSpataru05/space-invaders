#include "pch.h"
#include "Utils/WallUtils.h"

namespace Constants = GameLogic::Utils::Constants;
namespace Utils = GameLogic::Utils;

TEST(IsValidIndexTests, AcceptsFirstCell)
{
	EXPECT_TRUE(Utils::IsValidIndex(0, 0, Constants::WALL_ROWS, Constants::WALL_COLS));
}

TEST(IsValidIndexTests, AcceptsLastCell)
{
	EXPECT_TRUE(Utils::IsValidIndex(Constants::WALL_ROWS - 1, Constants::WALL_COLS - 1,
									Constants::WALL_ROWS, Constants::WALL_COLS));
}

TEST(IsValidIndexTests, RejectsRowEqualToRowCount)
{
	EXPECT_FALSE(Utils::IsValidIndex(Constants::WALL_ROWS, 0, Constants::WALL_ROWS, Constants::WALL_COLS));
}

TEST(IsValidIndexTests, RejectsColumnEqualToColumnCount)
{
	EXPECT_FALSE(Utils::IsValidIndex(0, Constants::WALL_COLS, Constants::WALL_ROWS, Constants::WALL_COLS));
}

TEST(IsValidIndexTests, RejectsColumnBeforeFirst)
{
	const size_t col = 0;

	EXPECT_FALSE(Utils::IsValidIndex(0, col - 1, Constants::WALL_ROWS, Constants::WALL_COLS));
}

TEST(IsValidIndexTests, RejectsRowBeforeFirst)
{
	const size_t row = 0;

	EXPECT_FALSE(Utils::IsValidIndex(row - 1, 0, Constants::WALL_ROWS, Constants::WALL_COLS));
}