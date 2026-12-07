#include "pch.h"
#include "Utils/EnemyUtils.h"

namespace GameLogic::Utils
{
	bool CheckEdge(const EnemyState& enemy, float direction)
	{
		return (direction < 0.0f && enemy.position.x < Constants::WIDTH_OFFSET) ||
				(direction > 0.0f && (enemy.position.x + Constants::SHIP_WIDTH) > (Constants::SCREEN_WIDTH - Constants::WIDTH_OFFSET));
	}

	void UpdateEnemyHorizontalPosition(EnemyState& enemy, const GameProgress& progress, size_t remainingEnemies, size_t totalEnemies, float dt)
	{
		const float speed = progress.baseEnemySpeed * (static_cast<float>(totalEnemies) / static_cast<float>(remainingEnemies));
		enemy.position.x += (speed * dt) * progress.enemyDirection;
	}

	void UpdateEnemyVerticalPosition(EnemyState& enemy, const GameProgress& progress, float dt)
	{
		enemy.position.y += (progress.enemyDropSpeed * dt);
	}

	std::optional<std::uniform_int_distribution<size_t>> GetUniformEnemyDistribution(int max)
	{
		if (max == 0) return std::nullopt;

		return std::uniform_int_distribution<size_t>(std::max(0, max - Constants::BOTTOM_ROWS_ENEMY_COUNT), max - 1);
	}

}