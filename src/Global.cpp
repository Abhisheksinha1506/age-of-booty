#include "stdafx.h"
#include "Global.h"
#include "World\TileSet.h"
#include "World\Map.h"
#include "Modes\SplashScreenMode.h"
#include "Modes\TitleMode.h"
#include "Modes\PlayMode.h"
#include "Modes\ViewMode.h"
#include "Modes\LobbyMode.h"
#include "Modes\MapEditorMode.h"
#include "Modes\AdventureMode.h"
#include "Player\Team.h"
#include "Util\LicenseManager.h"
#include "Util\FilePreloader.h"

// Singleton
GlobalClass Global;

//-----------------------------------------------------------------------------
// Transtion Manager
//-----------------------------------------------------------------------------

struct ITransition
{
	virtual ~ITransition() {}
	virtual bool IsComplete() = 0;
	virtual void Update() = 0;
};

ITransition* CurrentTransition = NULL;

class ModeTransition : public ITransition
{
public:
	ModeTransition( GameMode* newMode )
	{
		ASSERT(newMode != NULL);
		m_state = 0;
		m_newMode = newMode;
	}
	virtual bool IsComplete()
	{
		return (m_state == End);
	}
	virtual void Update()
	{
		// Fix 1st frame displaying garbage
		if (Global.GetActiveMode() == NULL) // initial mode when game launches
		{
			if (m_state < 2)
			{
				m_state = 2; // advance to begin
			}
		}
		switch( m_state )
		{
		case 1:
			Global.SetGameMode( NULL );			// End() the current mode
			m_state++;
			break;
		case 2:
			Global.SetGameMode( m_newMode );	// Begin() the new mode
			m_state = End;
			break;
		default:
			m_state++;
			break;
		}
	}
private:
	static const unsigned End = 255;
	unsigned m_state;
	GameMode* m_newMode;
};

bool GlobalClass::IsTransition()
{
	return (CurrentTransition != NULL);
}

