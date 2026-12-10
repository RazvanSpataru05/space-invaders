#pragma once

#include "API/Structs/EnemyState.h"

#include <cstdint>
#include <vector>

namespace GameLogic
{
	struct LevelConfig
	{
		std::vector<EnemyState> enemies;
		bool hasBoss{};
	};
}
