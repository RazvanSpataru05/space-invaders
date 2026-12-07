#include "GameUI.h"

namespace
{
	namespace Constants = GameLogic::Utils::Constants;

	constexpr uint8_t kTargetFps = 60;
	constexpr const char* kWindowTitle = "Space Invaders";
	constexpr uint8_t kStarCount = 140;

	// Theme: black background, terminal green
	constexpr Color kBackgroundColor{ 0, 0, 0, 255 };
	constexpr Color kPrimaryGreen{ 34, 197, 34, 255 };
	constexpr Color kDimGreen{ 20, 110, 20, 255 };

	constexpr uint8_t kTitleFontSize = 60;
	constexpr uint8_t kScreenTitleFontSize = 40;
	constexpr uint8_t kMenuFontSize = 30;
	constexpr uint8_t kHintFontSize = 20;

	// Main menu
	constexpr std::array<MainMenuItem, 2> kMainMenuItems{
		MainMenuItem::PLAY,
		MainMenuItem::EXIT };

	constexpr std::array<const char*, 2> kMainMenuLabels{ "PLAY", "EXIT" };

	// Level selection
	const char* GetLevelLabel(size_t level)
	{
		return TextFormat("%d", static_cast<int>(level) + 1);
	}

	constexpr uint8_t kLevelLabelFontSize = 60;

	const char* VerdictLabel(VerdictMenuItem item)
	{
		switch (item)
		{
		case VerdictMenuItem::NEXT_LEVEL:	return "NEXT LEVEL";
		case VerdictMenuItem::RETRY:		return "RETRY";
		case VerdictMenuItem::MAIN_MENU:	return "MAIN MENU";
		}
		return "?";
	}

	// Pause menu
	constexpr std::array<PauseMenuItem, 3> kPauseMenuItems{
		PauseMenuItem::RESUME,
		PauseMenuItem::RETRY,
		PauseMenuItem::MAIN_MENU };

	constexpr std::array<const char*, 3> kPauseMenuLabels{ "RESUME", "RETRY", "MAIN MENU" };

	std::vector<VerdictMenuItem> GetVerdictItems(bool isVictory, bool hasNextLevel)
	{
		std::vector<VerdictMenuItem> items;

		if (isVictory && hasNextLevel)
		{
			items.emplace_back(VerdictMenuItem::NEXT_LEVEL);
		}

		items.emplace_back(VerdictMenuItem::RETRY);
		items.emplace_back(VerdictMenuItem::MAIN_MENU);
		return items;
	}

	std::vector<const char*> GetVerdictLabels(const std::vector<VerdictMenuItem>& items)
	{
		std::vector<const char*> labels;
		labels.reserve(items.size());

		for (VerdictMenuItem item : items)
		{
			labels.emplace_back(VerdictLabel(item));
		}
		
		return labels;
	}

