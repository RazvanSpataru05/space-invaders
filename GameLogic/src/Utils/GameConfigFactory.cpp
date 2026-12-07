#include "pch.h"
#include "Utils/GameConfigFactory.h"

#include "Utils/EnemyUtils.h"

#include "nlohmann/json.hpp"

#include <format>
#include <fstream>
#include <stdexcept>
#include <string>

namespace GameLogic
{
	namespace
	{
		using json = nlohmann::json;

		EnemyType ParseEnemyType(const std::string& type)
		{
			if (type == "ARMORED")	return EnemyType::ARMORED;
			if (type == "SHOOTER")	return EnemyType::SHOOTER;
			return EnemyType::NORMAL;
		}

		LevelConfig LoadLevel(const std::filesystem::path& levelPath, const GameConfig& gameConfig)
		{
			std::ifstream levelFile(levelPath);

			if (!levelFile.is_open())
			{
				throw std::runtime_error(std::format("Could not open {} file", levelPath.filename().string()));
			}

			json data;
			try
			{
				data = json::parse(levelFile);
			}
			catch (const json::parse_error& e)
			{
				throw std::runtime_error(std::format("Parse error: {}", e.what()));
			}

			LevelConfig level{};
			level.hasBoss = data["hasBoss"];

			for (const auto& enemy : data["enemies"])
			{
				EnemyConfig enemyConfig;

				enemyConfig.position.x = enemy["position"]["x"];
				enemyConfig.position.y = enemy["position"]["y"];
				enemyConfig.type = ParseEnemyType(enemy["type"]);
				enemyConfig.health = Utils::GetEnemyHealth(enemyConfig.type, gameConfig);

				level.enemies.emplace_back(enemyConfig);
			}

			return level;
		}

		void LoadLevels(GameConfig& gameConfig, const std::filesystem::path& levelsDirectory)
		{
			for (size_t i = 0; i < gameConfig.levels.size(); ++i)
			{
				const std::filesystem::path levelPath = levelsDirectory / std::format("level{}.json", i + 1);
				gameConfig.levels[i] = LoadLevel(levelPath, gameConfig);
			}
		}
	}

	GameConfig CreateDefaultConfig(const std::filesystem::path& levelsDirectory)
	{
		GameConfig config;

		config.playerMovementSpeed = 4.0f;
		config.powerUpChance = 0.25f;
		config.playerShootCooldown = 0.20f;
		config.enemyShootCooldown = 0.50f;
		config.startCooldown = 2.0f;
		config.ufoSpawnCooldown = 25.0f;
		config.powerUpDuration = 10.0f;
		config.playerRespawnDelay = 2.0f;

		config.countUFOSpawn = 8;

		config.projectileSpeed = 400.0f;
		config.playerProjectileDamage = 50u;

		config.ufoMovementSpeed = 100.0f;
		config.enemyMovementSpeed = 60.0f;
		config.bossMovementSpeed = 80.0f;
		config.enemyDropSpeed = 150.0f;

		config.bossEntrySpeed = 50.0f;
		config.bossDropDistance = 50.0f;
		config.powerUpFallSpeed = 75.0f;

		config.normalEnemyHealth = 150u;
		config.armoredEnemyHealth = 300u;
		config.shooterEnemyHealth = 200u;
		config.bossEnemyHealth = 2500u;

		config.normalEnemyScore = 30u;
		config.armoredEnemyScore = 50u;
		config.shooterEnemyScore = 80u;
		config.bossScore = 3000u;
		config.powerUpBonusScore = 1000u;

		config.maxEnemyProjectileCount = 15u;
		config.playerLivesCount = 3u;
		config.enemyProjectileDamage = 1u;

		LoadLevels(config, levelsDirectory);

		return config;
	}
}

