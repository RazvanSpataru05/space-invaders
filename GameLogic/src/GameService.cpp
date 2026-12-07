#include "pch.h"
#include "GameService.h"

#include "Structs/Bounds.h"

#include "Utils/Constants.h"
#include "Utils/EnemyUtils.h"
#include "Utils/ProjectileUtils.h"
#include "Utils/WallUtils.h"

#include <algorithm>

namespace GameLogic
{
	namespace
	{
		namespace Constants = Utils::Constants;

		float GetDistanceToExit(const UFOState& ufo) noexcept
		{
			return ufo.direction > 0.0f
				? Constants::SCREEN_WIDTH - ufo.position.x
				: ufo.position.x;
		}

		bool IsOutsideScreenVertically(const ProjectileState& projectile) noexcept
		{
			return projectile.position.y < 0.0f || projectile.position.y > Constants::SCREEN_HEIGHT;
		}
	}

	GameService::GameService(GameConfig config, uint32_t seed) :
		m_config{ std::move(config) },
		m_progress{ m_config },
		m_generator{ seed }
	{}

	// ---------------------------------------------------------------- observers

	void GameService::Subscribe(IGameEventObserver* observer)
	{
		if (observer && std::find(m_observers.begin(), m_observers.end(), observer) == m_observers.end())
		{
			m_observers.emplace_back(observer);
		}
	}

	void GameService::Unsubscribe(IGameEventObserver* observer)
	{
		std::erase(m_observers, observer);
	}

	void GameService::NotifyObservers(EventType event)
	{
		for (const auto& observer : m_observers)
		{
			observer->OnGameEvent(event);
		}
	}

	// ---------------------------------------------------------------- game flow

	void GameService::StartLevel() noexcept
	{
		Reset();

		SpawnEnemies();
		m_gameState = GameState::PLAYING;
	}

	void GameService::Reset() noexcept
	{
		m_progress.Reset(m_config);
		m_entities.Reset(m_config.playerLivesCount);
		InitializeWalls();

		m_ufoScoreIndex = 0;
	}

	void GameService::Pause() noexcept
	{
		if (m_gameState == GameState::PLAYING)
		{
			m_gameState = GameState::PAUSED;
		}
	}

	void GameService::Resume() noexcept
	{
		if (m_gameState == GameState::PAUSED)
		{
			m_gameState = GameState::PLAYING;
		}
	}

	bool GameService::SelectLevel(size_t level) noexcept
	{
		if (level >= m_config.levels.size()) return false;

		m_currentLevel = level;
		return true;
	}

	bool GameService::HasNextLevel() const noexcept
	{
		return m_currentLevel + 1 < m_config.levels.size();
	}

	void GameService::Update(float deltaTime) noexcept
	{
		if (m_gameState != GameState::PLAYING) return;

		if (m_progress.isPlayerRespawning)
		{
			UpdatePlayerRespawn(deltaTime);
			return;
		}

		if (m_entities.boss && !m_entities.boss->isVisible)
		{
			UpdateBossEntrance(deltaTime);
			return;
		}

		CheckCollisions();
		CheckLevelCompletion();
		CheckPlayerDefeat();

		SpawnEnemyProjectile();
		SpawnUFO();

		UpdateEnemies(deltaTime);
		UpdateProjectiles(deltaTime);
		UpdateUFOPosition(deltaTime);
		UpdatePowerUpPosition(deltaTime);
		UpdateActivePowerUpsDuration(deltaTime);
		UpdateBoss(deltaTime);

		m_progress.elapsedTime += deltaTime;

		m_progress.playerShootCooldown += deltaTime;
		m_progress.enemyShootCooldown += deltaTime;
		m_progress.ufoSpawnTimer += deltaTime;
	}

	bool GameService::IsGameplayActive() const noexcept
	{
		return m_progress.elapsedTime >= m_config.startCooldown
			&& m_gameState == GameState::PLAYING;
	}

	bool GameService::CanPlayerAct() const noexcept
	{
		const bool isBossArriving = m_entities.boss && !m_entities.boss->isVisible;

		return IsGameplayActive()
			&& !m_progress.isPlayerRespawning
			&& !isBossArriving;
	}

