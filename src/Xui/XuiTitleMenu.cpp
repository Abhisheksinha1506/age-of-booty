//-----------------------------------------------------------------------------
// Implements our xui in title menu
//
// TitleMenu.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiTitleMenu.h"
#include "Player\PlayerManager.h"
#include "Modes\PlayMode.h"
#include "Modes\ViewMode.h"
#include "Modes\MapEditorMode.h"
#include "Util\String.h"
#include "UI\StringTable.h"
#include "Xui\XuiNotSignedIn.h"
#include "Xui\XuiMapEditorEula.h"
#include "Network\SignIn.h"
#include "Modes\LobbyMode.h"
#include "Live\MatchmakingConfig.h"

// Singleton
XuiTitleMenu* XuiTitleMenu::Instance = NULL;

static XuiObjectDescriptionMap s_objectDescriptions;

enum TitleButtons
{
	NoButton=-1,
	SinglePlayerButton,
	MultiplayerButton,
	EditorButton,
	LeaderboardButton,
	BuddiesButton,
	DownloadButton,
	BuyButton,			// Unlock Full Game
	SignoutButton,
};
// Button return-address is set after menu button is pressed
// Button selection will be restored after next navigate back.
static TitleButtons TitleMenu_Button = NoButton;

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

XuiTitleMenu::XuiTitleMenu()
:CustomXuiClass(L"TitleMenu", XUI_CLASS_SCENE)
{
	// Ensure factory is a Singleton!
	assert(Instance == NULL);
	Instance = this;
	InitializeMembers();
}

XuiTitleMenu::~XuiTitleMenu()
{
	Instance = NULL;
}

//-----------------------------------------------------------------------------

#include "Util\FileLoader.h"
#include <shlobj.h>
#include <io.h>
#include <direct.h>

extern std::string g_CDKey;
bool g_ForceCDKeyEntry = false;

bool XuiTitleMenu::HandleInit( HXUIOBJ hObj )
{
	// Ensure menu is a Singleton!
	assert( m_XuiTitleMenu == NULL );
	m_XuiTitleMenu = hObj;
	FindChildXuiObjects( hObj );

	// set default focus
	XuiElementInitFocus( m_XuiTitleMenu, true );

	extern const WCHAR* GetVersionString();

	String<256> work;
	work.Set( StringTable::Lookup(IDS_VERSION) );
	work.Append( L" " );
	work.Append( GetVersionString() );
	m_VersionText.SetText( work );
	
	Xui.UpdateSource.Request(UpdateFunctor());

// CHECK FOR CD KEY
	// delete recent profile 

	if ( !g_ForceCDKeyEntry )
	{
		g_CDKey.clear();
		char path[MAX_PATH];
		if ( SHGetSpecialFolderPath( g_hWnd, path, CSIDL_APPDATA, TRUE ) )
		{
			strcat( path, "\\AgeOfBooty" );

			if ( _access( path, 0 ) == -1 )
			{
				_mkdir( path );
			}

			char fileName[MAX_PATH];
			sprintf( fileName, "%s\\cdkey.txt", path );
			if ( _access( fileName, 0 ) != -1 )
			{
				// read
				FILE * f = fopen(fileName, "rt");
				if ( f )
				{
					char buffer[64];
					fscanf( f, "%s\n", buffer );

					g_CDKey = buffer;
				}
			}
		}
	}
	if ( g_ForceCDKeyEntry || ( g_CDKey.size() == 0 ) )
	{
	// no cdkey.txt - show dialog
		g_ForceCDKeyEntry = false;

		XuiDialogInputStruct dialogInput;
		dialogInput.m_callback = Functor1<XuiTitleMenu, XuiDialogReturnStruct&>( this, &XuiTitleMenu::HandleDialog );

		Xui.DisplayDialog( "EnterCDKey.xur", PlayerId::Invalid, &dialogInput, m_XuiTitleMenu, 0 );
	}

	return false;	// keep passing Init event to anyone else who cares
}

//

