#include "pch.h"
#include "LevelFilesFixture.h"

#include "Utils/GameConfigFactory.h"

#include <stdexcept>

using GameLogic::EnemyType;

class GameConfigFactoryTests : public LevelFilesFixture
{};

TEST_F(GameConfigFactoryTests, LoadsEnemiesWithPositionTypeAndHealthFromEveryLevel)
{
	WriteAllLevels();

	const GameLogic::GameConfig config = GameLogic::CreateDefaultConfig(levelsDirectory);

	for (const auto& level : config.levels)
	{
		ASSERT_EQ(level.enemies.size(), 2u);
		EXPECT_FALSE(level.hasBoss);

		EXPECT_FLOAT_EQ(level.enemies[0].position.x, 140.0f);
		EXPECT_FLOAT_EQ(level.enemies[0].position.y, 120.0f);
		EXPECT_EQ(level.enemies[0].type, EnemyType::NORMAL);
		EXPECT_EQ(level.enemies[0].health, config.normalEnemyHealth);

		EXPECT_FLOAT_EQ(level.enemies[1].position.x, 210.0f);
		EXPECT_FLOAT_EQ(level.enemies[1].position.y, 130.0f);
		EXPECT_EQ(level.enemies[1].type, EnemyType::SHOOTER);
		EXPECT_EQ(level.enemies[1].health, config.shooterEnemyHealth);
	}
}

TEST_F(GameConfigFactoryTests, ReadsTheBossFlagOfEachLevel)
{
	WriteLevel(1, R"({ "hasBoss": false, "enemies": [] })");
	WriteLevel(2, R"({ "hasBoss": false, "enemies": [] })");
	WriteLevel(3, R"({ "hasBoss": true,  "enemies": [] })");

	const GameLogic::GameConfig config = GameLogic::CreateDefaultConfig(levelsDirectory);

	EXPECT_FALSE(config.levels[0].hasBoss);
	EXPECT_FALSE(config.levels[1].hasBoss);
	EXPECT_TRUE(config.levels[2].hasBoss);
}

TEST_F(GameConfigFactoryTests, ArmoredEnemyGetsArmoredHealth)
{
	WriteAllLevels(R"({ "hasBoss": false, "enemies": [ { "position": { "x": 0, "y": 0 }, "type": "ARMORED" } ] })");

	const GameLogic::GameConfig config = GameLogic::CreateDefaultConfig(levelsDirectory);

	ASSERT_EQ(config.levels[0].enemies.size(), 1u);
	EXPECT_EQ(config.levels[0].enemies[0].type, EnemyType::ARMORED);
	EXPECT_EQ(config.levels[0].enemies[0].health, config.armoredEnemyHealth);
}

TEST_F(GameConfigFactoryTests, UnknownEnemyTypeBecomesNormal)
{
	WriteAllLevels(R"({ "hasBoss": false, "enemies": [ { "position": { "x": 0, "y": 0 }, "type": "DRAGON" } ] })");

	const GameLogic::GameConfig config = GameLogic::CreateDefaultConfig(levelsDirectory);

	ASSERT_EQ(config.levels[0].enemies.size(), 1u);
	EXPECT_EQ(config.levels[0].enemies[0].type, EnemyType::NORMAL);
}

TEST_F(GameConfigFactoryTests, MissingLevelFileThrows)
{
	WriteLevel(1, kSimpleLevel);
	WriteLevel(2, kSimpleLevel);

	EXPECT_THROW(GameLogic::CreateDefaultConfig(levelsDirectory), std::runtime_error);
}

TEST_F(GameConfigFactoryTests, InvalidJsonThrows)
{
	WriteAllLevels("{ this is not json");

	EXPECT_THROW(GameLogic::CreateDefaultConfig(levelsDirectory), std::runtime_error);
}

TEST_F(GameConfigFactoryTests, DefaultSettingsAreUsable)
{
	WriteAllLevels();

	const GameLogic::GameConfig config = GameLogic::CreateDefaultConfig(levelsDirectory);

	EXPECT_GT(config.playerLivesCount, 0u);
	EXPECT_GT(config.projectileSpeed, 0.0f);
	EXPECT_GT(config.playerProjectileDamage, 0u);
	EXPECT_GT(config.bossEnemyHealth, 0u);
	EXPECT_GT(config.bossEntrySpeed, 0.0f);
	EXPECT_GE(config.powerUpChance, 0.0f);
	EXPECT_LE(config.powerUpChance, 1.0f);
}