	bool IsUpPressed()
	{
		return IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W);
	}

	bool IsDownPressed()
	{
		return IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S);
	}

	bool IsLeftPressed()
	{
		return IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A);
	}

	bool IsSpacePressed()
	{
		return IsKeyPressed(KEY_SPACE);
	}

	bool IsLeftHold()
	{
		return IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A);
	}

	bool IsRightHold()
	{
		return IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D);
	}

	bool IsRightPressed()
	{
		return IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D);
	}

	bool IsConfirmPressed()
	{
		return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER);
	}

	bool IsBackPressed()
	{
		return IsKeyPressed(KEY_ESCAPE);
	}

	// Drawing helpers
	void DrawTextCentered(const char* text, int y, int fontSize, Color color, int xOffset = 0)
	{
		const int textWidth = MeasureText(text, fontSize);
		DrawText(text, (GetScreenWidth() - textWidth) / 2 + xOffset, y, fontSize, color);
	}

	// Screen heading: text with a dim "drop shadow" and an underline.
	void DrawScreenTitle(const char* title, int y, int fontSize)
	{
		constexpr int shadowOffset = 4;
		DrawTextCentered(title, y + shadowOffset, fontSize, kDimGreen, shadowOffset);
		DrawTextCentered(title, y, fontSize, kPrimaryGreen);

		const int titleWidth = MeasureText(title, fontSize);
		DrawRectangle((GetScreenWidth() - titleWidth) / 2, y + fontSize + 20, titleWidth, 4, kDimGreen);
	}

	// Vertical list of labels; the selected one sits on a solid green bar with black text.
	// The bar is sized to the widest label so it never changes size while navigating.
	void DrawMenuList(std::span<const char* const> labels, size_t selectedIndex, int firstItemY)
	{
		constexpr int itemSpacing = 64;
		constexpr int barPaddingX = 48;
		constexpr int barPaddingY = 10;

		int widestLabel = 0;
		for (const char* label : labels)
		{
			const int width = MeasureText(label, kMenuFontSize);
			widestLabel = width > widestLabel ? width : widestLabel;
		}

		const int barWidth = widestLabel + 2 * barPaddingX;
		const int barHeight = kMenuFontSize + 2 * barPaddingY;

		for (size_t i = 0; i < labels.size(); ++i)
		{
			const int y = firstItemY + static_cast<int>(i) * itemSpacing;

			if (static_cast<int>(i) == selectedIndex)
			{
				DrawRectangle((GetScreenWidth() - barWidth) / 2, y - barPaddingY, barWidth, barHeight, kPrimaryGreen);
				DrawTextCentered(labels[i], y, kMenuFontSize, kBackgroundColor);
			}
			else
			{
				DrawTextCentered(labels[i], y, kMenuFontSize, kPrimaryGreen);
			}
		}
	}

	// Moves a list cursor with wrap-around.
	size_t StepSelection(size_t current, int step, size_t count)
	{
		return (current + step + count) % count;
	}

	// Shared layout of the Game Over and Victory screens.
	void DrawVerdictScreen(const char* title, const char* subtitle, const char* details, uint32_t score,
		std::span<const char* const> options, size_t selectedOption)
	{
		DrawScreenTitle(title, 120, kTitleFontSize);
		DrawTextCentered(subtitle, 230, kHintFontSize, kPrimaryGreen);
		DrawTextCentered(details, 260, kHintFontSize, kDimGreen);

		DrawTextCentered("FINAL SCORE", 320, kHintFontSize, kDimGreen);
		DrawTextCentered(TextFormat("%06u", score), 350, kTitleFontSize, kPrimaryGreen);

		DrawMenuList(options, selectedOption, 470);

		DrawTextCentered("UP/DOWN  SELECT     ENTER  CONFIRM     ESC  MENU",
			GetScreenHeight() - 60, kHintFontSize, kDimGreen);
	}

	// Gameplay HUD
	constexpr int kMaxLives = 3;
	constexpr int kHudTextY = 20;
	constexpr int kHudMarginX = 30;
	constexpr int kHudDividerY = 60;

	// Pixel heart used for the lives counter ('#' = pixel).
	constexpr std::array<const char*, 7> kHeartSprite{
		".##.##.",
		"#######",
		"#######",
		"#######",
		".#####.",
		"..###..",
		"...#...",
	};
	constexpr int kHeartSpriteWidth = 7;
	constexpr int kHeartPixelSize = 4;
	constexpr int kHeartWidth = kHeartSpriteWidth * kHeartPixelSize;
	constexpr int kHeartHeight = static_cast<int>(kHeartSprite.size()) * kHeartPixelSize;
	constexpr int kHeartGap = 10;

	// Draws a sprite given as rows of text ('#' = pixel), each pixel as a pixelSize square.
	void DrawPixelSprite(std::span<const char* const> rows, int x, int y, int pixelSize, Color color)
	{
		for (size_t row = 0; row < rows.size(); ++row)
		{
			for (int column = 0; rows[row][column] != '\0'; ++column)
			{
				if (rows[row][column] == '#')
				{
					DrawRectangle(x + column * pixelSize, y + static_cast<int>(row) * pixelSize,
						pixelSize, pixelSize, color);
				}
			}
		}
	}

	void DrawHeartIcon(int x, int y, Color color)
	{
		DrawPixelSprite(kHeartSprite, x, y, kHeartPixelSize, color);
	}

	struct Sprite
	{
		const char* path{ nullptr };   
		float boxSize{};     
		Color fallbackColor{};
		Texture2D texture{};
		bool sitOnBottom{ false };
	};

	Sprite g_playerSprite{ "Assets/Sprites/player_ship.png", Constants::SHIP_WIDTH, kPrimaryGreen, {}, true };
	Sprite g_ufoSprite{ "Assets/Sprites/ufo.png", Constants::UFO_WIDTH, MAGENTA };
	Sprite g_bossSprite{ "Assets/Sprites/boss.png", Constants::BOSS_WIDTH, RED };

	std::array<Sprite, 3> g_enemySprites{ {

	{ "Assets/Sprites/enemy_normal.png",  Constants::SHIP_WIDTH,  GREEN,  {} },
	{ "Assets/Sprites/enemy_armored.png", Constants::SHIP_WIDTH,  BLUE,   {} },
	{ "Assets/Sprites/enemy_shooter.png", Constants::SHIP_WIDTH,  ORANGE, {} },
	} };

	std::array<Sprite, 4> g_powerUpsSprites{ {

	{ "Assets/PowerUps/extra_life.png",		Constants::POWER_UP_WIDTH,  WHITE, {} },
	{ "Assets/PowerUps/bonus_score.png",	Constants::POWER_UP_WIDTH,  WHITE, {} },
	{ "Assets/PowerUps/rapid_fire.png",		Constants::POWER_UP_WIDTH,  WHITE, {} },
	{ "Assets/PowerUps/multi_shot.png",		Constants::POWER_UP_WIDTH,  WHITE, {} },
	} };


	void ForEachSprite(auto&& fn)
	{
		fn(g_playerSprite);
		fn(g_ufoSprite);
		fn(g_bossSprite);

		for (Sprite& sprite : g_enemySprites)
		{
			fn(sprite);
		}

		for (Sprite& sprite : g_powerUpsSprites)
		{
			fn(sprite);
		}
	}

	Texture2D LoadPixelTexture(const char* path)
	{
		const Texture2D texture = LoadTexture(path);
		if (texture.id != 0)
		{
			SetTextureFilter(texture, TEXTURE_FILTER_POINT);
		}
		return texture;
	}

	void LoadSprite(Sprite& sprite)
	{
		if (sprite.path)
		{
			sprite.texture = LoadPixelTexture(sprite.path);
		}
	}

	void UnloadSprite(Sprite& sprite)
	{
		if (sprite.texture.id != 0)
		{
			UnloadTexture(sprite.texture);
		}
		sprite.texture = Texture2D{};
	}

	void DrawTextureInBox(const Texture2D& texture, float x, float y, float boxSize, bool sitOnBottom)
	{
		const float width = static_cast<float>(texture.width);
		const float height = static_cast<float>(texture.height);
		const float drawHeight = boxSize * height / width;
		const float offsetY = sitOnBottom ? boxSize - drawHeight : (boxSize - drawHeight) / 2.0f;

		DrawTexturePro(texture,
			Rectangle{ 0.0f, 0.0f, width, height },
			Rectangle{ x, y + offsetY, boxSize, drawHeight },
			Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
	}

	void DrawFallbackSquare(float x, float y, float boxSize, Color color)
	{
		DrawRectangle(static_cast<int>(x), static_cast<int>(y),
			static_cast<int>(boxSize), static_cast<int>(boxSize), color);
	}

	void DrawSprite(const Sprite& sprite, GameLogic::Vector2 position)
	{
		if (sprite.texture.id == 0)
		{
			DrawFallbackSquare(position.x, position.y, sprite.boxSize, sprite.fallbackColor);
			return;
		}
		DrawTextureInBox(sprite.texture, position.x, position.y, sprite.boxSize, sprite.sitOnBottom);
	}

	void DrawEnemies(std::span<const GameLogic::EnemyState> enemies)
	{
		for (const auto& enemy : enemies)
		{
			DrawSprite(g_enemySprites[static_cast<size_t>(enemy.type)], enemy.position);
		}
	}

	void DrawProjectiles(std::span<const GameLogic::ProjectileState> projectiles, Color color)
	{
		for (const auto& projectile : projectiles)
		{
			DrawRectangle(static_cast<int>(projectile.position.x), static_cast<int>(projectile.position.y),
				static_cast<int>(Constants::PROJECTILE_WIDTH), static_cast<int>(Constants::PROJECTILE_HEIGHT), color);
		}
	}

	void DrawPowerUps(std::span<const GameLogic::PowerUpPickup> powerUps)
	{
		for (const auto& powerUp : powerUps)
		{
			DrawSprite(g_powerUpsSprites[static_cast<size_t>(powerUp.type)], powerUp.position);
		}
	}

	void DrawWalls(std::span<const GameLogic::WallState> wallsState)
	{
		for (const auto& wall : wallsState)
		{
			for (size_t row = 0; row < Constants::WALL_ROWS; ++row)
			{
				for (size_t col = 0; col < Constants::WALL_COLS; ++col)
				{
					if (wall.cells[row * Constants::WALL_COLS + col])
					{
						const float x = wall.position.x + col * Constants::CELL_SIZE;
						const float y = wall.position.y + row * Constants::CELL_SIZE;
						DrawRectangle(static_cast<int>(x), static_cast<int>(y), static_cast<int>(Constants::CELL_SIZE), static_cast<int>(Constants::CELL_SIZE), GREEN);
					}
				}
			}
		}
	}

	void DrawBoss(GameLogic::Vector2 position)
	{
		const Sprite& sprite = g_enemySprites[g_enemySprites.size() - 1];
		if (sprite.texture.id == 0)
		{
			DrawFallbackSquare(position.x, position.y, Constants::BOSS_WIDTH, RED);
			return;
		}
		DrawTextureInBox(sprite.texture, position.x, position.y, sprite.boxSize, false);
	}

	void DrawEnemyShip(const GameLogic::EnemyState& enemy)
	{
		const size_t index = static_cast<size_t>(enemy.type);

		const Sprite& sprite = g_enemySprites[index];
		if (sprite.texture.id == 0)
		{
			DrawFallbackSquare(enemy.position.x, enemy.position.y, sprite.boxSize, sprite.fallbackColor);
			return;
		}
		DrawTextureInBox(sprite.texture, enemy.position.x, enemy.position.y, sprite.boxSize, false);
	}

	void DrawHUD(uint32_t score, const char* levelLabel, int livesLeft)
	{
		const int screenWidth = GetScreenWidth();

		DrawText("SCORE", kHudMarginX, kHudTextY, kHintFontSize, kDimGreen);
		DrawText(TextFormat("%06u", static_cast<unsigned>(score)),
			kHudMarginX + MeasureText("SCORE", kHintFontSize) + 14, kHudTextY, kHintFontSize, kPrimaryGreen);

		DrawTextCentered(TextFormat("LEVEL %s", levelLabel), kHudTextY, kHintFontSize, kPrimaryGreen);

		constexpr int livesWidth = kMaxLives * kHeartWidth + (kMaxLives - 1) * kHeartGap;
		const int firstHeartX = screenWidth - kHudMarginX - livesWidth;
		const int heartY = kHudTextY + (kHintFontSize - kHeartHeight) / 2;

		const int labelWidth = MeasureText("LIVES", kHintFontSize);
		DrawText("LIVES", firstHeartX - labelWidth - 16, kHudTextY, kHintFontSize, kDimGreen);

		for (int i = 0; i < kMaxLives; ++i)
		{
			DrawHeartIcon(firstHeartX + i * (kHeartWidth + kHeartGap), heartY, i < livesLeft ? kPrimaryGreen : kDimGreen);
		}

		DrawRectangle(0, kHudDividerY, screenWidth, 2, kDimGreen);
	}

	// Boss health bar: floats above the boss sprite and follows it.
	constexpr int kBossBarHeight = 8;
	constexpr int kBossBarGap = 6;
	constexpr int kBossBarBorder = 1;
	constexpr Color kBossBarGreen{ 34, 197, 34, 255 };
	constexpr Color kBossBarYellow{ 250, 204, 21, 255 };
	constexpr Color kBossBarRed{ 239, 68, 68, 255 };

	uint8_t LerpChannel(uint8_t from, uint8_t to, float t)
	{
		return static_cast<uint8_t>(static_cast<float>(from) + (static_cast<float>(to) - static_cast<float>(from)) * t);
	}

	Color LerpColor(Color from, Color to, float t)
	{
		return Color{ LerpChannel(from.r, to.r, t), LerpChannel(from.g, to.g, t), LerpChannel(from.b, to.b, t), 255 };
	}

	// Full health is green, half is yellow, empty is red, blending smoothly in between.
	Color BossBarColor(float fraction)
	{
		return fraction > 0.5f
			? LerpColor(kBossBarYellow, kBossBarGreen, (fraction - 0.5f) * 2.0f)
			: LerpColor(kBossBarRed, kBossBarYellow, fraction * 2.0f);
	}

	void DrawBossHealthBar(GameLogic::Vector2 bossPosition, int health, int maxHealth)
	{
		if (maxHealth <= 0) return;

		const float fraction = std::clamp(static_cast<float>(health) / static_cast<float>(maxHealth), 0.0f, 1.0f);

		const int barX = static_cast<int>(bossPosition.x);
		const int barY = static_cast<int>(bossPosition.y) - kBossBarHeight - kBossBarGap;
		const int barWidth = static_cast<int>(Constants::BOSS_WIDTH);

		DrawRectangle(barX, barY, barWidth, kBossBarHeight, kBackgroundColor);
		DrawRectangleLines(barX, barY, barWidth, kBossBarHeight, kDimGreen);

		const int innerWidth = barWidth - 2 * kBossBarBorder - 2;
		const int fillWidth = static_cast<int>(static_cast<float>(innerWidth) * fraction);
		DrawRectangle(barX + kBossBarBorder + 1, barY + kBossBarBorder + 1, fillWidth,
			kBossBarHeight - 2 * kBossBarBorder - 2, BossBarColor(fraction));
	}
}