	void GameService::UpdatePlayerRespawn(float deltaTime)
	{
		m_progress.playerRespawnTimer += deltaTime;
		if (m_progress.playerRespawnTimer >= m_config.playerRespawnDelay)
		{
			m_progress.isPlayerRespawning = false;
			m_entities.player.isVisible = true;
			m_entities.player.position = Constants::PLAYER_SPAWN_POSITION;
		}
	}

	void GameService::UpdateBossEntrance(float deltaTime)
	{
		m_entities.boss->position.y += (m_config.bossEntrySpeed * deltaTime);
		if (m_entities.boss->position.y >= Constants::BOSS_DESIRED_LOCATION.y)
		{
			m_entities.boss->isVisible = true;
		}
	}

	// ---------------------------------------------------------------- player

	void GameService::MovePlayer(Direction direction) noexcept
	{
		if (!CanPlayerAct()) return;

		if (direction == Direction::LEFT)
		{
			m_entities.player.position.x = std::max(m_entities.player.position.x - m_config.playerMovementSpeed,
				Constants::WIDTH_OFFSET);
		}
		else
		{
			m_entities.player.position.x = std::min(m_entities.player.position.x + m_config.playerMovementSpeed,
				Constants::SCREEN_WIDTH - Constants::WIDTH_OFFSET - Constants::SHIP_WIDTH);
		}
	}

	void GameService::Shoot() noexcept
	{
		if (!CanPlayerAct()
			|| m_progress.playerShootCooldown < m_config.playerShootCooldown / m_progress.fireRateMultiplier) return;

		const float x = m_entities.player.position.x;
		const float y = m_entities.player.position.y;

		SpawnPlayerProjectile(Vector2(x + Constants::SHIP_WIDTH * 0.5f, y));

		if (m_progress.multiShot)
		{
			SpawnPlayerProjectile(Vector2(x + Constants::SHIP_WIDTH * 0.33f, y + Constants::SHIP_WIDTH * 0.33f));
			SpawnPlayerProjectile(Vector2(x + Constants::SHIP_WIDTH * 0.66f, y + Constants::SHIP_WIDTH * 0.33f));
		}

		m_progress.playerShootCooldown = 0.0f;
		++m_progress.projectileCount;

		NotifyObservers(EventType::PLAYER_SHOT);
	}

	void GameService::SpawnPlayerProjectile(Vector2 position)
	{
		m_entities.playerProjectiles.emplace_back(position, -m_config.projectileSpeed, m_config.playerProjectileDamage);
	}

	void GameService::OnPlayerHit()
	{
		m_entities.player.livesCount = static_cast<uint8_t>(
			std::max(0, m_entities.player.livesCount - m_config.enemyProjectileDamage));
		NotifyObservers(EventType::PLAYER_HIT);

		if (m_entities.player.livesCount != 0)
		{
			m_progress.isPlayerRespawning = true;
			m_entities.player.isVisible = false;
			m_progress.playerRespawnTimer = 0.0f;
		}
	}

	GameState GameService::GetGameState() const noexcept
	{
		return m_gameState;
	}

	size_t GameService::GetLevel() const noexcept
	{
		return m_currentLevel;
	}

	uint32_t GameService::GetScore() const noexcept
	{
		return m_progress.score;
	}

	PlayerState GameService::GetPlayerState() const noexcept
	{
		return m_entities.player;
	}

	const std::optional<UFOState>& GameService::GetUFOState() const noexcept
	{
		return m_entities.ufo;
	}

	std::optional<float> GameService::GetUFODistanceToExit() const noexcept
	{
		if (!m_entities.ufo) return std::nullopt;

		return GetDistanceToExit(*m_entities.ufo);
	}

	const std::optional<BossState>& GameService::GetBossState() const noexcept
	{
		return m_entities.boss;
	}

	std::span<const EnemyState> GameService::GetEnemiesState() const noexcept
	{
		return m_entities.enemies;
	}

	std::span<const ProjectileState> GameService::GetPlayerProjectilesState() const noexcept
	{
		return m_entities.playerProjectiles;
	}

	std::span<const ProjectileState> GameService::GetEnemyProjectilesState() const noexcept
	{
		return m_entities.enemyProjectiles;
	}

	std::span<const PowerUpPickup> GameService::GetPowerUpPickups() const noexcept
	{
		return m_entities.powerUpPickups;
	}

