#pragma once

#include "API/Interfaces/IGameService.h"

#include <filesystem>
#include <memory>
#include <string_view>

using fs = std::filesystem::path;

namespace GameLogic
{
	class GameServiceFactory
	{
	public:
		static constexpr std::string_view DEFAULT_LEVELS_DIRECTORY{ "Assets/Levels" };

		[[nodiscard]] static std::unique_ptr<IGameService> CreateGameService(const fs& 
			levelsDirectory = DEFAULT_LEVELS_DIRECTORY);
	};
}
