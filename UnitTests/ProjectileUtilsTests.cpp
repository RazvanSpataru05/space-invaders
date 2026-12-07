#include "pch.h"
#include "Utils/ProjectileUtils.h"

namespace Utils = GameLogic::Utils;

class UpdateProjectilePositionTests : public ::testing::Test
{
protected:
	static GameLogic::ProjectileState ProjectileWithVelocity(float velocity)
	{
		return GameLogic::ProjectileState{ GameLogic::Vector2{ 300.0f, 600.0f }, velocity, 1u };
	}
};

TEST_F(UpdateProjectilePositionTests, MovesUpWhenVelocityIsNegative)
{
	auto projectile = ProjectileWithVelocity(-400.0f);

	Utils::UpdateProjectilePosition(projectile, 0.5f);

	EXPECT_FLOAT_EQ(projectile.position.y, 400.0f);
}

TEST_F(UpdateProjectilePositionTests, MovesDownWhenVelocityIsPositive)
{
	auto projectile = ProjectileWithVelocity(400.0f);

	Utils::UpdateProjectilePosition(projectile, 0.5f);

	EXPECT_FLOAT_EQ(projectile.position.y, 800.0f);
}

TEST_F(UpdateProjectilePositionTests, DoesNotChangeX)
{
	auto projectile = ProjectileWithVelocity(-400.0f);

	Utils::UpdateProjectilePosition(projectile, 0.5f);

	EXPECT_FLOAT_EQ(projectile.position.x, 300.0f);
}

TEST_F(UpdateProjectilePositionTests, DoesNotMoveWhenNoTimePassed)
{
	auto projectile = ProjectileWithVelocity(-400.0f);

	Utils::UpdateProjectilePosition(projectile, 0.0f);

	EXPECT_FLOAT_EQ(projectile.position.y, 600.0f);
}