	std::span<const WallState> GameService::GetWallsState() const noexcept
	{
		return m_entities.wallsState;
	}

	// ---------------------------------------------------------------- spawning

	void GameService::SpawnEnemies() noexcept
	{
		for (const auto& enemyConfig : m_config.levels[m_currentLevel].enemies)
		{
			m_entities.enemies.emplace_back(enemyConfig.position, enemyConfig.health, enemyConfig.type);
		}
	}

	void GameService::SpawnUFO() noexcept
	{
		const bool canSpawn = m_entities.enemies.size() >= m_config.countUFOSpawn && !m_entities.ufo;

		if (!canSpawn)
		{
			// Enemies dropped below countUFOSpawn during the warning window: the UFO will not come
			if (m_progress.ufoApproaching)
			{
				m_progress.ufoApproaching = false;
				NotifyObservers(EventType::UFO_APPROACH_CANCELLED);
			}
			return;
		}

		if (!m_progress.ufoApproaching
			&& m_progress.ufoSpawnTimer >= m_config.ufoSpawnCooldown - Constants::UFO_WARNING_TIME)
		{
			m_progress.ufoApproaching = true;
			NotifyObservers(EventType::UFO_APPROACHING);
		}

		if (m_progress.ufoSpawnTimer < m_config.ufoSpawnCooldown) return;

		const float direction = (m_progress.projectileCount % 2) ? 1.0f : -1.0f;
		const Vector2 position = direction > 0
			? Constants::UFO_LEFT_SPAWN_POSITION
			: Constants::UFO_RIGHT_SPAWN_POSITION;
		m_entities.ufo.emplace(direction, position);
		m_progress.ufoSpawnTimer = 0.0f;
		m_progress.ufoApproaching = false;
		m_progress.ufoLeaving = false;

		NotifyObservers(EventType::UFO_SPAWNED);
	}

	void GameService::SpawnBoss() noexcept
	{
		m_entities.boss.emplace(Constants::BOSS_SPAWN_POSITION, m_config.bossEnemyHealth);
		m_entities.enemyProjectiles.clear();
		m_entities.playerProjectiles.clear();
	}

	void GameService::SpawnPowerUpPickup(Vector2 position) noexcept
	{
		std::uniform_real_distribution<float> chanceDistribution(0.0f, 1.0f);

		if (chanceDistribution(m_generator) >= m_config.powerUpChance) return;

		std::uniform_int_distribution<int> typeDistribution(0, Constants::POWER_UP_TYPES - 1);
		const PowerUpType type = static_cast<PowerUpType>(typeDistribution(m_generator));

		m_entities.powerUpPickups.emplace_back(position, type);
	}

	void GameService::SpawnEnemyProjectile() noexcept
	{
		if (!IsGameplayActive()
			|| m_progress.enemyShootCooldown < m_config.enemyShootCooldown
			|| m_entities.enemyProjectiles.size() >= m_config.maxEnemyProjectileCount
			|| m_entities.enemies.empty()) return;

		if (auto distribution = Utils::GetUniformEnemyDistribution(static_cast<int>(m_entities.enemies.size())))
		{
			const EnemyState& shooter = m_entities.enemies[(*distribution)(m_generator)];
			SpawnEnemyVolley(shooter.position, Constants::SHIP_WIDTH, shooter.type == EnemyType::SHOOTER);
		}

		m_progress.enemyShootCooldown = 0.0f;
	}

	void GameService::SpawnBossProjectile() noexcept
	{
		if (m_progress.enemyShootCooldown < m_config.enemyShootCooldown) return;

		const bool isBelowHalfHealth = m_entities.boss->health < static_cast<int16_t>(m_config.bossEnemyHealth * 0.5f);
		SpawnEnemyVolley(m_entities.boss->position, Constants::BOSS_WIDTH, isBelowHalfHealth);

		m_progress.enemyShootCooldown = 0.0f;
	}

	void GameService::SpawnEnemyVolley(Vector2 shooterPosition, float shooterWidth, bool isTripleShot)
	{
		const float y = shooterPosition.y + shooterWidth;
		const auto spawnAt = [&](float x)
			{
				m_entities.enemyProjectiles.emplace_back(Vector2(x, y), m_config.projectileSpeed, m_config.enemyProjectileDamage);
			};

		spawnAt(shooterPosition.x + shooterWidth * 0.5f);

		if (isTripleShot)
		{
			spawnAt(shooterPosition.x);
			spawnAt(shooterPosition.x + shooterWidth);
		}
	}

