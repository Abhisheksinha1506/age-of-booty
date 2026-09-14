//-----------------------------------------------------------------------------
// Implements our new game menu
//
// XboxLive.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiXboxLive.h"
#include "XuiLobbyList.h"
#include "Player\PlayerManager.h"
#include "Modes\PlayMode.h"
#include "Modes\LobbyMode.h"
//#include "Xonline.h"
#include "Network\NetSession.h"
#include "Network\SignIn.h"
#include "UI\StringTable.h"

static XuiObjectDescriptionMap s_objectDescriptions;

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

XuiXboxLive::XuiXboxLive() : CustomXuiClass(L"XboxLive", XUI_CLASS_SCENE)
{
	InitializeMembers();
}

XuiXboxLive::~XuiXboxLive()
{
	// d'tor doesn't have anything to do
}

//-----------------------------------------------------------------------------

HRESULT XuiXboxLive::CreateInstance( HXUIOBJ hObj )
{
/*
	if (m_menu != NULL)
	{
		ERROR("Singleton!");
		return E_INVALIDARG;
	}
*/
	return S_OK;
}

//-----------------------------------------------------------------------------

bool XuiXboxLive::HandleInit( HXUIOBJ hObj )
{
	m_menu = hObj;

	XuiClass::ItemRef itemList[] =
	{
		{ &m_OfficialMatchButton,	"OfficialMatchButton",	IDS_MenuItemDescriptionOfficialMatch },
		{ &m_PrivateMatchButton,	"PrivateMatchButton",	IDS_MenuItemDescriptionPrivateMatch },
//		{ &m_HostLiveGameButton,	"HostLiveGameButton",	IDS_MenuItemDescriptionHostLiveGame },
//		{ &m_FindLiveGameButton,	"FindLiveGameButton",	IDS_MenuItemDescriptionFindLiveGame },
		{ &m_DescriptionText,		"DescriptionText",		INVALID_STRING_ID },
		{ &m_BackButton,			"BackButton",			INVALID_STRING_ID },
	};
	Xui.FindChildren(m_menu, itemList, countof(itemList), &s_objectDescriptions);

#ifdef GAMESPY_BETA_BUILD
	XuiControlSetEnable( m_PrivateMatchButton, false );
#endif

	return false;	// keep passing Init event to anyone else who cares
}

//-----------------------------------------------------------------------------

void XuiXboxLive::HandleDestroy( HXUIOBJ hObj )
{
	InitializeMembers();
}

//-----------------------------------------------------------------------------

bool ShowLiveBlocked( BYTE controller_index )
{
	HXUIOBJ hObj = NULL; // the invoking UI object

	if (!SignIn.IsEveryoneSignedInToLive())
	{
		DWORD message = IDS_ALERT_ACTION_REQUIRES_LIVE_SIGN_IN_MESSAGE;

		// Check if You or Another controller are the cause of the problem.
		UserData* user = UserManager.GetUser(controller_index);
		if (user && user->IsSignedInToLive())
		{
			message = IDS_ALERT_LIVE_OTHER_BLOCKED_MESSAGE;
		}

		DisplayAlertDialog(
			controller_index, // user to whom this error message applies
			hObj, // the invoking UI object
			AlertDialogStyle::OK,
			message,
			IDS_ALERT_MULTIPLAYER_BLOCKED_TITLE,
			NULL,
			DEFAULT_BUTTON_LABEL_STRING_ID,
			DEFAULT_BUTTON_LABEL_STRING_ID,
			controller_index); //user to whom focus returns to after this error message closes

		return true;
	}
	return false;
}