void XuiTitleMenu::HandleDialog( XuiDialogReturnStruct & input )
{
	char path[MAX_PATH];
	if ( SHGetSpecialFolderPath( g_hWnd, path, CSIDL_APPDATA, TRUE ) )
	{
		strcat( path, "\\AgeOfBooty" );

		if ( _access( path, 0 ) == -1 )
		{
			_mkdir( path );
		}

		char fileName[MAX_PATH];
		sprintf( fileName, "%s\\cdkey.txt", path );

		FILE * f = fopen(fileName, "wt");
		if ( f )
		{
			fprintf( f, g_CDKey.c_str() );
			fprintf( f, "\n" );
			fclose( f );
		}
	}		
}

//-----------------------------------------------------------------------------

void XuiTitleMenu::HandleDestroy( HXUIOBJ hObj )
{
	Xui.UpdateSource.Cancel(UpdateFunctor());
	
	InitializeMembers();
}

//-----------------------------------------------------------------------------

void XuiTitleMenu::RestoreFocus()
{
	switch (TitleMenu_Button)
	{
	case SinglePlayerButton:
		XuiElementSetFocus( m_SinglePlayerButton );
		break;

	case MultiplayerButton:
		XuiElementSetFocus( m_MultiplayerButton );
		break;

	case LeaderboardButton:
		XuiElementSetFocus( m_LeaderboardButton );
		break;

	case BuddiesButton:
		XuiElementSetFocus( m_BuddiesButton );
		break;

	case DownloadButton:
		XuiElementSetFocus( m_DownloadButton );
		break;

	case EditorButton:
		XuiElementSetFocus( m_MapEditorButton );
		break;

	case BuyButton:
		XuiElementSetFocus( m_BuyFullVersionButton );
		break;

	case SignoutButton:
		XuiElementSetFocus( m_SignoutButton );
		break;
	}
	TitleMenu_Button = NoButton;
}

//-----------------------------------------------------------------------------

#if 0 // Save this function in case needed again?
bool XuiGetPath (HXUIOBJ scene, HXUIOBJ elem, WCHAR* path)
{
	if (scene != NULL && elem != NULL)
	{
		int count = 0;
		HXUIOBJ list[16];
		HXUIOBJ ptr = elem;
		while (ptr != NULL && (count < countof(list)))
		{
			list[count++] = ptr;

			HXUIOBJ parent = NULL;
			XuiElementGetParent(ptr,&parent);
			if (parent != NULL)
			{
				if (parent == scene)
				{
					path[0] = 0;
					for (int i=count-1; i>=0; --i)
					{
						const WCHAR* name = 0;
						XuiElementGetId(list[i],&name);
						if (path[0] != 0)
						{
							wcscat(path, L"\\");
						}
						wcscat(path, name);
					}
					return true;
				}
			}
			ptr = parent;
		}
	}
	return false; // failed
}
#endif

//-----------------------------------------------------------------------------

bool XuiTitleMenu::Navigate( const char* xui_file, BYTE userIndex, void* data, bool stayVisible)
{
	HXUIOBJ fwd = Xui.SceneCreate(xui_file, PlayerId::Invalid, data);
	// Note: XuiSceneNavigateBack() will destroy this scene later
	HRESULT hr = XuiSceneNavigateForward( m_XuiTitleMenu, stayVisible, fwd, userIndex );
	if (hr != S_OK)
	{
		ERROR("menu failed?\n");
		return false;
	}
	return true;
}

//-----------------------------------------------------------------------------

void XuiTitleMenu::ShowSignIn( BYTE user, XuiDialogCallback callback )
{
	XuiDialogInputStruct dialogInput= { callback };
	bool stayVisible= true;
	
	Xui.DisplayDialog( kSignInDialogResourceName, PlayerId::Invalid, &dialogInput, m_XuiTitleMenu, user );
	//Navigate(kSignInDialogResourceName, user, NULL, stayVisible);
}

void XuiTitleMenu::ShowEula( BYTE user, XuiDialogCallback callback )
{
	XuiDialogInputStruct dialogInput= { callback };
	bool stayVisible= true;
	
	Xui.DisplayDialog( kMapEditorEulaDialogResourceName, PlayerId::Invalid, &dialogInput, m_XuiTitleMenu, user );
}

void XuiTitleMenu::ShowNetworkMenu(XuiDialogReturnStruct &returnData)
{
	if (SignIn.IsSignedIn(returnData.m_userIndex))
	{
		bool stayVisible = false;
		Navigate("NetworkMenu.xur", returnData.m_userIndex, NULL, stayVisible);
	}
	// else, the user is not signed in; do not pass go
}