GameUI::GameUI(std::unique_ptr<GameLogic::IGameService> gameService)
	: m_gameService{ std::move(gameService)}
{
	m_gameService->Subscribe(this);
}

GameUI::~GameUI()
{
	m_gameService->Unsubscribe(this);

	if (m_isInitialized && IsWindowReady())
	{
		ForEachSprite(UnloadSprite);
		CloseWindow();
	}
}

void GameUI::Initialize()
{
	if (m_isInitialized) return;

	InitWindow(static_cast<int>(Constants::SCREEN_WIDTH), static_cast<int>(Constants::SCREEN_HEIGHT), kWindowTitle);
	SetExitKey(KEY_NULL);
	SetTargetFPS(kTargetFps);

	m_audio.Initialize();

	ForEachSprite(LoadSprite);

	m_starField.Initialize(static_cast<int>(Constants::SCREEN_WIDTH), static_cast<int>(Constants::SCREEN_HEIGHT), kStarCount);
	m_currentScreen = ScreenType::MAIN_MENU;
	m_selectedMenuItem = 0;
	m_shouldExit = false;
	m_isInitialized = true;
}

void GameUI::Run()
{
	while (!m_shouldExit && !WindowShouldClose())
	{
		const float deltaTime = GetFrameTime();

		HandleInput();
		m_starField.Update(deltaTime);

		if (m_currentScreen == ScreenType::GAMEPLAY)
		{
			m_gameService->Update(deltaTime);
		}

		UpdateAudio(deltaTime);
		Render();
	}
}

