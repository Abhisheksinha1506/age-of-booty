//-----------------------------------------------------------------------------
// Implements our new game menu
//
// NetworkMenu.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiNetworkMenu.h"
#include "XuiLobbyList.h"
#include "Player\PlayerManager.h"
#include "Modes\PlayMode.h"
#include "Modes\LobbyMode.h"
#include "Modes\TitleMode.h"
//#include "Xonline.h"
#include "Network\NetSession.h"
#include "Network\SignIn.h"
#include "Util\LicenseManager.h"
#include "UI\StringTable.h"

static const long kMaximumInterfaceTextSize= 256;

static XuiObjectDescriptionMap s_objectDescriptions;

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

XuiNetworkMenu::XuiNetworkMenu() : CustomXuiClass(L"NetworkMenu", XUI_CLASS_SCENE)
{
	InitializeMembers();
}

XuiNetworkMenu::~XuiNetworkMenu()
{
	// d'tor doesn't have anything to do
}

//-----------------------------------------------------------------------------

HRESULT XuiNetworkMenu::CreateInstance( HXUIOBJ hObj )
{
/* XXX
	if (m_menu != NULL)
	{
		ERROR("Singleton!");
		return E_INVALIDARG;
	}
*/
	return S_OK;
}

//-----------------------------------------------------------------------------

bool XuiNetworkMenu::HandleInit( HXUIOBJ hObj )
{
	m_menu = hObj;

	XuiClass::ItemRef itemList[] =
	{
		{ &m_XboxLiveButton,	"XboxLiveButton",	IDS_MenuItemDescriptionXboxLive },
		{ &m_SystemLinkButton,	"SystemLinkButton",	IDS_MenuItemDescriptionSystemLink },
		//{ &m_LocalButton,		"LocalButton",		IDS_MenuItemDescriptionLocal },
		{ &m_DescriptionText,	"DescriptionText",	INVALID_STRING_ID },
		{ &m_BackButton,		"BackButton",		INVALID_STRING_ID }
	};
	Xui.FindChildren(m_menu, itemList, countof(itemList), &s_objectDescriptions);

	UserManager.UserChanged.Request( SignInFunction() );

#ifdef GAMESPY_BETA_BUILD
	XuiControlSetEnable( m_SystemLinkButton, false );
#endif

	return false;	// keep passing Init event to anyone else who cares
}

//-----------------------------------------------------------------------------

void XuiNetworkMenu::HandleDestroy( HXUIOBJ hObj )
{
	UserManager.UserChanged.Cancel( SignInFunction() );

	InitializeMembers();
}

//-----------------------------------------------------------------------------

// return UserIndex or ControllerId of user with input focus or XUSER_INDEX_NONE.
DWORD GetFocusUser()
{
	HXUIOBJ focus = XuiElementGetUserFocus( XUSER_INDEX_ANY );
	if (focus != NULL)
	{
		return XUSER_INDEX_ANY;
	}
	else // Always NULL when a specific user has focus... so check individuals?
	{
		for (unsigned u=0; u<XUSER_MAX_COUNT; ++u)
		{
			focus = XuiElementGetUserFocus( u );
			if (focus != NULL)
			{
				return u;
			}
		}
	}
	return XUSER_INDEX_NONE;
}

//-----------------------------------------------------------------------------

extern HXUIOBJ GetTitleMenu();
extern HXUIOBJ FindBack(HXUIOBJ ptr);

void XuiNetworkMenu::OnSignInChanged( BaseSignal *data )
{
	ASSERT( data->GetClassId() == SignInEventSignal::StaticClassId() );
	SignInEventSignal* signal = static_cast<SignInEventSignal*>(data);

	// If user signs out or is disconnected from LIVE, return to title menu
	if (signal->IsSignOut() || signal->IsDisconnectFromLive())
	{
		DWORD user = GetFocusUser();
		if (user == XUSER_INDEX_ANY || user == signal->m_controllerId)
		{
			// get current page (Multiplayer, Xbox Live, Player Match, etc.)
			HXUIOBJ focus = XuiElementGetUserFocus( BYTE(user) );
			HXUIOBJ page = FindBack( focus );

			DWORD return_to_title_message = IDS_UNKNOWN;
			if( signal->IsSignOut() )
			{
				// Generic message for returning to main menu because of sign out
				return_to_title_message = IDS_SIGNED_OUT_WHILE_PLAYING;
			}
			else if( signal->IsDisconnectFromLive() )
			{
				// Generic message for returning to main menu because of loss of connection to LIVE
				return_to_title_message = IDS_SIGNED_OUT_WHILE_IN_LOBBY;
			}
			DisplayAlertDialog(
				XUSER_INDEX_ANY,
				NULL,
				AlertDialogStyle::OK,
				return_to_title_message );

			// Navigate back to main menu
			HRESULT hr = XuiSceneNavigateBack( page, GetTitleMenu(), XUSER_INDEX_ANY );
			ASSERT(hr == S_OK);
		}
	}
}

//-----------------------------------------------------------------------------