bool XuiTitleMenu::TryShowNetworkMenu(BYTE user)
{
	if (SignIn.IsSignedIn(user))
	{
		XuiDialogReturnStruct fakeDialogReturnData;
		fakeDialogReturnData.SetOkay( user );
		ShowNetworkMenu( fakeDialogReturnData );
		return true;
	}
	else // not signed in... force player to sign-in?
	{
		Functor1<XuiTitleMenu,XuiDialogReturnStruct&> func(this,&XuiTitleMenu::ShowNetworkMenu);
		ShowSignIn( user, func );
	}
	return false; // failed?
}

//-----------------------------------------------------------------------------

#include "Modes\AdventureMode.h"

void XuiTitleMenu::EnterSinglePlayer(XuiDialogReturnStruct &returnData)
{
	if (SignIn.IsSignedIn(returnData.m_userIndex))
	{
		AdventureMode::SetUserIndex( returnData.m_userIndex );
		Global.ChangeGameMode( AdventureMode::StaticClassId() );
	}
	// else, the user is not signed in; do not pass go
}

bool XuiTitleMenu::TryEnterSinglePlayer(BYTE user)
{
	if (SignIn.IsSignedIn(user))
	{
		XuiDialogReturnStruct data;
		data.SetOkay( user );
		EnterSinglePlayer( data );
		return true;
	}
	else
	{
		Functor1<XuiTitleMenu,XuiDialogReturnStruct&> func(this,&XuiTitleMenu::EnterSinglePlayer);
		ShowSignIn( user, func );
	}
	return false;
}

//-----------------------------------------------------------------------------

void XuiTitleMenu::ShowBuddies(XuiDialogReturnStruct& returnData)
{
	BYTE user = returnData.m_userIndex;
	if (SignIn.IsSignedInToLive(user))
	{
		Navigate("BuddyList.xur", user, (void*)user, true);
	}
	// else, the user is not signed in; do not pass go
}

//

bool XuiTitleMenu::TryShowBuddies(BYTE user)
{
	if (SignIn.IsSignedInToLive(user))
	{
		XuiDialogReturnStruct data;
		data.SetOkay( user );
		ShowBuddies( data );
		return true;
	}
	else if (SignIn.IsSignedIn(user))
	{
		DisplayAlertDialog(
			XUSER_INDEX_ANY, // user to whom this error message applies
			m_BuddiesButton, // the invoking UI object
			AlertDialogStyle::OK,
			IDS_ALERT_ACTION_REQUIRES_LIVE_SIGN_IN_MESSAGE);
	}
	else
	{
		Functor1<XuiTitleMenu,XuiDialogReturnStruct&> func(this,&XuiTitleMenu::ShowBuddies);
		ShowSignIn( user, func );
	}
	return false;
}

//-----------------------------------------------------------------------------

void XuiTitleMenu::ShowLeaderboards(XuiDialogReturnStruct &returnData)
{
	BYTE user = returnData.m_userIndex;
	if (SignIn.IsSignedInToLive(user))
	{
		Navigate("Leaderboards.xur", user, (void*)user, true);
	}
	// else, the user is not signed in; do not pass go
}

bool XuiTitleMenu::TryShowLeaderboard( BYTE user )
{
	if (SignIn.IsSignedInToLive(user))
	{
		XuiDialogReturnStruct data;
		data.SetOkay( user );
		ShowLeaderboards( data );
		return true;
	}
	else if (SignIn.IsSignedIn(user))
	{
		DisplayAlertDialog(
			XUSER_INDEX_ANY, // user to whom this error message applies
			m_LeaderboardButton, // the invoking UI object
			AlertDialogStyle::OK,
			IDS_ALERT_ACTION_REQUIRES_LIVE_SIGN_IN_MESSAGE);
	}
	else
	{
		Functor1<XuiTitleMenu,XuiDialogReturnStruct&> func(this,&XuiTitleMenu::ShowLeaderboards);
		ShowSignIn( user, func );
	}
	return false;
}

//-----------------------------------------------------------------------------