	// ---------------------------------------------------------------- walls

	void GameService::InitializeWalls()
	{
		Vector2 wallPosition = Constants::FIRST_WALL_POSITION;

		for (auto& wall : m_entities.wallsState)
		{
			wall.position = wallPosition;
			for (size_t row = 0; row < Constants::WALL_ROWS; ++row)
			{
				for (size_t col = 0; col < Constants::WALL_COLS; ++col)
				{
					wall.cells[Utils::GetWallCellIndex(row, col)] = Constants::WALL_TEMPLATE[row][col] == '#';
				}
			}
			wallPosition.x += (Constants::WALL_COLS * Constants::CELL_SIZE) + Constants::WALLS_GAP;
		}
	}

	void GameService::DestroyCells(WallState& wall, size_t row, size_t col)
	{
		wall.cells[Utils::GetWallCellIndex(row, col)] = false;

		const auto destroyIfValid = [&wall](size_t r, size_t c)
			{
				if (Utils::IsValidIndex(r, c, Constants::WALL_ROWS, Constants::WALL_COLS))
				{
					wall.cells[Utils::GetWallCellIndex(r, c)] = false;
				}
			};

		destroyIfValid(row + 1, col);
		destroyIfValid(row, col - 1);	
		destroyIfValid(row, col + 1);
	}

	// ---------------------------------------------------------------- updates

	void GameService::UpdateEnemies(float deltaTime)
	{
		if (!IsGameplayActive()) return;

		UpdateEnemiesHealth();
		UpdateEnemiesPosition(deltaTime);
		UpdateOffscreenEnemies();
	}

	void GameService::UpdateEnemiesHealth()
	{
		auto it = m_entities.enemies.begin();
		while (it != m_entities.enemies.end())
		{
			if (it->health == 0)
			{
				UpdateScore(it->type);
				SpawnPowerUpPickup(it->position);
				NotifyObservers(EventType::ENEMY_DESTROYED);
				it = m_entities.enemies.erase(it);
				continue;
			}
			++it;
		}
	}

	void GameService::UpdateEnemiesPosition(float deltaTime)
	{
		bool hitEdge = false;
		const size_t initialEnemyCount = m_config.levels[m_currentLevel].enemies.size();

		for (auto& enemy : m_entities.enemies)
		{
			Utils::UpdateEnemyHorizontalPosition(enemy, m_progress, m_entities.enemies.size(), initialEnemyCount, deltaTime);

			if (Utils::CheckEdge(enemy, m_progress.enemyDirection))
			{
				hitEdge = true;
			}
		}

		if (hitEdge)
		{
			m_progress.ChangeDirection();

			for (auto& enemy : m_entities.enemies)
			{
				Utils::UpdateEnemyVerticalPosition(enemy, m_progress, deltaTime);
			}
		}
	}

	void GameService::UpdateOffscreenEnemies()
	{
		std::erase_if(m_entities.enemies, [](const EnemyState& enemy) {
			return enemy.position.x > Constants::SCREEN_WIDTH
				|| enemy.position.y > Constants::SCREEN_HEIGHT;
			});
	}

	void GameService::UpdateProjectiles(float deltaTime)
	{
		if (!IsGameplayActive()) return;

		for (auto* projectiles : { &m_entities.playerProjectiles, &m_entities.enemyProjectiles })
		{
			for (auto& projectile : *projectiles)
			{
				Utils::UpdateProjectilePosition(projectile, deltaTime);
			}
			std::erase_if(*projectiles, IsOutsideScreenVertically);
		}
	}

	void GameService::UpdateActivePowerUpsDuration(float deltaTime)
	{
		m_progress.fireRateMultiplier = 1.0f;
		m_progress.multiShot = false;

		for (auto& powerUp : m_entities.activePowerUps)
		{
			powerUp.duration -= deltaTime;
			switch (powerUp.type)
			{
			case PowerUpType::RAPID_FIRE: m_progress.fireRateMultiplier = 2.0f; break;
			case PowerUpType::MULTI_SHOT: m_progress.multiShot = true; break;
			default: break;
			}
		}

		std::erase_if(m_entities.activePowerUps, [](const ActivePowerUp& powerUp)
			{
				return powerUp.duration <= 0.0f;
			});
	}

