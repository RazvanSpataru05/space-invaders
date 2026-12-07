#include "GameUI.h"
#include "GameServiceFactory.h"

#include <exception>
#include <iostream>

int main()
{
	try
	{
		GameUI gameUI(GameLogic::GameServiceFactory::CreateGameService());

		gameUI.Initialize();
		gameUI.Run();
	}
	catch (const std::exception& e)
	{
		std::cerr << "Space Invaders could not start: " << e.what() << '\n';
		return 1;
	}
}
