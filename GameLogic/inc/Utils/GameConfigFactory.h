#pragma once

#include "Structs/GameConfig.h"

#include <filesystem>

using fs = std::filesystem::path;

namespace GameLogic
{
	// Builds the default game settings and loads level1.json .. levelN.json from levelsDirectory.
	// Throws std::runtime_error if a level file is missing or is not valid JSON.
	GameConfig CreateDefaultConfig(const fs& levelsDirectory);
}