void XuiNetworkMenu::NavigateBack()
{
	BYTE user = GameLobby::Get().GetLobbyOwnerIndex();
	HXUIOBJ back = XuiSceneGetBackScene(m_menu);
	assert(back != NULL);
	HRESULT hr = XuiSceneNavigateBack(m_menu, back, XUSER_INDEX_ANY);
	if (hr != S_OK)
	{
		ERROR("Navigate failed?\n");
	}
}

//-----------------------------------------------------------------------------

extern bool ShowLiveBlocked( BYTE controller_index );
extern bool ShowMultiplayerBlocked( BYTE controller_index );

bool XuiNetworkMenu::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	NetSession * session = Network.GetSession();
	bool trialVersion = LicenseManager.GameIsTrialVersion(NULL);
	bool unrestrictedTrialExpired = trialVersion ? LicenseManager.HasUnrestrictedTrialExpired() : false;
	bool unrestrictedTrialStarted = trialVersion ? LicenseManager.HasUnrestrictedTrialStarted() : false;
	bool press_handled = false;
	bool ok = false;
	bool load_lobby = false;
	bool guest_account_warning = false;
	bool not_on_live_warning = false;
	
	if (hObj == m_LocalButton)
	{
		load_lobby = true;

		session->HostLocalGame();
	}
	else if (hObj == m_SystemLinkButton)
	{
		// If in restricted trial, don't allow system link games
		if (LicenseManager.IsInRestrictedTrial())
		{
			LicenseManager.DisplayFeatureProhibitedInTrialVersionUI(controller_index);
		}
		else
		{
			HXUIOBJ fwd = Xui.SceneCreate("SystemLink.xur", PlayerId::Invalid, NULL);
			bool stayVisible = false;
			HRESULT hr = XuiSceneNavigateForward( m_menu, stayVisible, fwd, controller_index );
			ASSERT_MESSAGE( hr == S_OK, "menu failed?" );
		}
	}
	else if (hObj == m_XboxLiveButton)
	{
		if ( ShowLiveBlocked(controller_index) )
		{
			not_on_live_warning = true;
		}
		else if (ShowMultiplayerBlocked( controller_index ))
		{
			not_on_live_warning = true;
		}
		else
		{
			if (trialVersion && unrestrictedTrialExpired)
			{
				// Unrestricted trial has expired, show message saying this
				LicenseManager.DisplayXboxLivePlayExpiredInTrialVersionUI(controller_index);
			}
			else if (UserManager.GetUser(controller_index)->IsGuest())
			{
				guest_account_warning = true;
			}
			else
			{
				HXUIOBJ fwd = Xui.SceneCreate("Gamespy.xur", PlayerId::Invalid, NULL);
				bool stayVisible = false;
				HRESULT hr = XuiSceneNavigateForward( m_menu, stayVisible, fwd, controller_index );
				ASSERT_MESSAGE( hr == S_OK, "menu failed?" );

				// If this is the first time we're starting the multiplayer
				// trial, show a message explaining what it's all about.
				if (trialVersion && !unrestrictedTrialStarted)
				{
					LicenseManager.DisplayFirstTimeEnteringUnrestrictedTrial(controller_index);
					UserData *data = UserManager.GetUser(controller_index);
					if (data != NULL)
					{
						TitleProfileSettings *profile_settings = data->GetProfileSettings();
						profile_settings->SetMostRecentMultiplayerTrialTime();
					}
				}
			}
		}
	}
	else if ( hObj == m_BackButton )
	{
		NavBackOneScene( m_menu, 0 );
	}

	if( guest_account_warning )
	{
		DisplayAlertDialog(
			controller_index, // user to whom this error message applies
			hObj, // the invoking UI object
			AlertDialogStyle::OK,
			IDS_ALERT_GUEST_ACCOUNT_BLOCKED);
	}
	else if( not_on_live_warning )
	{
		// already displayed
	}
	else if( load_lobby == true )
	{
		// force device selection to facilitate auto-save of DLC and Shared maps
		if( UserManager.IsStorageDeviceSet(controller_index) == false )
		{
			UserManager.RequestDevice( controller_index );
		}

		LobbyMode::SetUserIndex( controller_index );
		Global.ChangeGameMode( LobbyMode::StaticClassId() );
	}

	if (ok) // never?
	{
		press_handled = true;
	}

	return press_handled;
}

//-----------------------------------------------------------------------------

bool XuiNetworkMenu::HandleSetFocus( HXUIOBJ hObj )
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
		WCHAR textBuffer[kMaximumInterfaceTextSize];
		
		InterfaceStringBuildFromId(textBuffer, countof(textBuffer), description_id);
		m_DescriptionText.SetText(textBuffer);
	}
	
	return true;
}

bool XuiNetworkMenu::HandleLoseFocus( HXUIOBJ hObj )
{
	m_DescriptionText.SetText( "" );
	return true;
}

//-----------------------------------------------------------------------------

void XuiNetworkMenu::Update()
{
	if (m_menu == NULL)
	{
		return; // menu not active
	}
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void XuiNetworkMenu::InitializeMembers()
{
	m_menu = NULL;

	m_XboxLiveButton = NULL;
	m_SystemLinkButton = NULL;
	m_LocalButton = NULL;

	m_DescriptionText = NULL;
}
