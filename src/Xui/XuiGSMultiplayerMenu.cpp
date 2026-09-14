//

#include "stdafx.h"

//

#include "XuiGSMultiplayerMenu.h"
#include "UI\StringTable.h"
#include "World\World.h"

//

static XuiObjectDescriptionMap s_objectDescriptions;

//

HRESULT GSGameList::OnInit(XUIMessageInit *pInitData, BOOL& bHandled)
{
	return S_OK;
}

//

HRESULT GSGameList::OnNotifyPressEx(HXUIOBJ hObj, XUINotifyPress *msg, BOOL &bHandled)
{
// join game
	Network.JoinGSGame( 0 );
	return S_OK;
}

//

HRESULT GSGameList::OnGetSourceDataText(XUIMessageGetSourceText *pGetSourceTextData, BOOL &bHandled)
{
	pGetSourceTextData->szText = Network.GetGSGameName( pGetSourceTextData->iItem );
	bHandled = TRUE;
	return S_OK;
}

//

HRESULT GSGameList::OnGetItemCountAll(XUIMessageGetItemCount *pGetItemCountData, BOOL &bHandled)
{
	pGetItemCountData->cItems = Network.GetNumGSGames();
	return S_OK;
}

//

//

HRESULT GSPlayerList::OnInit(XUIMessageInit *pInitData, BOOL& bHandled)
{
	return S_OK;
}

//

HRESULT GSPlayerList::OnNotifyPressEx(HXUIOBJ hObj, XUINotifyPress *msg, BOOL &bHandled)
{
	return S_OK;
}

//

HRESULT GSPlayerList::OnGetSourceDataText(XUIMessageGetSourceText *pGetSourceTextData, BOOL &bHandled)
{
	pGetSourceTextData->szText = Network.GetGSPlayerName( pGetSourceTextData->iItem );
	bHandled = TRUE;
	return S_OK;
}

//

HRESULT GSPlayerList::OnGetItemCountAll(XUIMessageGetItemCount *pGetItemCountData, BOOL &bHandled)
{
	pGetItemCountData->cItems = Network.GetNumGSPlayers();
	bHandled = TRUE;
	return S_OK;
}

//

XuiGSMultiplayerMenu::XuiGSMultiplayerMenu(void) : CustomXuiClass( L"GSMultiplayerMenu", XUI_CLASS_SCENE )
{
	InitializeMembers();
}

//

XuiGSMultiplayerMenu::~XuiGSMultiplayerMenu(void)
{
}

//

void XuiGSMultiplayerMenu::RegisterControls( void )
{
	GSGameList::Register();
	GSPlayerList::Register();
}

//

void XuiGSMultiplayerMenu::Update( void )
{
	XuiElementSetShow( m_StartGameButton, Network.GetNumGSPlayers() > 0 );
}

//

HRESULT XuiGSMultiplayerMenu::CreateInstance( HXUIOBJ obj )
{
	if ( m_menu != NULL )
	{
		ERROR("Singleton");
		return E_INVALIDARG;
	}

	return S_OK;
}

//

bool XuiGSMultiplayerMenu::HandleInit( HXUIOBJ hObj )
{
	m_menu = hObj;
	
	XuiClass::ItemRef itemList[] = 
	{
		{ &m_HostLANGameButton, "HostLANGameButton",	INVALID_STRING_ID },
		{ &m_HostNetGameButton, "HostNetGameButton",	INVALID_STRING_ID },
		{ &m_FindGameButton,	"FindGameButton",		INVALID_STRING_ID },
		{ &m_StartGameButton,	"StartGameButton",		INVALID_STRING_ID },
		{ &m_GameList,			"GameList",				INVALID_STRING_ID },
		{ &m_PlayerList,		"PlayerList",			INVALID_STRING_ID }
	};

	Xui.FindChildren( m_menu, itemList, countof(itemList), &s_objectDescriptions );

	if ( m_StartGameButton )
	{
		XuiElementSetShow( m_StartGameButton, false );
	}

	return false;
}

//

void XuiGSMultiplayerMenu::HandleDestroy( void )
{
	InitializeMembers();
}

//

bool XuiGSMultiplayerMenu::HandleKeyDown(BYTE userIndex, DWORD keyCode)
{
	bool result = false;

	switch ( keyCode )
	{
	default:
		break;
	}

	return result;
}

//

bool XuiGSMultiplayerMenu::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	bool pressHandled = false;

	if ( hObj == m_HostLANGameButton )
	{
		Network.HostGSGame( NetworkClass::GSGameType::LAN );
	}
	else if ( hObj == m_HostNetGameButton )
	{
	}
	else if ( hObj == m_FindGameButton )
	{
		Network.FindGSGame();
	}
	else if ( hObj == m_StartGameButton )
	{
		//StartGame();
		Network.StartGSGame();
	}

	return pressHandled;
}

//

bool XuiGSMultiplayerMenu::StartGame( void )
{
	bool result = false;

//
// get IP addresses for each player, create a NetConnection
//

	int nPlayers = Network.GetNumGSPlayers();
	for ( int i = 0; i < nPlayers; i++ )
	{
		LPCWSTR pName = Network.GetGSPlayerName( i );

	}

	PlayerList plist;
	PlayerManager.GetPlayerList( plist );
	if (plist.size() > 0)
	{
		// Can't start an invalid map
		if( Game.Settings.Map == MapId::Invalid )
		{
			// TODO: Replace this error with a dialog
			ERROR( "Tried to start a game without a map selected.  This message isn't an error but should be a dialog box" );
			return false;
		}
		// Load a map file
		if (!MapManager.IsLoaded( Game.Settings.Map ))
		{
			Router.ChangeMap( Game.Settings.Map );
		}
		if (MapManager.IsLoaded( Game.Settings.Map ))
		{
			// Verify proper team layout
			int maxTeams = World.Map.GetNumTeamsSupported();
			if (maxTeams == 0)
			{
				// Free for all map allows random respawn.
				return true;
			}
			int numTeams = Team::GetNumActiveTeams();
			if (numTeams >= 0 && numTeams <= maxTeams)
			{
				// Todo: do there have to be multiple teams?
				return true;
			}
			else
			{
				HXUIOBJ fwd = Xui.SceneCreate("LobbyMessage.xur", PlayerId::Invalid);
				// Note: XuiSceneNavigateBack() will destroy this scene later
				bool stayVisible = true;
				HRESULT hr = XuiSceneNavigateForward( m_menu, stayVisible, fwd, XUSER_INDEX_ANY );
				if (hr != S_OK)
				{
					ERROR("menu failed?\n");
				}
			}
		}
	}

	return result;
}

//

void XuiGSMultiplayerMenu::InitializeMembers( void )
{
	m_menu = NULL;
	m_HostLANGameButton = NULL;
	m_HostNetGameButton = NULL;
	m_FindGameButton = NULL;
}

//

void XuiGSMultiplayerMenu::NavigateBack( void )
{
	BYTE user = GameLobby::Get().GetLobbyOwnerIndex();
	HXUIOBJ back = XuiSceneGetBackScene( m_menu );
	assert( back != NULL );
	HRESULT hr = XuiSceneNavigateBack( m_menu, back, user );
	if ( hr != S_OK )
	{
		ERROR("Navigate failed\n" );
	}
}

//
