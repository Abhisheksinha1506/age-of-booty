#include "stdafx.h"
#include "XuiQuitDialog.h"
#include "Player\PlayerManager.h"
#include "Modes\LobbyMode.h"
#include "Modes\PlayMode.h"
#include "Modes\TitleMode.h"

extern EventSource1 SystemUI;
extern GameClass Game;

enum QuitTabs
{
	TAB_LEAVE_GAME,
	TAB_END_GAME,
	TAB_EXIT_LOBBY,
};

//-----------------------------------------------------------------------------
// STATIC functions
//-----------------------------------------------------------------------------

static HXUIOBJ s_dialog = NULL;

bool XuiQuitDialog::IsOpen()
{
	return (s_dialog != NULL);
}
void XuiQuitDialog::Hide()
{
	ASSERT( s_dialog != NULL );
	XuiDestroyObject( s_dialog );
	s_dialog = NULL;
}
void XuiQuitDialog::Show()
{
	// NOTE: this gets called when a player has the QuitDialog open in the lobby
	// and they get yanked by the leader into a Player Match (an unusual occurence)
	// Todo: have Hide() remember which controller has focus and which item is selected... then re-create the panel?
	// for now it seems ok to just close the dialog and let the use re-open it... since it's an unusual case.
}

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

XuiQuitDialog::XuiQuitDialog()
{
	InitValues(); 
}

XuiQuitDialog::~XuiQuitDialog()
{
	//nothing to do.
}

//-----------------------------------------------------------------------------

HRESULT XuiQuitDialog::OnInit(XUIMessageInit *pInitData, BOOL& bHandled)
{
	m_playerId = Xui.GetCreator();
	m_userIndex = XUSER_INDEX_NONE;

	Player* player = PlayerManager.FindPlayer( m_playerId );
	ASSERT_MESSAGE( player != NULL, "All XuiQuitDialog scenes should have an owner" );
	if (player != NULL)
	{
		m_userIndex = player->GetControllerIndex();

		Xui.LockInput( m_userIndex, m_hObj );

		InitValues();

		FindChildXuiObjects( m_hObj );

		void* data = pInitData->pvInitData;
		
		int tabIndex = TAB_EXIT_LOBBY;
		if (data != NULL)
		{
			bool bLeaveGame= *static_cast<bool*>(data);
			tabIndex = ( bLeaveGame ) ? TAB_LEAVE_GAME : TAB_END_GAME;
		}
		BOOL setFocus = TRUE;
		XuiTabSceneGoto( m_tabScene, tabIndex, setFocus );
	}
	
	if (Game.IsAdventure())
	{
		Game.Pause(GameClass::PauseReason::User);
	}

	bHandled= TRUE;

	ASSERT(s_dialog == NULL);
	s_dialog = m_hObj;

	return S_OK;
}

HRESULT XuiQuitDialog::OnDestroy()
{
	if (Game.IsAdventure())
	{
		Game.Resume(GameClass::PauseReason::User);
	}
	Xui.UnlockInput( m_userIndex, m_hObj );

	ASSERT( s_dialog == m_hObj );
	s_dialog = NULL;

	return S_OK;
}

//-----------------------------------------------------------------------------

HRESULT XuiQuitDialog::OnNotifyPress(HXUIOBJ hSource, BOOL& bHandled)
{
	bHandled = false;
	Player* player = PlayerManager.FindPlayer( m_playerId );
	if( player != NULL )
	{
		//player has confirmed wish to exit game
		BYTE controller_index = player->GetControllerIndex();
		if( hSource == m_quitButton )
		{
			ASSERT( Game.GetStatus() != GameClass::Lobby );
			//in game each player can quit individually
			player->SetQuit();
			NavigateBack();
		}
		else if (hSource == m_exitLobbyButton )
		{
			// in lobby if one local player quits the game, all local players quit the game
			ASSERT( Game.GetStatus() == GameClass::Lobby );
			Global.ChangeGameMode( TitleMode::StaticClassId() );
			NavigateBack();
		}
		else if( hSource == m_endGameButton )
		{
			HXUIOBJ back = XuiSceneGetBackScene( m_hObj );
			NavigateBack();
			Router.SetWinner( TeamId::Neutral );
		}
		else if( hSource == m_cancelQuitButton || hSource == m_cancelEndGameButton || hSource == m_backButton || hSource == m_cancelExitButton)
		{
			NavigateBack();
		}
	}
	return S_OK;
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void XuiQuitDialog::InitValues()
{ 
	m_tabScene = NULL;
	m_backButton = NULL;

	m_quitButton = NULL;
	m_cancelQuitButton = NULL; 
	m_endGameButton = NULL;
	m_cancelEndGameButton = NULL;
	m_exitLobbyButton = NULL;
	m_cancelExitButton = NULL;
}

void XuiQuitDialog::FindChildXuiObjects(HXUIOBJ node)
{
	XuiClass::ItemRef items[] = 
	{
		{ &m_tabScene, "QuitScenes" },
		//{ &m_backButton, "XuiBackButton" }, // link to real button not BackButton icon
		// Tab1
		{ &m_quitButton, "QuitButton" },
		{ &m_cancelQuitButton, "CancelQuitButton" },
		// Tab2
		{ &m_endGameButton, "EndGameButton" },
		{ &m_cancelEndGameButton, "CancelEndGameButton" },
		// Tab3
		{ &m_exitLobbyButton, "ExitButton" },
		{ &m_cancelExitButton, "CancelExitButton" },
	};

	Xui.FindChildren( node, items, countof(items) );

	//disable user tabbing.
	BOOL bCanTab = false;
	XuiTabSceneEnableTabbing( m_tabScene, bCanTab );
}

//-----------------------------------------------------------------------------

#include "XuiTitleMenu.h"

extern HXUIOBJ GetTitleMenu();

void XuiQuitDialog::BackToMenu( Player *player )
{
	if( player )
	{
		XuiSceneNavigateBack( m_hObj, GetTitleMenu(), XUSER_INDEX_ANY );
	}
}

void XuiQuitDialog::NavigateBack()
{
	//destroy this dialog
	HXUIOBJ back = XuiSceneGetBackScene( m_hObj );
	if( back )
	{
		HRESULT res = XuiSceneNavigateBack( m_hObj, back, XUSER_INDEX_ANY );
		if (res != S_OK)
		{
			// this happens after transition from InGameMenu which is destroyed before transition
			WARNING("Failed to navigate back?\n");
			XuiDestroyObject( m_hObj );
		}
	}
	else
	{
		WARNING("Could not find back scene, assuming it was displayed using XuiSceneNavigateFirst\n");
		XuiDestroyObject( m_hObj );
	}
}