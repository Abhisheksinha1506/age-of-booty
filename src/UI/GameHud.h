#pragma once

// Singleton
extern class GameHudClass GameHud;

//-----------------------------------------------------------------------------

class GameHudClass // Todo: not used anymore!
{
public:

	GameHudClass()
	{
		assert(this == &GameHud); // Enforce Single instance!
	}
};
