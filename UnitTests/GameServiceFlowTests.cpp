#include "pch.h"
#include "GameServiceFixture.h"

using GameLogic::GameState;

class GameServiceFlowTests : public GameServiceFixture
{};

TEST_F(GameServiceFlowTests, SelectLevelAcceptsEveryExistingLevel)
{
	service = std::make_unique<GameService>(config, 1u);

	for (size_t level = 0; level < Constants::LEVEL_COUNT; ++level)
	{
		EXPECT_TRUE(service->SelectLevel(level));
		EXPECT_EQ(service->GetLevel(), level);
	}
}

TEST_F(GameServiceFlowTests, SelectLevelRejectsMissingLevelAndKeepsTheCurrentOne)
{
	service = std::make_unique<GameService>(config, 1u);
	ASSERT_TRUE(service->SelectLevel(1));

	EXPECT_FALSE(service->SelectLevel(Constants::LEVEL_COUNT));
	EXPECT_EQ(service->GetLevel(), 1u);
}

TEST_F(GameServiceFlowTests, HasNextLevelIsFalseOnlyOnTheLastLevel)
{
	service = std::make_unique<GameService>(config, 1u);

	for (size_t level = 0; level + 1 < Constants::LEVEL_COUNT; ++level)
	{
		ASSERT_TRUE(service->SelectLevel(level));
		EXPECT_TRUE(service->HasNextLevel());
	}

	ASSERT_TRUE(service->SelectLevel(Constants::LEVEL_COUNT - 1));
	EXPECT_FALSE(service->HasNextLevel());
}

TEST_F(GameServiceFlowTests, StartedLevelIsPlaying)
{
	AddTargetAndBystander();
	Start();

	EXPECT_EQ(service->GetGameState(), GameState::PLAYING);
}

TEST_F(GameServiceFlowTests, CompletedLevelReportsVictory)
{
	AddEnemy(kTargetX, kTargetY, 50);
	Start();

	ASSERT_TRUE(RunUntil([&] {
		service->Shoot();
		return service->GetGameState() == GameState::VICTORY;
		}));
}

TEST_F(GameServiceFlowTests, PauseStopsTheGame)
{
	AddTargetAndBystander();
	Start();
	ShootNow();
	const float projectileY = service->GetPlayerProjectilesState()[0].position.y;

	service->Pause();
	Run(5);

	EXPECT_EQ(service->GetGameState(), GameState::PAUSED);
	EXPECT_FLOAT_EQ(service->GetPlayerProjectilesState()[0].position.y, projectileY);
}

TEST_F(GameServiceFlowTests, PlayerCannotMoveOrShootWhilePaused)
{
	AddTargetAndBystander();
	Start();
	service->Update(config.playerShootCooldown);
	const float playerX = service->GetPlayerState().position.x;

	service->Pause();
	service->MovePlayer(GameLogic::Direction::LEFT);
	service->Shoot();

	EXPECT_FLOAT_EQ(service->GetPlayerState().position.x, playerX);
	EXPECT_TRUE(service->GetPlayerProjectilesState().empty());
}

TEST_F(GameServiceFlowTests, ResumeContinuesTheGame)
{
	AddTargetAndBystander();
	Start();
	ShootNow();
	const float projectileY = service->GetPlayerProjectilesState()[0].position.y;

	service->Pause();
	service->Resume();
	Run(1);

	EXPECT_EQ(service->GetGameState(), GameState::PLAYING);
	EXPECT_LT(service->GetPlayerProjectilesState()[0].position.y, projectileY);
}

TEST_F(GameServiceFlowTests, PauseDoesNothingAfterTheGameEnded)
{
	AddEnemy(kTargetX, kTargetY, 50);
	Start();
	ASSERT_TRUE(RunUntil([&] {
		service->Shoot();
		return service->GetGameState() == GameState::VICTORY;
		}));

	service->Pause();
	EXPECT_EQ(service->GetGameState(), GameState::VICTORY);

	service->Resume();
	EXPECT_EQ(service->GetGameState(), GameState::VICTORY);
}

TEST_F(GameServiceFlowTests, StartLevelAfterPauseIsPlayingAgain)
{
	AddTargetAndBystander();
	Start();
	service->Pause();

	service->StartLevel();

	EXPECT_EQ(service->GetGameState(), GameState::PLAYING);
}
