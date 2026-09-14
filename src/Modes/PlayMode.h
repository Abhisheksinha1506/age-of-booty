#pragma once

#include "GameMode.h"
#include "EntityManager.h"
#include "Render\Water.h" // IDrawWorld

class Camera3d;

class PlayMode : public GameMode, IDrawWorld
{
public:

	PlayMode();
	virtual ~PlayMode();

	float GetElapsedGameTime();

	// Returns true if the intermediate screen has closed and
	// we're actually playing the game
	bool IsGameStarted();

	// Called by the Router just before sending the game start message.  This
	// fills out a list of players in the game that the server wants to hear
	// a response from before the game will actually start.  
	void PreInitialize();
	void SetPlayerReady( Player *player );
	void HandleGameStartMessage();

	// Returns true if play mode was entered with more than one team.
	// Used for granting a win if all of one team quits.
	bool StartedWithMultipleTeams();

	DEFINE_CLASS_ID( PlayMode )

	virtual void Begin();
	virtual void End();

	virtual void Update();
	virtual void DrawWorld();
	virtual void DrawUI();

	void __fastcall OnSignInChanged( BaseSignal *data );
	void __fastcall OnInputDevicesChanged();

private:

	void UpdatePlayers();
	void UpdatePlayerCameras(); // Always done, even when paused, so viewports are right
	void UpdatePlayerHuds(); // special update for paused mode
	void HandlePickup(Player* player);
	void CheckForGameOver();
	void UpdateWinner();

	void DrawCamera(Camera3d& camera);
	void DrawWorld(Camera3d& camera, Camera3d& orig_camera);
	void DrawWorldLate(Camera3d& camera, Camera3d& orig_camera);

	// IDrawWorld interface
	void DrawReflectedWorld(Camera3d& camera, Camera3d& orig_camera);
	void DrawRefractedWorld(Camera3d& camera, Camera3d& orig_camera);

	void UpdateSpawn();

	EventSourceSignal& GetSignInChangedEvent();
	FunctorSignal<PlayMode> GetSignInChangedFunctor();
	EventSource& GetInputDevicesChangedEvent();
	BaseFunctor0 GetInputDevicesChangedFunctor();

private:

	struct PlayModeStateEnum
	{
		enum Enum
		{
			Invalid,
			EnteredPlayMode,
			WaitingForGameStart,
			GameStarted
		};
	};
	typedef PlayModeStateEnum::Enum PlayModeState;
	PlayModeState m_state;
	unsigned m_playerReadyFlags;
	float m_preInitTime;

	float m_nextSpawn; // absolute time in seconds to spawn again
	float m_elapsedGameTime; // time in seconds the game has been going

	bool m_oneTeam; //if the game was started with only one team

	bool m_sentBegin; // flag to send HudEvent at beginning of game

	// Xui scene for GameOver interface
	HXUIOBJ m_XuiGameOver;
	HXUIOBJ m_XuiWaitingToStartGame;
};


//-----------------------------------------------------------------------------
// inline implementation
//-----------------------------------------------------------------------------

inline float PlayMode::GetElapsedGameTime()
{
	return m_elapsedGameTime;
}

// Returns true if the intermediate screen has closed and
// we're actually playing the game
inline bool PlayMode::IsGameStarted()
{
	return m_state == PlayModeState::GameStarted;
}

inline bool PlayMode::StartedWithMultipleTeams()
{
	return !m_oneTeam;
}
