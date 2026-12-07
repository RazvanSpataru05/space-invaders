#pragma once

#include "Structs/ActivePowerUp.h"
#include "API/Structs/EnemyState.h"
#include "API/Structs/PlayerState.h"
#include "API/Structs/ProjectileState.h"
#include "API/Structs/PowerUpPickup.h"
#include "API/Structs/UFOState.h"
#include "API/Structs/BossState.h"
#include "API/Structs/WallState.h"

#include "Utils/Constants.h"

#include <array>
#include <vector>
#include <optional>

namespace GameLogic
{
    struct GameEntities
    {
        PlayerState player;
        std::vector<EnemyState> enemies;
        std::vector<ProjectileState> playerProjectiles;
        std::vector<ProjectileState> enemyProjectiles;
        std::vector<PowerUpPickup> powerUpPickups;
        std::vector<ActivePowerUp> activePowerUps;
        std::array<WallState, Utils::Constants::WALL_COUNT> wallsState;
        std::optional<UFOState> ufo{ std::nullopt };
        std::optional<BossState> boss{ std::nullopt };

        void Reset(uint8_t lives)
        {
            player.Reset(Utils::Constants::PLAYER_SPAWN_POSITION, lives);
            enemies.clear();
            enemyProjectiles.clear();
            playerProjectiles.clear();
            activePowerUps.clear();
            powerUpPickups.clear();
            ufo = std::nullopt;
            boss = std::nullopt;
        }
    };
}