bool ShowMultiplayerBlocked( BYTE controller_index )
{
	HXUIOBJ hObj = NULL; // the invoking UI object

	if (!UserManager.MultiplayerAllowed())
	{
		DWORD message = IDS_ALERT_MULTIPLAYER_BLOCKED_MESSAGE;

		// Check if You or Another controller are the cause of the problem.
		UserData* user = UserManager.GetUser(controller_index);
		if (user && user->IsSignedInToLive() && user->IsAllowedMultiplayer())
		{
			message = IDS_ALERT_MULTIPLAYER_OTHER_BLOCKED_MESSAGE;
		}

		DisplayAlertDialog(
			XUSER_INDEX_ANY,
			hObj,
			AlertDialogStyle::OK,
			message,
			IDS_ALERT_MULTIPLAYER_BLOCKED_TITLE,
			NULL,
			DEFAULT_BUTTON_LABEL_STRING_ID,
			DEFAULT_BUTTON_LABEL_STRING_ID,
			controller_index); //user to whom focus returns to after this error message closes

		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------

bool XuiXboxLive::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	NetSession* session = Network.GetSession();
	bool load_lobby = false;
	bool not_on_live_warning = false;
	
	// handle back button first - always allow user to back away from this screen
	if( hObj == m_BackButton )
	{
		HXUIOBJ back = XuiSceneGetBackScene( m_menu );
		if( back )
		{
			XuiSceneNavigateBack( m_menu, back, controller_index );
		}
		else
		{
			XuiDestroyObject( m_menu );
		}
	}
	else if (ShowLiveBlocked( controller_index ))
	{
		not_on_live_warning = true;
	}
	else if (ShowMultiplayerBlocked( controller_index ))
	{
		// absorbed by dialog
	}
	else if (hObj == m_OfficialMatchButton)
	{
		HXUIOBJ fwd = Xui.SceneCreate("OfficialMatch.xur", PlayerId::Invalid);
		
		if (fwd != NULL)
		{
			HRESULT hr = XuiSceneNavigateForward( m_menu, true, fwd, controller_index );
			ASSERT(SUCCEEDED(hr));
		}
	}
	else if (hObj == m_PrivateMatchButton)
	{
		// if our box is not allowed UCC, we cannot enter a private game lobby
		bool privateMatchAllowed= UserManager.UserCreatedContentAllowed();
		
		if (privateMatchAllowed)
		{
			Network.GetSession()->HostLiveGame();
			load_lobby= true;
		}
		else
		{
			// inform user
			DisplayAlertDialog(
				XUSER_INDEX_ANY,
				NULL,
				AlertDialogStyle::OK,
				IDS_ALERT_UCC_BLOCKED_MESSAGE,
				IDS_ALERT_UCC_BLOCKED_TITLE);
		}
	}
	//else if (hObj == m_HostLiveGameButton)
	//{
	//	Network.GetSession()->HostLiveGame();
	//	load_lobby = true;
	//}
	//else if (hObj == m_FindLiveGameButton)
	//{
	//	if( SignIn.IsSignedInToLive( controller_index ) )
	//	{
	//		load_lobby = false;
	//
	//		// Set the lobby owner here
	//		LobbyMode::SetUserIndex( controller_index );
	//
	//		ok = session->FindLiveGame();
	//		if (ok)
	//		{
	//			HXUIOBJ back = XuiSceneGetBackScene(m_menu);
	//			assert(back != NULL);
	//			HXUIOBJ fwd = Xui.SceneCreate("ChooseGame.xur", PlayerId::Invalid);
	//			if (fwd != NULL)
	//			{
	//				BYTE user = GameLobby::Get().GetLobbyOwnerIndex();
	//				XuiSceneNavigateBack(m_menu, back, user);
	//				HRESULT hr = XuiSceneNavigateForward( back, false, fwd, user );
	//				if (hr != S_OK)
	//				{
	//					ERROR("Navigate failed?\n");
	//					XuiDestroyObject(fwd);
	//				}
	//			}
	//		}
	//		else
	//		{
	//			WARNING("FindLiveGame() failed.\n");
	//			Audio.Instance.PlayCue(AudioCue::LoginFailed);
	//		}
	//	}
	//	else
	//	{
	//		not_on_live_warning = true;
	//	}
	//}

	if( not_on_live_warning )
	{
		// already displayed
	}
	else if( load_lobby == true )
	{
		LobbyMode::SetUserIndex( controller_index );
		Global.ChangeGameMode( LobbyMode::StaticClassId() );
	}

	return false; // pass message on to anyone else who cares
}

//-----------------------------------------------------------------------------

bool XuiXboxLive::HandleSetFocus( HXUIOBJ hObj )
{
	DWORD description_id = INVALID_STRING_ID;

	XuiObjectDescriptionMap::iterator it;
	it = s_objectDescriptions.find( hObj );
	if( it != s_objectDescriptions.end() )
	{
		description_id = it->second;
	}

	if ( description_id != INVALID_STRING_ID )
	{
		const WCHAR *description = StringTable::Lookup( description_id );
		m_DescriptionText.SetText( description );
	}
	
	return true;
}

bool XuiXboxLive::HandleLoseFocus( HXUIOBJ hObj )
{
	m_DescriptionText.SetText( "" );
	return true;
}

//-----------------------------------------------------------------------------

void XuiXboxLive::Update()
{
	if (m_menu == NULL)
	{
		return; // menu not active
	}
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void XuiXboxLive::InitializeMembers()
{
	m_menu = NULL;

	m_OfficialMatchButton = NULL;
	m_PrivateMatchButton = NULL;
	//m_HostLiveGameButton = NULL;
	//m_FindLiveGameButton = NULL;

	m_DescriptionText = NULL;
}
