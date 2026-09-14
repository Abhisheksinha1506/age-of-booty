#pragma once
#include "GameMode.h"

class LobbyMode : public GameMode
{
	DEFINE_CLASS_ID(LobbyMode)

public:

	LobbyMode();
	virtual ~LobbyMode();

	// which user is in control of the interface?
	static void SetUserIndex(int controller);
	static int GetUserIndex();

	virtual void Begin();
	virtual void End();

	virtual void Update();
	virtual void DrawWorld();

private:
	void UpdatePlayers();
	void PlayerQuit( Player *player );

	// Sign-in callback
	void __fastcall OnSignInChanged( BaseSignal *data );


private:

	HXUIOBJ m_lobbyMenu;

	bool m_exit;

	static int m_userIndex;
};