void GlobalClass::UpdateTransition()
{
	if (CurrentTransition != NULL)
	{
		CurrentTransition->Update();

		if (CurrentTransition->IsComplete())
		{
			delete CurrentTransition;
			CurrentTransition = NULL;
		}
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

GameModeHandler::~GameModeHandler()
{
	ChangeGameMode(NULL);
	for( unsigned i = 0; i < m_modeList.size(); i++ )
	{
		delete m_modeList[i];
	}
	m_modeList.clear();
}

void GameModeHandler::Initialize()
{
	if( m_modeList.size() == 0 )
	{
	#ifndef RETAIL_BUILD // no ViewMode in RETAIL_BUILD
		m_modeList.push_back( new ViewMode() ); // TEST MODE
	#endif //RETAIL_BUILD
		m_modeList.push_back( new SplashScreenMode() );
		m_modeList.push_back( new TitleMode() );
		m_modeList.push_back( new LobbyMode() );
		m_modeList.push_back( new PlayMode() );
		m_modeList.push_back( new MapEditorMode() );
		m_modeList.push_back( new AdventureMode() );
	}
}

GameMode* GameModeHandler::FindGameMode(ClassId id)
{
	for (unsigned i=0; i<m_modeList.size(); i++)
	{
		GameMode* mode = m_modeList[i];
		if (mode->GetClassId() == id)
		{
			return mode;
		}
	}
	return NULL;
}

void GameModeHandler::SetGameMode(GameMode* mode)
{
	TickTimer ticks;
	ticks.Start();

    if (m_gameMode != mode)
    {
        if (m_gameMode != NULL)
        {
            m_gameMode->End();
            m_gameMode = NULL;
        }
        m_gameMode = mode;
        if (mode != NULL)
        {
            mode->Begin();
        }
    }

	ticks.Stop("Change Mode");
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

// Don't do bulk of initialization here because other systems may not be constructed yet.
GlobalClass::GlobalClass()
{
	assert(this == &Global); // Enforce single instance!
	hDirtyDiscThread = 0;
	m_dirtyDiscThreadId = 0;

	SpewFrame = false;
	Spawning = true;
	DisableAI = false;

	ShowPacketsSent = false;
	ShowPacketsReceived = false;
	ShowPort7Calls = false;

	DebugSpeedCheat = 1.0f;

	ZeroMemory( &m_fullScreen, sizeof(m_fullScreen) );

	DistanceBetweenHexes = Map::TileRadius * Sqrt3 * 1.001f;
	
	// perform initial license mask check
	LicenseManager.CheckLicenseStatus();
}

GlobalClass::~GlobalClass()
{
}

//-----------------------------------------------------------------------------

HRESULT GlobalClass::GlobalInitialize()
{
	Random.Randomize();

	GetDevice()->GetViewport( &m_fullScreen );

	m_modeHandler.Initialize();

	return S_OK;
}

HRESULT GlobalClass::GlobalInitializeFileIO()
{
	TickTimer ticks;

	// Load texture package
	ticks.Start();
	const char* font = "Fonts\\Button Plunder_16";
	if( FAILED( Global.GetFont()->Create( font ) ) )
	{
        return ATGAPPERR_MEDIANOTFOUND;
	}
	Global.GetResources().Create("Resources.xpr");
	Global.GetResources().CreateTextures( "textures" );
	ticks.Stop("Load texture resources");

	m_timer.Start();

	if (!m_basicFX.Load("Shaders\\Basic.bin"))
	{
		ERROR(false && "missing basic.bin");
        return ATGAPPERR_MEDIANOTFOUND;
	}
	if (!m_skinnedFX.Load("Shaders\\SkinnedMesh.bin"))
	{
		ERROR( "missing SkinnedMesh.fx" );
		return ATGAPPERR_MEDIANOTFOUND;
	}

	return S_OK;
}

//-----------------------------------------------------------------------------

extern bool gQuit;
void GlobalClass::Shutdown()
{
	Batch.Shutdown();
	gQuit = true;
/*XXX
	GetDevice()->Suspend();
	XLaunchNewImage( XLAUNCH_KEYWORD_DASH_ARCADE, 0 );
*/
}

//-----------------------------------------------------------------------------

DWORD WINAPI DirtyDiscThreadFunc( LPVOID param ) 
{ 
#ifdef _DEBUG
	__asm int 3;
#endif
	//XShowDirtyDiscErrorUI( XUSER_INDEX_ANY );
	return 0;
} 

void GlobalClass::DirtyDiscError()
{
	if (hDirtyDiscThread == NULL)
	{
		int stack = 0; // default size
		int flags = CREATE_SUSPENDED;
		hDirtyDiscThread = CreateThread(NULL, stack, DirtyDiscThreadFunc, NULL, flags, &m_dirtyDiscThreadId);
		if (hDirtyDiscThread != NULL)
		{
		/*
			#define THREAD_INDEX(core,thread) ((core)*2+(thread))
			DWORD index = THREAD_INDEX(1,0);
			while (true)
			{
				DWORD hr = XSetThreadProcessor(hDirtyDiscThread, index);
				if (hr == index)
					break;
			}
			int res = ResumeThread(hDirtyDiscThread);
			assert(res != -1);
		*/
		}
		else
		{
			ERROR("thread failed.");
		}
	}

	while( true )
	{
		D3DDevice *device = Global.GetDevice();
		if( device != NULL )
		{
			device->Clear( 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_XRGB(0,0,0), 1.0f, 0 );
			device->Present( NULL, NULL, NULL, NULL );
		}
	}
}

//-----------------------------------------------------------------------------

// Calls Update and Draw on all active GameModes
void GlobalClass::Update()
{
	LicenseManager.Update();
}

//-----------------------------------------------------------------------------

float GlobalClass::GetElapsedGameTime()
{
	GameMode* mode = m_modeHandler.GetActiveMode();
	if( mode != NULL && mode->GetClassId() == PlayMode::StaticClassId() )
	{
		PlayMode *play_mode = static_cast<PlayMode*>( mode );
		return play_mode->GetElapsedGameTime();
	}
	else
	{
		return GetTime();
	}
}

//-----------------------------------------------------------------------------

bool GameModeHandler::IsChangingModes()
{
	return (CurrentTransition != NULL);
}

void GameModeHandler::ResetMode()
{
	if (m_gameMode != NULL)
	{
		ASSERT( CurrentTransition == NULL );
		// Set Mode=NULL then restore to current state
		CurrentTransition = new ModeTransition( m_gameMode );
	}
}

// PCI - do not change immediately, may still be in context of old game mode
// must not transition between Update/Render cycle
// or Render will be called before Update for new game mode
void GameModeHandler::ChangeGameMode(ClassId id)
{
	GameMode* mode = FindGameMode(id);
//	ASSERT_MESSAGE(mode != NULL, "invalid mode");

	// Only change modes if different from the mode we're already in
	if ((mode != NULL) && (mode != m_gameMode))
	{
		if (CurrentTransition == NULL)
		{
			CurrentTransition = new ModeTransition( mode );
		}
		else // called twice?
		{
			WARNING( "ChangeGameMode called during transition?" );
		}
	}
}

//-----------------------------------------------------------------------------