void GameUI::OnGameEvent(GameLogic::EventType event)
{
	switch (event)
	{
	case GameLogic::EventType::LEVEL_COMPLETED:
		m_audio.StopUfoSiren();
		m_currentScreen = ScreenType::VICTORY;
		break;
	case GameLogic::EventType::GAME_OVER:
		m_audio.StopUfoSiren();
		m_currentScreen = ScreenType::GAME_OVER;
		break;

	case GameLogic::EventType::PLAYER_SHOT:				m_audio.Play(SoundCue::PLAYER_SHOT);			break;
	case GameLogic::EventType::PLAYER_HIT:				m_audio.Play(SoundCue::PLAYER_HIT);				break;
	case GameLogic::EventType::ENEMY_HIT:				m_audio.Play(SoundCue::ENEMY_HIT);				break;
	case GameLogic::EventType::ENEMY_DESTROYED:			m_audio.Play(SoundCue::ENEMY_DESTROYED);		break;

	case GameLogic::EventType::UFO_APPROACHING:			m_audio.StartUfoApproach();						break;
	case GameLogic::EventType::UFO_APPROACH_CANCELLED:	m_audio.FadeOutUfoSiren();						break;
	case GameLogic::EventType::UFO_SPAWNED:				m_audio.OnUfoSpawned();							break;
	case GameLogic::EventType::UFO_LEAVING:				m_audio.StartUfoLeaving();						break;
	case GameLogic::EventType::UFO_DESPAWNED:			m_audio.StopUfoSiren();							break;
	}
}

