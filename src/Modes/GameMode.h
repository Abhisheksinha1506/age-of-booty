#pragma once
#include "Util\ClassId.h"

class GameMode
{
public:

	GameMode();
	virtual ~GameMode();

	virtual ClassId GetClassId() = 0;

	virtual bool IsActive()
	{
		return m_active;
	}

	virtual void Begin();
	virtual void End();

	virtual void Update();
	virtual void DrawWorld();	// Draw 3d things (can have AA)
	virtual void DrawUI();		// Draw 2d things (no AA)

	// clear screen then call Draw() and present
	virtual void DrawFull();

private:
	bool m_active;
};