	void GameService::UpdateBoss(float deltaTime)
	{
		if (!m_entities.boss || !m_entities.boss->isVisible) return;

		UpdateBossPosition(deltaTime);
		SpawnBossProjectile();

		if (m_entities.boss->health == 0)
		{
			m_entities.boss = std::nullopt;
			m_progress.score += m_config.bossScore;
			m_progress.bossDefeated = true;
			NotifyObservers(EventType::ENEMY_DESTROYED);
		}
	}

	void GameService::UpdateBossPosition(float deltaTime)
	{
		if (m_entities.boss->position.x < 0
			|| m_entities.boss->position.x > Constants::SCREEN_WIDTH - Constants::BOSS_WIDTH)
		{
			m_entities.boss->ChangeDirection();
			m_entities.boss->position.y += m_config.bossDropDistance;
		}

		const float healthRatio = static_cast<float>(m_config.bossEnemyHealth) / static_cast<float>(m_entities.boss->health);
		const float speed = m_config.bossMovementSpeed * std::min(3.0f, healthRatio);
		m_entities.boss->position.x += (speed * m_entities.boss->direction * deltaTime);
	}

	void GameService::UpdateScore(EnemyType type)
	{
		switch (type)
		{
		case EnemyType::NORMAL:		m_progress.score += m_config.normalEnemyScore;		return;
		case EnemyType::ARMORED:	m_progress.score += m_config.armoredEnemyScore;		return;
		case EnemyType::SHOOTER:	m_progress.score += m_config.shooterEnemyScore;		return;
		}
	}

	void GameService::UpdateUFOPosition(float deltaTime)
	{
		if (!m_entities.ufo) return;

		m_entities.ufo->position.x += (m_config.ufoMovementSpeed * m_entities.ufo->direction * deltaTime);

		if (!m_progress.ufoLeaving && GetDistanceToExit(*m_entities.ufo) <= Constants::UFO_LEAVING_DISTANCE)
		{
			m_progress.ufoLeaving = true;
			NotifyObservers(EventType::UFO_LEAVING);
		}

		const float x = m_entities.ufo->position.x;
		if (x > Constants::SCREEN_WIDTH || x < 0)
		{
			m_entities.ufo = std::nullopt;
			m_progress.ufoLeaving = false;
			NotifyObservers(EventType::UFO_DESPAWNED);
		}
	}

	void GameService::UpdatePowerUpPosition(float deltaTime)
	{
		for (auto& powerUp : m_entities.powerUpPickups)
		{
			powerUp.position.y += (m_config.powerUpFallSpeed * deltaTime);
		}
	}

	void GameService::ActivatePowerUp(PowerUpType type)
	{
		switch (type)
		{
		case PowerUpType::BONUS_SCORE:
			m_progress.score += m_config.powerUpBonusScore;
			break;
		case PowerUpType::EXTRA_LIFE:
			m_entities.player.livesCount = static_cast<uint8_t>(
				std::min(static_cast<int>(m_config.playerLivesCount), m_entities.player.livesCount + 1));
			break;
		case PowerUpType::MULTI_SHOT:
		case PowerUpType::RAPID_FIRE:
			m_entities.activePowerUps.emplace_back(m_config.powerUpDuration, type);
			break;
		}
	}

	// ---------------------------------------------------------------- end of level

	void GameService::CheckLevelCompletion() noexcept
	{
		if (m_gameState != GameState::PLAYING) return;

		if (m_entities.enemies.empty() && m_config.levels[m_currentLevel].hasBoss
			&& !m_entities.boss && !m_progress.bossDefeated)
		{
			SpawnBoss();
			return;
		}

		if (m_entities.enemies.empty() && !m_entities.boss)
		{
			m_gameState = GameState::VICTORY;
			NotifyObservers(EventType::LEVEL_COMPLETED);
		}
	}

	void GameService::CheckPlayerDefeat() noexcept
	{
		if (m_gameState != GameState::PLAYING) return;

		if (m_entities.player.livesCount == 0u)
		{
			m_gameState = GameState::GAME_OVER;
			NotifyObservers(EventType::GAME_OVER);
		}
	}

