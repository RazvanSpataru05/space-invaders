#pragma once

#include "API/Structs/Vector2.h"

namespace GameLogic
{
	struct UFOState
	{
		Vector2 position{};
		float direction{};	// 1: moves to the right, -1: moves to the left

		UFOState(float d, Vector2 p) :
			position{ p }, direction{ d } {}
	};
}
