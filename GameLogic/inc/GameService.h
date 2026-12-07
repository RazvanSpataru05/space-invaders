#pragma once

#include "API/Enums/EventType.h"
#include "API/Enums/EnemyType.h"
#include "API/Enums/PowerUpType.h"
#include "API/Interfaces/IGameEventObserver.h"
#include "API/Interfaces/IGameService.h"
#include "API/Structs/Vector2.h"

#include "Structs/GameConfig.h"
#include "Structs/GameEntities.h"
#include "Structs/GameProgress.h"

#include <cstdint>
#include <random>
#include <vector>

namespace GameLogic
{
	class GameService final : public IGameService
	{
	public:
		GameService(GameConfig config, uint32_t seed);

		void Subscribe(IGameEventObserver* observer)	override;
		void Unsubscribe(IGameEventObserver* observer)	override;

		void StartLevel() noexcept override;
		void Update(float deltaTime) noexcept override;
		void MovePlayer(Direction direction) noexcept override;
		void Shoot() noexcept override;
		void Pause() noexcept override;
		void Resume() noexcept override;
		void Reset() noexcept override;

		bool SelectLevel(size_t level) noexcept override;

		[[nodiscard]] bool								HasNextLevel()				const noexcept override;
		[[nodiscard]] size_t							GetLevel()					const noexcept override;
		[[nodiscard]] GameState							GetGameState()				const noexcept override;
		[[nodiscard]] uint32_t							GetScore()					const noexcept override;

		[[nodiscard]] PlayerState						GetPlayerState()			const noexcept override;
		[[nodiscard]] const std::optional<BossState>&	GetBossState()				const noexcept override;
		[[nodiscard]] const std::optional<UFOState>&	GetUFOState()				const noexcept override;
		[[nodiscard]] std::optional<float>				GetUFODistanceToExit()		const noexcept override;
		[[nodiscard]] std::span<const EnemyState>		GetEnemiesState()			const noexcept override;
		[[nodiscard]] std::span<const ProjectileState>	GetPlayerProjectilesState()	const noexcept override;
		[[nodiscard]] std::span<const ProjectileState>	GetEnemyProjectilesState()	const noexcept override;
		[[nodiscard]] std::span<const PowerUpPickup>	GetPowerUpPickups()			const noexcept override;
		[[nodiscard]] std::span<const WallState>		GetWallsState()				const noexcept override;

	private:
		// True once the start cooldown is over and the game is running
		[[nodiscard]] bool IsGameplayActive() const noexcept;
		// True when the player is allowed to move and shoot
		[[nodiscard]] bool CanPlayerAct() const noexcept;

		void InitializeWalls();
		void DestroyCells(WallState& wall, size_t row, size_t col);

		void UpdatePlayerRespawn(float deltaTime);
		void UpdateBossEntrance(float deltaTime);
		void UpdateEnemies(float deltaTime);
		void UpdateEnemiesHealth();
		void UpdateEnemiesPosition(float deltaTime);
		void UpdateOffscreenEnemies();
		void UpdateProjectiles(float deltaTime);
		void UpdateActivePowerUpsDuration(float deltaTime);
		void UpdateScore(EnemyType enemyType);
		void UpdateBoss(float deltaTime);
		void UpdateBossPosition(float deltaTime);
		void UpdateUFOPosition(float deltaTime);
		void UpdatePowerUpPosition(float deltaTime);

		void NotifyObservers(EventType event);

		void SpawnEnemies() noexcept;
		void SpawnUFO() noexcept;
		void SpawnBoss() noexcept;
		void SpawnPowerUpPickup(Vector2 position) noexcept;
		void SpawnEnemyProjectile() noexcept;
		void SpawnBossProjectile() noexcept;
		// Fires one projectile below the shooter's centre and, for a triple shot, one below each of its sides
		void SpawnEnemyVolley(Vector2 shooterPosition, float shooterWidth, bool isTripleShot);
		void SpawnPlayerProjectile(Vector2 position);

		void CheckCollisions();
		void CheckLevelCompletion() noexcept;
		void CheckPlayerDefeat() noexcept;
		void CheckPlayerProjectilesCollisions();
		void CheckEnemyProjectilesCollisions();
		void CheckPlayerPowerUpCollisions();
		void CheckWallEnemyCollisions();
		void CheckPlayerEnemyCollisions();

		void ActivatePowerUp(PowerUpType type);
		void OnPlayerHit();

	private:
		GameService(const GameService&) = delete;
		GameService& operator=(const GameService&) = delete;

		GameService(GameService&&) = delete;
		GameService& operator=(GameService&&) = delete;

	private:
		GameConfig m_config;
		GameEntities m_entities;
		GameProgress m_progress;
		GameState m_gameState{ GameState::PLAYING };

		std::vector<IGameEventObserver*> m_observers;

		size_t m_currentLevel{};
		size_t m_ufoScoreIndex{};
		std::mt19937 m_generator;
	};
}