void XuiTitleMenu::ShowAchievements(XuiDialogReturnStruct &returnData)
{
	XuiSceneCreate( NULL, "AchievementsPC.xur", NULL, &m_AchievementsDialog );
	XuiSceneNavigateForward( m_XuiTitleMenu, true, m_AchievementsDialog, 0 );
/*
	BYTE user = returnData.m_userIndex;
	if (SignIn.IsSignedIn(user))
	{
		HRESULT hr = XShowAchievementsUI( user );
		assert(hr == 0);
	}
	// else, the user is not signed in; do not pass go
*/
}

bool XuiTitleMenu::TryShowAchievements(BYTE user)
{
	if (SignIn.IsSignedIn(user))
	{
		XuiDialogReturnStruct data;
		data.SetOkay( user );
		ShowAchievements( data );
		return true;
	}
	else
	{
		Functor1<XuiTitleMenu,XuiDialogReturnStruct&> func(this,&XuiTitleMenu::ShowAchievements);
		ShowSignIn( user, func );
	}
	return false;
}

//-----------------------------------------------------------------------------

void XuiTitleMenu::ShowDownloads(XuiDialogReturnStruct& returnData)
{
	if (returnData.IsOkay())
	{
		BYTE user = returnData.m_userIndex;
		if (SignIn.IsSignedInToLive(user))
		{
			HRESULT hr = XShowMarketplaceUI(
				user,
				XSHOWMARKETPLACEUI_ENTRYPOINT_CONTENTLIST,
				0,
				-1); // show all categories
			ASSERT(hr == S_OK);
		}
	}
}

bool XuiTitleMenu::TryDownloadContent( BYTE user )
{
	if (SignIn.IsSignedInToLive(user))
	{
		XuiDialogReturnStruct data;
		data.SetOkay( user );
		ShowDownloads( data );
		return true;
	}
	else if (SignIn.IsSignedIn(user))
	{
		DisplayAlertDialog(
			XUSER_INDEX_ANY, // user to whom this error message applies
			m_DownloadButton, // the invoking UI object
			AlertDialogStyle::OK,
			IDS_ALERT_ACTION_REQUIRES_LIVE_SIGN_IN_MESSAGE);
	}
	else
	{
		Functor1<XuiTitleMenu,XuiDialogReturnStruct&> func(this,&XuiTitleMenu::ShowDownloads);
		ShowSignIn( user, func );
	}
	return false;
}

//-----------------------------------------------------------------------------

void XuiTitleMenu::EnterMapEditor(XuiDialogReturnStruct &returnData)
{
	BYTE userIndex = returnData.m_userIndex;
	if (SignIn.IsSignedIn(userIndex))
	{
		// Make sure they accepted our Eula before entering the map editor
		if( returnData.m_resultEnum == XuiDialogReturnStruct::DIALOG_RESULT_OK )
		{
			// force device selection to facilitate auto-save of DLC and Shared maps
			if( UserManager.IsStorageDeviceSet(userIndex) == false )
			{
				UserManager.RequestDevice( userIndex );
			}

			HXUIOBJ mapEditMenu = Xui.SceneCreate( "MapEditorTitleMenu.xur", PlayerId::Invalid );
			if( mapEditMenu )
			{
				bool bStayVisible = true;
				XuiSceneNavigateForward( m_XuiTitleMenu, bStayVisible, mapEditMenu, userIndex );

				if (LicenseManager.GameIsTrialVersion(NULL))
				{
					LicenseManager.DisplayEnterMapEditorTrialDialog( userIndex, mapEditMenu );
				}
			}
			
		}
	}
	// else, the user is not signed in; do not pass go

}

void XuiTitleMenu::TryShowMapEditorEula(XuiDialogReturnStruct &returnData)
{
	if (SignIn.IsSignedIn(returnData.m_userIndex))
	{
		UserData *data = UserManager.GetUser( returnData.m_userIndex );
		if( data != NULL )
		{
			TitleProfileSettings *settings = data->GetProfileSettings();
			if( settings != NULL )
			{
				if( settings->GetEulaPreference() == EulaPreference::AlwaysAccept )
				{
					XuiDialogReturnStruct fakeDialogReturnData;
					fakeDialogReturnData.SetOkay( returnData.m_userIndex );
					EnterMapEditor( fakeDialogReturnData );
				}
				else
				{
					Functor1<XuiTitleMenu,XuiDialogReturnStruct&> func(this,&XuiTitleMenu::EnterMapEditor);
					ShowEula( returnData.m_userIndex, func );
				}
			}
		}
	}
	// else, the user is not signed in; do not pass go
}