void GameUI::UpdateAudio(float deltaTime)
{
	m_audio.SetUfoSirenPaused(m_currentScreen != ScreenType::GAMEPLAY);

	if (const auto distanceToExit = m_gameService->GetUFODistanceToExit())
	{
		m_audio.SetUfoDistanceToExit(*distanceToExit);
	}

	m_audio.Update(deltaTime);
}

void GameUI::ShowVerdict(ScreenType verdictScreen)
{
	m_selectedVerdictOption = 0;
	m_currentScreen = verdictScreen;
}

void GameUI::ResumeGame()
{
	m_gameService->Resume();
	m_currentScreen = ScreenType::GAMEPLAY;
}

void GameUI::StartSelectedGame()
{
	m_audio.StopUfoSiren();
	m_gameService->StartLevel();
	m_currentScreen = ScreenType::GAMEPLAY;
}

// ---------------------------------------------------------------- Input

void GameUI::HandleInput()
{
	switch (m_currentScreen)
	{
	case ScreenType::MAIN_MENU:             HandleMainMenuInput(); break;
	case ScreenType::LEVEL_SELECTION:       HandleLevelSelectionInput(); break;
	case ScreenType::GAMEPLAY:              HandleGameplayInput(); break;
	case ScreenType::PAUSED:                HandlePauseInput(); break;
	case ScreenType::GAME_OVER:
	case ScreenType::VICTORY:               HandleVerdictInput(); break;
	}
}