	// ---------------------------------------------------------------- collisions

	void GameService::CheckCollisions()
	{
		if (!IsGameplayActive()) return;

		CheckPlayerProjectilesCollisions();
		CheckEnemyProjectilesCollisions();
		CheckWallEnemyCollisions();
		CheckPlayerEnemyCollisions();
		CheckPlayerPowerUpCollisions();
	}

	void GameService::CheckPlayerProjectilesCollisions()
	{
		std::erase_if(m_entities.playerProjectiles, [this](const ProjectileState& projectile)
			{
				for (auto& enemy : m_entities.enemies)
				{
					if (GetBounds(enemy.position, Constants::SHIP_WIDTH).Overlaps(projectile.position))
					{
						enemy.health = static_cast<int16_t>(std::max(0, enemy.health - m_config.playerProjectileDamage));
						if (enemy.health > 0)
						{
							NotifyObservers(EventType::ENEMY_HIT);
						}
						return true;
					}
				}

				if (m_entities.ufo
					&& GetBounds(m_entities.ufo->position, Constants::UFO_WIDTH).Overlaps(projectile.position))
				{
					m_progress.score += Constants::UFO_SCORES[(++m_ufoScoreIndex) % Constants::UFO_SCORES.size()];
					return true;
				}

				if (m_entities.boss
					&& GetBounds(m_entities.boss->position, Constants::BOSS_WIDTH).Overlaps(projectile.position))
				{
					m_entities.boss->health = static_cast<int16_t>(std::max(0, m_entities.boss->health - m_config.playerProjectileDamage));

					if (m_entities.boss->health > 0)
					{
						NotifyObservers(EventType::ENEMY_HIT);
					}
					return true;
				}

				return false;
			});
	}

	void GameService::CheckEnemyProjectilesCollisions()
	{
		const Bounds playerBounds = GetBounds(m_entities.player.position, Constants::SHIP_WIDTH);

		std::erase_if(m_entities.enemyProjectiles, [&](const ProjectileState& projectile)
			{
				if (playerBounds.Overlaps(projectile.position))
				{
					OnPlayerHit();
					return true;
				}

				for (auto& wall : m_entities.wallsState)
				{
					const bool hitWall = Utils::ForEachIntactWallCell(wall, [&](size_t row, size_t col, const Bounds& cellBounds)
						{
							if (!cellBounds.Overlaps(projectile.position)) return false;

							DestroyCells(wall, row, col);
							return true;
						});

					if (hitWall) return true;
				}
				return false;
			});
	}

	void GameService::CheckPlayerPowerUpCollisions()
	{
		const Bounds playerBounds = GetBounds(m_entities.player.position, Constants::SHIP_WIDTH);

		std::erase_if(m_entities.powerUpPickups, [&](const PowerUpPickup& powerUp)
			{
				if (!playerBounds.Overlaps(GetBounds(powerUp.position, Constants::POWER_UP_WIDTH))) return false;

				ActivatePowerUp(powerUp.type);
				return true;
			});
	}

	void GameService::CheckWallEnemyCollisions()
	{
		for (const auto& enemy : m_entities.enemies)
		{
			const Bounds enemyBounds = GetBounds(enemy.position, Constants::SHIP_WIDTH);
			for (auto& wall : m_entities.wallsState)
			{
				Utils::ForEachIntactWallCell(wall, [&](size_t row, size_t col, const Bounds& cellBounds)
					{
						if (enemyBounds.Overlaps(cellBounds))
						{
							wall.cells[Utils::GetWallCellIndex(row, col)] = false;
						}
						return false;	// keep checking the other cells
					});
			}
		}
	}

	void GameService::CheckPlayerEnemyCollisions()
	{
		const Bounds playerBounds = GetBounds(m_entities.player.position, Constants::SHIP_WIDTH);

		const bool touchesEnemy = std::any_of(m_entities.enemies.begin(), m_entities.enemies.end(),
			[&](const EnemyState& enemy) { return playerBounds.Overlaps(GetBounds(enemy.position, Constants::SHIP_WIDTH)); });

		if (touchesEnemy)
		{
			OnPlayerHit();
		}
	}
}