bool XuiTitleMenu::TryEnterMapEditor(BYTE user)
{
	if (SignIn.IsSignedIn(user))
	{
		XuiDialogReturnStruct fakeDialogReturnData;
		fakeDialogReturnData.SetOkay( user );
		TryShowMapEditorEula( fakeDialogReturnData );
		return true;
	}
	else
	{
		Functor1<XuiTitleMenu,XuiDialogReturnStruct&> func(this,&XuiTitleMenu::TryShowMapEditorEula);
		ShowSignIn( user, func );
	}
	return false;
}

//-----------------------------------------------------------------------------

void XuiTitleMenu::ShowBuyGame(XuiDialogReturnStruct& returnData)
{
	BYTE userIndex = returnData.m_userIndex;
	if (SignIn.IsSignedInToLive(userIndex))
	{
		LicenseManager.ShowMarketplacePurchaseUI( userIndex );
	}
}

bool XuiTitleMenu::TryBuyGame( BYTE user )
{
	if (SignIn.IsSignedInToLive(user))
	{
		XuiDialogReturnStruct data;
		data.SetOkay( user );
		ShowBuyGame( data );
		return true;
	}
	else if (SignIn.IsSignedIn(user))
	{
		DisplayAlertDialog(
			XUSER_INDEX_ANY, // user to whom this error message applies
			m_BuyFullVersionButton, // the invoking UI object
			AlertDialogStyle::OK,
			IDS_ALERT_ACTION_REQUIRES_LIVE_SIGN_IN_MESSAGE);
	}
	else
	{
		Functor1<XuiTitleMenu,XuiDialogReturnStruct&> func(this,&XuiTitleMenu::ShowBuyGame);
		ShowSignIn( user, func );
	}
	return false;
}

//-----------------------------------------------------------------------------

bool ShowFriends( BYTE controller_index )
{
	// Gold, Silver and Guest but not Local profiles
	if (SignIn.IsSignedInToLive( controller_index ))
	{
		// Note: calling this function for a Local profile generates a single XN_SYS_UI (1=OPEN) event as if it is stuck open?
		HRESULT result = XShowFriendsUI( controller_index );
		if (!SUCCEEDED(result))
		{
			WARNING("###warning: failed to show friends UI for controller %d", controller_index);
		}
		return true;
	}
	return false;
}

//-----------------------------------------------------------------------------


bool XuiTitleMenu::HandlePress( HXUIOBJ obj, BYTE controller_index )
{
	bool signedIntoLive= SignIn.IsSignedInToLive(controller_index);
	
	if( obj == NULL )
	{
		return false;
	}

// TODO: release build loads much faster, but if it's not done by now we may need to display loading progress?
#ifdef _DEBUG //
	if (FileLoader.IsBusy())
	{
		WARNING("Button ignored during loading.");
		return false;
	}
#endif

	bool is_guest = SignIn.IsSignedIn(controller_index) && UserManager.GetUser(controller_index)->IsGuest();
	if (is_guest)
	{
		// Prevent guests from pressing most of the title menu buttons
		if (obj == m_SinglePlayerButton || obj == m_MultiplayerButton ||
			obj == m_LeaderboardButton || obj == m_BuddiesButton ||
			obj == m_DownloadButton || obj == m_MapEditorButton ||
			obj == m_BuyFullVersionButton)
		{
			DisplayAlertDialog(
				XUSER_INDEX_ANY, // user to whom this error message applies
				obj, // the invoking UI object
				AlertDialogStyle::OK,
				IDS_ALERT_GUEST_ACCOUNT_BLOCKED);

			// continue processing event
			return false;
		}
	}

	if (obj == m_FriendsButton)
	{
		ShowFriends( controller_index );
	}
	else if (obj == m_SinglePlayerButton)
	{
		TryEnterSinglePlayer( controller_index );
		TitleMenu_Button = SinglePlayerButton;
	}
	else if( obj == m_MultiplayerButton )
	{
		TryShowNetworkMenu( controller_index );
		TitleMenu_Button = MultiplayerButton;
	}
	else if (obj == m_LeaderboardButton)
	{
		TryShowLeaderboard( controller_index );
		TitleMenu_Button = LeaderboardButton;
	}
	else if (obj == m_BuddiesButton)
	{
		//TryShowAchievements( controller_index );
		TryShowBuddies( controller_index );
		TitleMenu_Button = BuddiesButton;
	}
	else if (obj == m_DownloadButton)
	{
		TryDownloadContent( controller_index );
		TitleMenu_Button = DownloadButton;
	}
	else if( obj == m_MapEditorButton )
	{
		TitleMenu_Button = EditorButton;
		TryEnterMapEditor( controller_index );
	}
	else if ( obj == m_BuyFullVersionButton )
	{
		TitleMenu_Button = BuyButton;
		TryBuyGame( controller_index );
	}
	else if( obj == m_ReturnToArcadeButton )
	{
		if (LicenseManager.GameIsFullVersion())
		{
			Global.Shutdown();
		}
		else
		{
			HXUIOBJ upsell_screen = Xui.SceneCreate("Trial_Upsell_Dialog.xur", PlayerId::Invalid);
			ASSERT( upsell_screen != NULL );
			bool bStayVisible = true;
			XuiSceneNavigateForward( m_XuiTitleMenu, bStayVisible, upsell_screen, controller_index );
		}
	}
	else if ( obj == m_SignoutButton )
	{
		Network.GamespySignOut();

		g_XUserData[0].mSignInState = eXUserSigninState_NotSignedIn;
	// delete recent profile 
		char path[MAX_PATH];
		if ( SHGetSpecialFolderPath( g_hWnd, path, CSIDL_APPDATA, TRUE ) )
		{
			strcat( path, "\\AgeOfBooty" );

			if ( _access( path, 0 ) == -1 )
			{
				_mkdir( path );
			}

			//std::string snick( nickName.begin(), nickName.end() );
			char fileName[MAX_PATH];
			sprintf( fileName, "%s\\profile.txt", path );
			unlink( fileName );
		}
	}

	// continue processing event
	return false;
}