void GameUI::HandleMainMenuInput()
{
	if (IsUpPressed())
	{
		m_selectedMenuItem = StepSelection(m_selectedMenuItem, -1, kMainMenuItems.size());
		m_audio.Play(SoundCue::MENU_MOVE);
	}
	if (IsDownPressed())
	{
		m_selectedMenuItem = StepSelection(m_selectedMenuItem, +1, kMainMenuItems.size());
		m_audio.Play(SoundCue::MENU_MOVE);
	}

	if (IsBackPressed())
	{
		m_shouldExit = true;
		return;
	}

	if (IsConfirmPressed())
	{
		m_audio.Play(SoundCue::MENU_CONFIRM);

		switch (kMainMenuItems[static_cast<size_t>(m_selectedMenuItem)])
		{
		case MainMenuItem::PLAY:
		{
			m_currentScreen = ScreenType::LEVEL_SELECTION;
			m_gameService->SelectLevel(0);
			break;
		}
		case MainMenuItem::EXIT: m_shouldExit = true; break;
		}
	}
}

void GameUI::HandleLevelSelectionInput()
{
	if (IsLeftPressed())
	{
		m_gameService->SelectLevel(StepSelection(m_gameService->GetLevel(), -1, Constants::LEVEL_COUNT));
		m_audio.Play(SoundCue::MENU_MOVE);
	}
	if (IsRightPressed())
	{
		m_gameService->SelectLevel(StepSelection(m_gameService->GetLevel(), 1, Constants::LEVEL_COUNT));
		m_audio.Play(SoundCue::MENU_MOVE);
	}

	if (IsBackPressed())
	{
		m_currentScreen = ScreenType::MAIN_MENU;
		return;
	}

	if (IsConfirmPressed())
	{
		m_audio.Play(SoundCue::MENU_CONFIRM);
		StartSelectedGame();
	}
}

