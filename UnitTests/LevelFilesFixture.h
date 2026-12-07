#pragma once

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

// Creates a temporary folder that plays the role of Assets/Levels and removes it after the test.
class LevelFilesFixture : public ::testing::Test
{
protected:
	static constexpr std::string_view kSimpleLevel = R"({
		"hasBoss": false,
		"enemies": [
			{ "position": { "x": 140, "y": 120 }, "type": "NORMAL" },
			{ "position": { "x": 210, "y": 130 }, "type": "SHOOTER" }
		]
	})";

	std::filesystem::path levelsDirectory;

	void SetUp() override
	{
		const auto* testInfo = ::testing::UnitTest::GetInstance()->current_test_info();
		levelsDirectory = std::filesystem::temp_directory_path()
			/ (std::string("SpaceInvadersLevels_") + testInfo->test_suite_name() + "_" + testInfo->name());

		std::filesystem::remove_all(levelsDirectory);
		std::filesystem::create_directories(levelsDirectory);
	}

	void TearDown() override
	{
		std::error_code ignored;
		std::filesystem::remove_all(levelsDirectory, ignored);
	}

	void WriteLevel(size_t levelNumber, std::string_view content) const
	{
		std::ofstream file(levelsDirectory / ("level" + std::to_string(levelNumber) + ".json"));
		file << content;
	}

	void WriteAllLevels(std::string_view content = kSimpleLevel) const
	{
		for (size_t level = 1; level <= 3; ++level)
		{
			WriteLevel(level, content);
		}
	}
};
