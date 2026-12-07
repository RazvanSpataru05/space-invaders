#include "pch.h"
#include "LevelFilesFixture.h"

#include "GameServiceFactory.h"

#include <stdexcept>

class GameServiceFactoryTests : public LevelFilesFixture
{};

TEST_F(GameServiceFactoryTests, CreatesAServiceThatPlaysTheLoadedLevels)
{
	WriteAllLevels();

	const auto service = GameLogic::GameServiceFactory::CreateGameService(levelsDirectory);
	ASSERT_NE(service, nullptr);

	service->StartLevel();

	EXPECT_EQ(service->GetLevel(), 0u);
	EXPECT_EQ(service->GetGameState(), GameLogic::GameState::PLAYING);
	EXPECT_EQ(service->GetEnemiesState().size(), 2u);
}

TEST_F(GameServiceFactoryTests, ThrowsWhenTheLevelsCannotBeLoaded)
{
	EXPECT_THROW(static_cast<void>(GameLogic::GameServiceFactory::CreateGameService(levelsDirectory / "missing")), std::runtime_error);
}