void GameUI::HandleVerdictInput()
{
	const auto items = GetVerdictItems(m_currentScreen == ScreenType::VICTORY, m_gameService->HasNextLevel());

	if (IsUpPressed())
	{
		m_selectedVerdictOption = StepSelection(m_selectedVerdictOption, -1, items.size());
		m_audio.Play(SoundCue::MENU_MOVE);
	}
	if (IsDownPressed())
	{
		m_selectedVerdictOption = StepSelection(m_selectedVerdictOption, 1, items.size());
		m_audio.Play(SoundCue::MENU_MOVE);
	}

	if (IsConfirmPressed())
	{
		m_audio.Play(SoundCue::MENU_CONFIRM);

		switch (items[static_cast<size_t>(m_selectedVerdictOption)])
		{
		case VerdictMenuItem::NEXT_LEVEL:
			m_gameService->SelectLevel(m_gameService->GetLevel() + 1);
			StartSelectedGame();
			break;
		case VerdictMenuItem::RETRY:        StartSelectedGame();								 break;
		case VerdictMenuItem::MAIN_MENU:    m_currentScreen = ScreenType::MAIN_MENU;			 break;
		}
	}
}

void GameUI::HandleGameplayInput()
{
	// Update() only runs on the GAMEPLAY screen, so switching screens freezes the game.
	if (IsBackPressed())
	{
		m_selectedPauseOption = 0;
		m_gameService->Pause();
		m_currentScreen = ScreenType::PAUSED;
		return;
	}

	if (IsLeftHold())
	{
		m_gameService->MovePlayer(GameLogic::Direction::LEFT);
	}
	if (IsRightHold())
	{
		m_gameService->MovePlayer(GameLogic::Direction::RIGHT);
	}

	if (IsSpacePressed())
	{
		m_gameService->Shoot();
	}
}

void GameUI::HandlePauseInput()
{
	if (IsUpPressed())
	{
		m_selectedPauseOption = StepSelection(m_selectedPauseOption, -1, kPauseMenuItems.size());
		m_audio.Play(SoundCue::MENU_MOVE);
	}
	if (IsDownPressed())
	{
		m_selectedPauseOption = StepSelection(m_selectedPauseOption, 1, kPauseMenuItems.size());
		m_audio.Play(SoundCue::MENU_MOVE);
	}

	// Esc toggles back into the game
	if (IsBackPressed())
	{
		ResumeGame();
		return;
	}

	if (IsConfirmPressed())
	{
		m_audio.Play(SoundCue::MENU_CONFIRM);

		switch (kPauseMenuItems[m_selectedPauseOption])
		{
		case PauseMenuItem::RESUME:     ResumeGame();                            break;
		case PauseMenuItem::RETRY:      StartSelectedGame();                     break;
		case PauseMenuItem::MAIN_MENU:
			m_audio.StopUfoSiren();
			m_gameService->Reset();
			m_currentScreen = ScreenType::MAIN_MENU;
			break;
		}
	}
}

// ---------------------------------------------------------------- rendering

void GameUI::Render()
{
	BeginDrawing();
	ClearBackground(kBackgroundColor);
	m_starField.Draw();

	switch (m_currentScreen)
	{
	case ScreenType::MAIN_MENU:         RenderMainMenu();         break;
	case ScreenType::LEVEL_SELECTION:   RenderLevelSelection();   break;
	case ScreenType::GAMEPLAY:          RenderGameplay();         break;
	case ScreenType::PAUSED:            RenderPause();            break;
	case ScreenType::GAME_OVER:         RenderGameOver();         break;
	case ScreenType::VICTORY:           RenderVictory();          break;
	}

	EndDrawing();
}

void GameUI::RenderMainMenu() const
{
	DrawScreenTitle("SPACE INVADERS", 150, kTitleFontSize);

	DrawMenuList(kMainMenuLabels, m_selectedMenuItem, 380);

	DrawTextCentered("UP/DOWN  SELECT     ENTER  CONFIRM     ESC  QUIT",
		GetScreenHeight() - 60, kHintFontSize, kDimGreen);
}

