#pragma once
#include "GameMode.h"

class AdventureMode : public GameMode
{
	DEFINE_CLASS_ID(AdventureMode)

public:

	AdventureMode();
	virtual ~AdventureMode();

	// which user is in control of the interface?
	static void SetUserIndex(int controller);
	static int GetUserIndex();

	virtual void Begin();
	virtual void End();

	virtual void Update();
	virtual void DrawWorld();

private:

	//exits the mode and displays a notification dialog for when users are no longer signed in
	void SignInDialogAndQuit();

	HXUIOBJ m_adventureMenu;

	bool m_exit;

	static int m_userIndex;
};