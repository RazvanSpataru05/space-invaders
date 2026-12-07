#pragma once

#include "API/Enums/EnemyType.h"

#include "API/Structs/Vector2.h"

namespace GameLogic
{
	struct EnemyConfig
	{
		Vector2 position{};
		uint16_t health{};
		EnemyType type{};
	};
}