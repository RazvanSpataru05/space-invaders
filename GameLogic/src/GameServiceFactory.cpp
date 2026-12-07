#include "pch.h"
#include "GameServiceFactory.h"

#include "GameService.h"

#include "Utils/GameConfigFactory.h"

#include <random>

namespace GameLogic
{
	std::unique_ptr<IGameService> GameServiceFactory::CreateGameService(const std::filesystem::path& levelsDirectory)
	{
		return std::make_unique<GameService>(CreateDefaultConfig(levelsDirectory), std::random_device{}());
	}
}
