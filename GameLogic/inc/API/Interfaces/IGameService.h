#pragma once

#include "API/Enums/Direction.h"
#include "API/Enums/GameState.h"

#include "API/Interfaces/IGameEventSource.h"

#include "API/Structs/PlayerState.h"
#include "API/Structs/EnemyState.h"
#include "API/Structs/ProjectileState.h"
#include "API/Structs/UFOState.h"
#include "API/Structs/BossState.h"
#include "API/Structs/PowerUpPickup.h"
#include "API/Structs/WallState.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace GameLogic
{
    class IGameService : public IGameEventSource
    {
    public:
        ~IGameService() override = default;

        virtual void StartLevel() noexcept = 0;
        virtual void Update(float deltaTime) noexcept = 0;
        virtual void MovePlayer(Direction direction) noexcept = 0;
        virtual void Shoot() noexcept = 0;
        virtual void Pause() noexcept = 0;
        virtual void Resume() noexcept = 0;
        virtual void Reset() noexcept = 0;

        // Chooses the level used by the next StartLevel(); returns false (and changes nothing) if it does not exist
        virtual bool SelectLevel(size_t level) noexcept = 0;

        [[nodiscard]] virtual bool HasNextLevel()                                             const noexcept = 0;
        [[nodiscard]] virtual size_t GetLevel()                                               const noexcept = 0;
        [[nodiscard]] virtual GameState GetGameState()                                        const noexcept = 0;
        [[nodiscard]] virtual uint32_t GetScore()                                             const noexcept = 0;

        [[nodiscard]] virtual PlayerState GetPlayerState()                                    const noexcept = 0;
        [[nodiscard]] virtual const std::optional<BossState>& GetBossState()                  const noexcept = 0;
        [[nodiscard]] virtual const std::optional<UFOState>& GetUFOState()                    const noexcept = 0;
        // Distance between the UFO and the screen edge it exits through; empty when there is no UFO
        [[nodiscard]] virtual std::optional<float> GetUFODistanceToExit()                     const noexcept = 0;
        [[nodiscard]] virtual std::span<const EnemyState> GetEnemiesState()                   const noexcept = 0;
        [[nodiscard]] virtual std::span<const ProjectileState> GetPlayerProjectilesState()    const noexcept = 0;
        [[nodiscard]] virtual std::span<const ProjectileState> GetEnemyProjectilesState()     const noexcept = 0;
        [[nodiscard]] virtual std::span<const PowerUpPickup> GetPowerUpPickups()              const noexcept = 0;
        [[nodiscard]] virtual std::span<const WallState> GetWallsState()                      const noexcept = 0;
    };
}
