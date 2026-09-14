#pragma once

#include "ATG\AtgApp.h"
#include "ATG\AtgUtil.h"
#include "ATG\AtgResource.h"
#include "ATG\AtgFont.h"
#include "Render\GameEffect.h"
#include "Util\ClassId.h"
#include "Network\Network.h"
#include "Util\Random.h"
#include "Render\SpriteBatch.h"
#include "Render\RenderFlags.h"
#include "Xui\Xui.h"
#include "Render\Viewport.h"

class Camera3d;
class GameMode;

typedef std::vector<class BaseEntity*> EntityVector;

// Singleton
extern class GlobalClass Global;

//-----------------------------------------------------------------------------

#include "Modes\GameMode.h"

struct GameModeHandler
{
public:

	GameModeHandler()
	{
		m_gameMode = NULL;
	}

	~GameModeHandler();

	void Initialize();

	// Returns true if we've been asked to change modes
	bool IsChangingModes();

	// return the active game state
	GameMode* GetActiveMode()
	{
		return m_gameMode;
	}

	bool IsActiveMode(ClassId id)
	{
		if (m_gameMode != NULL)
		{
			if (m_gameMode->GetClassId() == id)
			{
				return true;
			}
		}
		return false;
	}

	GameMode* FindGameMode(ClassId id);

	void ResetMode();

	void ChangeGameMode(ClassId id);

	void FinishChanges();

private: // Private member functions ==========================================

	friend class GlobalClass;

	// Deactivate old game mode activate new game mode
	// Should only be called as a result of ChangeGameMode
	void SetGameMode(GameMode* newMode);

private:

	GameMode* m_gameMode; // active game mode

	std::vector<GameMode*> m_modeList;

};

//-----------------------------------------------------------------------------

class GlobalClass
{
public:

	float DistanceBetweenHexes;

	SpriteBatch Batch;

	RandomGenerator<StandardRand> Random;

// Debug Variables

	bool DisableAI;					// debug = set (true) to stop AI from thinking/moving etc.
	bool SpewFrame;					// debug
	bool Spawning;					// debug
	bool ShowPacketsSent;			// debug
	bool ShowPacketsReceived;		// debug
	bool ShowPort7Calls;			// debug

	float DebugSpeedCheat;			// debug

	RenderFlagClass RenderFlags;	// debug

public: // Public member functions ============================================

	GlobalClass();
	~GlobalClass();

	// call once when App starts
	HRESULT GlobalInitialize();			// Sets up game modes
	HRESULT GlobalInitializeFileIO();	// Has file I/O

	void Shutdown();
	void DirtyDiscError();

	// The main update function for the game
	void Update();

	ATG::Timer& GetTimer()
	{
		return m_timer;
	}

	// Returns how long the game has been running (in seconds)
	// For most functions, GetDT should be used instead
	double GetTimeDouble();
	float GetTime();

	// Returns the DT of the current frame
	double GetDTDouble();
	float GetDT();

	//Graphics& GetGraphics();
	//Input& GetInput();

	D3DDevice* GetDevice()
	{
		return ATG::g_pd3dDevice;
	}

	bool IsWideScreen()
	{
		return (ATG::g_Widescreen == TRUE);
	}

	float GetElapsedGameTime();

	// package of textures etc.
	ATG::PackedResource& GetResources()
	{
		return m_resources;
	}

	Camera3d* GetActiveCamera()
	{
		return m_camera;
	}
	Camera3d* SetActiveCamera(Camera3d* cam)
	{
		Camera3d* previous = m_camera;
		m_camera = cam;
		return previous;
	}
	Viewport GetMainViewport()
	{
		return m_fullScreen;
	}
	void SetViewportDim( int width,  int height )
	{
		m_fullScreen.Width	= width;
		m_fullScreen.Height	= height;
	}

	// default font
	ATG::Font* GetFont()
	{
		return &m_font;
	}

	GameEffect* GetBasicEffect()
	{
		return &m_basicFX;
	}

	GameEffect* GetSkinnedEffect()
	{
		return &m_skinnedFX;
	}

	GameMode* GetActiveMode()
	{
		return m_modeHandler.GetActiveMode();
	}

	void ResetMode()
	{
		m_modeHandler.ResetMode();
	}

	void ChangeGameMode(ClassId id)
	{
		m_modeHandler.ChangeGameMode(id);
	}

	// Returns true if we've been asked to change modes
	bool IsChangingModes()
	{
		return m_modeHandler.IsChangingModes();
	}

	GameMode* FindGameMode(ClassId id)
	{
		return m_modeHandler.FindGameMode(id);
	}

	// Used to comply with TCR #022
	// Break mode-change transitions into multiple frames to avoid frames longer than 66 milliseconds
	bool IsTransition();
	void UpdateTransition();

	std::list<GameEffect *> AllGameEffects;

private: // Private member functions ==========================================

	friend class ModeTransition;

	// Deactivate old game mode activate new game mode
	// Should only be called as a result of ChangeGameMode
	void SetGameMode(GameMode* newMode)
	{
		m_modeHandler.SetGameMode( newMode );
	}

private: // Private member variables ==========================================

	ATG::Timer m_timer;
	Viewport m_fullScreen;
	Camera3d* m_camera;
	ATG::PackedResource m_resources;
	ATG::Font m_font; // Font for drawing text
	GameEffect m_basicFX;
	GameEffect m_skinnedFX;
	GameModeHandler m_modeHandler;

	HANDLE hDirtyDiscThread;
	DWORD m_dirtyDiscThreadId;
};

//=============================================================================
// Inline implementation
//=============================================================================

inline double GlobalClass::GetTimeDouble()
{
	return m_timer.GetAppTime();
}

inline double GlobalClass::GetDTDouble()
{
	return m_timer.GetDt();
}

inline float GlobalClass::GetTime()
{
	return (float)m_timer.GetAppTime();
}

inline float GlobalClass::GetDT()
{
	return (float)m_timer.GetDt();
}

//-----------------------------------------------------------------------------