//-----------------------------------------------------------------------------

bool XuiTitleMenu::HandleSetFocus( HXUIOBJ hObj )
{
	DWORD description_id = INVALID_STRING_ID;

	XuiObjectDescriptionMap::iterator it;
	it = s_objectDescriptions.find( hObj );
	if( it != s_objectDescriptions.end() )
	{
		description_id = it->second;
	}

	const WCHAR *description = StringTable::Lookup( description_id );
	m_DescriptionText.SetText( description );
	return true;
}

bool XuiTitleMenu::HandleLoseFocus( HXUIOBJ hObj )
{
	m_DescriptionText.SetText( "" );
	return true;
}

void XuiTitleMenu::OnUpdate(void)
{
	bool fullVersion= LicenseManager.GameIsFullVersion();

/*
	// if the focused element is the buy-button, and we become a full version of the game,
	// that means we just returned from the marketplace UI
	if (XuiElementHasFocus(m_BuyFullVersionButton) && fullVersion)
	{
		XuiElementSetFocus(m_SinglePlayerButton);
	}
*/
	
	// Show trial panel if not full-version and any players signed-in
	int numUsers = 0;
	if (!fullVersion)
	{
		for (DWORD userIndex= 0; userIndex<XUSER_MAX_COUNT; userIndex++)
		{
			UserData *user= UserManager.GetUser(userIndex);
			if (user!=NULL && user->IsSignedIn() && !user->IsGuest())
			{
				numUsers += 1;
			}
		}
	}
	m_TrialInfo.SetVisible( (numUsers > 0) );

#ifndef GAMESPY_BETA_BUILD
	m_DownloadButton.SetVisible(fullVersion);
	m_BuyFullVersionButton.SetVisible(!fullVersion);
#endif
	
	// Update is called once per frame in TitleMode, even when another dialog gains focus.
	// If the focus is on one of the buttons on this page...
	if (XuiElementTreeGetFocus(m_XuiTitleMenu)!=NULL)
	{
		// Check if a return addres was set for a particular button.
		if (TitleMenu_Button != NoButton)
		{
			RestoreFocus();
		}
	}

	if( MatchmakingConfig.IsInitComplete() )
	{
#ifdef GAMESPY_BETA_BUILD
		const WCHAR *message = L"Visit the Age of Booty Forums! http://capcom-unity.com/aob_beta";
#else
		const WCHAR *message = MatchmakingConfig.GetMessageOfTheDay();
#endif
		if( (message == NULL) || (*message == 0) )
		{
			m_MessageOfTheDay.SetVisible( false );
		}
		else
		{
			m_MessageOfTheDay.SetVisible( true );
			m_MessageOfTheDayText.SetText( message );
		}
	}
	else
	{
		m_MessageOfTheDay.SetVisible( false );
	}

	XuiControlSetEnable( m_SignoutButton, SignIn.IsSignedInToLive( 0 ) );

	return;
}

