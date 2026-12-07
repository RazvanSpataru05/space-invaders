#pragma once

#include "API/Structs/ProjectileState.h"

namespace GameLogic::Utils
{
	void UpdateProjectilePosition(GameLogic::ProjectileState& projectile, float dt);
}