void GameUI::RenderLevelSelection() const
{
	const int screenWidth = GetScreenWidth();
	const int screenHeight = GetScreenHeight();

	DrawScreenTitle("SELECT LEVEL", 150, kScreenTitleFontSize);

	// Three square boxes in a row; the selected one is filled green with a black label
	constexpr int boxSize = 160;
	constexpr int boxGap = 60;
	constexpr int boxY = 300;
	constexpr float borderThickness = 4.0f;
	constexpr int rowWidth = static_cast<int>(Constants::LEVEL_COUNT) * boxSize
		+ static_cast<int>(Constants::LEVEL_COUNT - 1) * boxGap;
	const int firstBoxX = (screenWidth - rowWidth) / 2;

	for (size_t i = 0; i < Constants::LEVEL_COUNT; ++i)
	{
		const char* label = GetLevelLabel(i);
		const int boxX = firstBoxX + static_cast<int>(i) * (boxSize + boxGap);
		const bool isSelected = (i == m_gameService->GetLevel());

		if (isSelected)
		{
			DrawRectangle(boxX, boxY, boxSize, boxSize, kPrimaryGreen);
		}
		else
		{
			const Rectangle box{ static_cast<float>(boxX), static_cast<float>(boxY),
								 static_cast<float>(boxSize), static_cast<float>(boxSize) };
			DrawRectangleLinesEx(box, borderThickness, kPrimaryGreen);
		}

		const int labelWidth = MeasureText(label, kLevelLabelFontSize);
		DrawText(label,
			boxX + (boxSize - labelWidth) / 2,
			boxY + (boxSize - kLevelLabelFontSize) / 2,
			kLevelLabelFontSize,
			isSelected ? kBackgroundColor : kPrimaryGreen);
	}

	DrawTextCentered("LEFT/RIGHT  SELECT     ENTER  START     ESC  BACK",
		screenHeight - 60, kHintFontSize, kDimGreen);
}

void GameUI::RenderGameplay()
{
	const auto player = m_gameService->GetPlayerState();

	DrawHUD(m_gameService->GetScore(), GetLevelLabel(m_gameService->GetLevel()), player.livesCount);

	if (m_gameService->GetPlayerState().isVisible) DrawSprite(g_playerSprite, player.position);

	if (const auto& ufo = m_gameService->GetUFOState())
	{
		DrawSprite(g_ufoSprite, ufo->position);
	}

	if (const auto& boss = m_gameService->GetBossState())
	{
		DrawSprite(g_bossSprite, boss->position);
		DrawBossHealthBar(boss->position, boss->health, boss->maxHealth);
	}

	DrawEnemies(m_gameService->GetEnemiesState());
	DrawWalls(m_gameService->GetWallsState());
	DrawProjectiles(m_gameService->GetPlayerProjectilesState(), RED);
	DrawProjectiles(m_gameService->GetEnemyProjectilesState(), GREEN);
	DrawPowerUps(m_gameService->GetPowerUpPickups());
}

void GameUI::RenderPause()
{
	RenderGameplay();
	DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Color{ 0, 0, 0, 170 });

	DrawScreenTitle("PAUSED", 160, kTitleFontSize);
	DrawMenuList(kPauseMenuLabels, m_selectedPauseOption, 360);

	DrawTextCentered("UP/DOWN  SELECT     ENTER  CONFIRM     ESC  RESUME",
		GetScreenHeight() - 60, kHintFontSize, kDimGreen);
}

void GameUI::RenderGameOver() const
{
	const char* details = TextFormat("LEVEL %d", static_cast<int>(m_gameService->GetLevel()) + 1);
	const auto labels = GetVerdictLabels(GetVerdictItems(false, m_gameService->HasNextLevel()));

	DrawVerdictScreen("GAME OVER", "THE INVADERS HAVE LANDED", details, m_gameService->GetScore(),
		labels, m_selectedVerdictOption);
}

void GameUI::RenderVictory() const
{
	const char* details = TextFormat("LEVEL %d", static_cast<int>(m_gameService->GetLevel()) + 1);
	const auto labels = GetVerdictLabels(GetVerdictItems(true, m_gameService->HasNextLevel()));

	DrawVerdictScreen("VICTORY", "EARTH IS SAFE", details, m_gameService->GetScore(),
		labels, m_selectedVerdictOption);

}
