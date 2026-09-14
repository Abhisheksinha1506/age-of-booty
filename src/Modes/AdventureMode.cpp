#include "stdafx.h"
#include "AdventureMode.h"
#include "Xui\XuiLobbyScreen.h"
#include "UI\Tutorial.h"
//#include "ATG\AtgInput.h"
#include "Modes\PlayMode.h"
#include "Modes\TitleMode.h"
//#include "Modes\ViewMode.h"
//#include "Player\Team.h"
#include "Player\PlayerManager.h"
//#include "Facets\BuildingFacet.h"
#include "Network\SignIn.h"
#include "Network\Network.h"
#include "Network\NetSession.h"
#include "World\World.h"

//-----------------------------------------------------------------------------

AdventureMode::AdventureMode()
{
	m_adventureMenu = NULL;
	m_exit = false;
	m_userIndex = -1; // Invalid
}

AdventureMode::~AdventureMode()
{
}

//-----------------------------------------------------------------------------
// Static members
//-----------------------------------------------------------------------------

int AdventureMode::m_userIndex = -1;

void AdventureMode::SetUserIndex(int controller)
{
	m_userIndex = controller;
}

int AdventureMode::GetUserIndex()
{
	return m_userIndex;
}

//-----------------------------------------------------------------------------

void AdventureMode::SignInDialogAndQuit()
{
	DisplayAlertDialog( m_userIndex, m_adventureMenu, AlertDialogStyle::OK, IDS_SIGNED_OUT_WHILE_EDITING );
	m_exit = true;
}

//-----------------------------------------------------------------------------

void AdventureMode::Begin()
{
	GameMode::Begin();

	m_exit = false;

	// User must be initialized and valid to enter this mode
	if( !SignIn.IsSignedIn(m_userIndex) )
	{
		SignInDialogAndQuit();
		return;
	}
	
	m_adventureMenu= Xui.SceneCreate("ChooseAdventure.xur", PlayerId::Invalid);
	if (m_adventureMenu!=NULL)
	{
		HRESULT hr= XuiSceneNavigateFirst(Xui.GetLayer(0), m_adventureMenu, m_userIndex);
		
		if (FAILED(hr))
		{
			ERROR("###error: failed to load adventure screen ui!");
		}
	}
	else
	{
		m_exit= true;
		
		return;
	}

	// Set default game options for the user who started the adventure
	Game.UseProfileSettings( (BYTE)m_userIndex );
}

//-----------------------------------------------------------------------------

void AdventureMode::End()
{
	GameMode::End();

	if( m_adventureMenu != NULL )
	{
		XuiDestroyObject( m_adventureMenu );
		m_adventureMenu = NULL;
	}

	// Flush players when returning to TitleMenu
	// Preserve list when transition to PlayMode
	if (Game.GetStatus() != GameClass::Starting)
	{
		Network.GetSession()->RequestDestroySession();
		Game.SetStatus( GameClass::None );
		Game.SetLobbyOwner( PlayerId::Invalid );
		World.Reset();
	}
}

//-----------------------------------------------------------------------------

void AdventureMode::DrawWorld()
{
}

//-----------------------------------------------------------------------------

void AdventureMode::Update()
{
	if (m_exit)
	{
		Global.ChangeGameMode( TitleMode::StaticClassId() );
	}
	if( !SignIn.IsSignedIn(m_userIndex) )
	{
		SignInDialogAndQuit();
	}
}

