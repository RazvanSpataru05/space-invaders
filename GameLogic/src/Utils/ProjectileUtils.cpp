#include "pch.h"
#include "Utils/ProjectileUtils.h"

namespace GameLogic::Utils
{
	void UpdateProjectilePosition(GameLogic::ProjectileState& projectile, float dt)
	{
		projectile.position.y += (projectile.velocity * dt);
	}
}