//-----------------------------------------------------------------------------

bool XuiTitleMenu::OnSetFocus(XUIMessageSetFocus* msg)
{
	// Warning: this code is modifying the message!
	// fixes problem where BackButton tries to give focus to a specific user
	// That behavior is only desired for the LobbyMenu.
	// Note: tried to override OnNavReturn() but SetFocus comes later.
	if (msg->UserIndex != XUSER_INDEX_ANY)
	{
		msg->UserIndex = XUSER_INDEX_ANY;
	}

	return false;
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void XuiTitleMenu::InitializeMembers()
{
	m_XuiTitleMenu = NULL;

	m_SinglePlayerButton = NULL;
	m_MultiplayerButton = NULL;
	m_MapEditorButton = NULL;
	m_LeaderboardButton = NULL;
	m_BuddiesButton = NULL;
	m_OptionsButton = NULL;
	m_DownloadButton = NULL;
	m_BuyFullVersionButton = NULL;
	m_ReturnToArcadeButton = NULL;

	m_FriendsButton = NULL;

	m_TrialInfo = NULL;

	m_DescriptionText = NULL;
	m_MessageOfTheDay = NULL;
	m_MessageOfTheDayText = NULL;

	m_VersionText = NULL;
}


void XuiTitleMenu::FindChildXuiObjects( HXUIOBJ menu )
{
	XuiClass::ItemRef itemList[] =
	{
		{ &m_SinglePlayerButton,	"SinglePlayerButton",	IDS_MenuItemDescriptionSinglePlayerButton },
		{ &m_MultiplayerButton,		"MultiplayerButton",	IDS_MenuItemDescriptionMultiplayerButton },
		{ &m_MapEditorButton,		"MapEditorButton",		IDS_MenuItemDescriptionMapEditorButton },
		{ &m_LeaderboardButton,		"LeaderboardButton",	IDS_MenuItemDescriptionLeaderboardButton },
		//{ &m_AchievementButton,		"AchievementButton",	IDS_MenuItemDescriptionAchievementButton },
		{ &m_BuddiesButton,			"BuddiesButton",		INVALID_STRING_ID },
		{ &m_OptionsButton,			"OptionsButton",		IDS_MenuItemDescriptionOptionsButton },
		//{ &m_DownloadButton,		"DownloadButton",		IDS_MenuItemDescriptionDownloadButton },
		{ &m_BuyFullVersionButton,	"BuyFullVersionButton",	IDS_MenuItemDescriptionBuyFullVersionButton },
		{ &m_ReturnToArcadeButton,	"ReturnToArcadeButton",	IDS_MenuItemDescriptionReturnToArcadeButton },
		{ &m_SignoutButton,			"SignoutButton",		IDS_MenuItemDescriptionSignOut },

		//{ &m_FriendsButton,	"FriendsButton", INVALID_STRING_ID },

		{ &m_DescriptionText,		"DescriptionText",		INVALID_STRING_ID },
		{ &m_MessageOfTheDay,		"MessageOfTheDay",		INVALID_STRING_ID },
		{ &m_MessageOfTheDayText,	"MessageOfTheDayText",	INVALID_STRING_ID },

		{ &m_VersionText,			"VersionText",			INVALID_STRING_ID },

		{ &m_TrialInfo,				"TrialAvailable",		INVALID_STRING_ID },
	};
	Xui.FindChildren(menu, itemList, countof(itemList), &s_objectDescriptions);

#ifdef GAMESPY_BETA_BUILD
	//XuiControlSetEnable( m_SinglePlayerButton,		false );
	XuiControlSetEnable( m_MapEditorButton,			false );
	XuiControlSetEnable( m_LeaderboardButton,		false );
	XuiControlSetEnable( m_BuyFullVersionButton,	false );
#endif
}

//-----------------------------------------------------------------------------
