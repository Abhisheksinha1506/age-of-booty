#include "stdafx.h"
#include "XuiNotSignedIn.h"
#include "Player\PlayerManager.h"
#include "Modes\PlayMode.h"
#include "Network\SignIn.h"
#include "Network\Network.h"
#include "Network\NetSession.h"
#include "XuiTitleMenu.h"
#include "Modes\LobbyMode.h"

// signal from SignInClass
extern EventSource1 SystemUI;

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

NotSignedIn::NotSignedIn() : CustomXuiDialog(L"NotSignedIn", XUI_CLASS_SCENE)
{
	InitializeMembers();
}

NotSignedIn::~NotSignedIn()
{
	// deconstructor doesn't have anything to do
}

//-----------------------------------------------------------------------------
#include <shlobj.h>

bool LoadProfileInfo( std::wstring & nickName, std::wstring & email, std::wstring & password )
{
	bool result = false;

	char path[MAX_PATH];
	if ( SHGetSpecialFolderPath( g_hWnd, path, CSIDL_APPDATA, TRUE ) )
	{
		strcat( path, "\\AgeOfBooty" );

		char fileName[MAX_PATH];
		sprintf( fileName, "%s\\profile.txt", path );

		FILE * f = fopen( fileName, "rt" );
		if ( f )
		{
			wchar_t buffer[256];
			
			fwscanf( f, L"%s\n", buffer );
			nickName = buffer;

			fwscanf( f, L"%s\n", buffer );
			email = buffer;

			fwscanf( f, L"%s\n", buffer );
			password = buffer;

			result = true;

			fclose( f );
		}
	}

	return result;
}

//

bool NotSignedIn::HandleInit( HXUIOBJ hObj, void* data )
{
	m_menu = hObj;

	if (SignIn.IsSignedIn( m_userIndex ))
	{
		WARNING("Presenting sign-in UI for a user who appears to already be signed in?");
	}

	XuiClass::ItemRef itemList[] =
	{
		{ &m_SignInGamespyButton,		"SignInGamespyButton" },
		//{ &m_SignInLocalButton,		"SignInLocalButton" },
		{ &m_ExitButton,		"ExitButton" },
		//{ &m_BackButton,	"XuiBackButton1" },
		{ &m_NickNameEdit,		"NickNameEdit" },
		{ &m_EmailEdit,			"EmailEdit" },
		{ &m_PasswordEdit,		"PasswordEdit" }
	};

	Xui.FindChildren(m_menu, itemList, countof(itemList), NULL);

	XuiTextElementObscureText( m_PasswordEdit, '*' );

	GetInputData( data );
	
	//FunctorVoid<NotSignedIn> func(this, &NotSignedIn::OnSystemUI );
	//SystemUI.Request( func );

	std::wstring nick, email, password;
	if ( LoadProfileInfo( nick, email, password ) )
	{
		XuiTextElementSetText( m_NickNameEdit,	nick.c_str() );
		XuiTextElementSetText( m_EmailEdit,		email.c_str() );
		XuiTextElementSetText( m_PasswordEdit,	password.c_str() );

	}
	else
	{
		// if we don't have a name, XUserGetName returns the name of the
		// user's computer
		//wchar_t wname[256];
		//XUserGetName( m_userIndex, wname, 256 );

		//XuiTextElementSetText( m_NickNameEdit, wname );
	}

	XuiTextElementSetMaxTextLength( m_NickNameEdit, GP_UNIQUENICK_LEN-1 );
	XuiTextElementSetMaxTextLength( m_EmailEdit,	GP_EMAIL_LEN-1 );
	XuiTextElementSetMaxTextLength( m_PasswordEdit, GP_PASSWORD_LEN-1 );

	return false;	// keep passing Init event to anyone else who cares
}

void NotSignedIn::HandleDestroy( HXUIOBJ hObj )
{
	//FunctorVoid<NotSignedIn> func(this, &NotSignedIn::OnSystemUI );
	//SystemUI.Cancel( func );
	
	SendReturnData();
}

//-----------------------------------------------------------------------------

bool NotSignedIn::HandlePress( HXUIOBJ obj, BYTE controller_index )
{
	bool press_handled = false;
	
	// If this user is signed in, go ahead and return success.
	if( SignIn.IsSignedIn( controller_index ) )
	{
		Return( controller_index, XuiDialogReturnStruct::DIALOG_RESULT_OK );
		press_handled= true;
	}
	else if ( obj == m_SignInLocalButton )
	{
		std::wstring nickname = XuiTextElementGetText( m_NickNameEdit );
		if ( nickname.empty() )
		{
			DisplayAlertDialog( 0, m_menu, AlertDialogStyle::OK, IDS_NO_LOGIN_ENTRIES );
		}
		else
		{
			XUserSetName( 0, nickname.c_str(), eXUserSigninState_SignedInLocally );
		}
	}
	else if ( obj == m_SignInGamespyButton )
	{
		std::wstring nickname = XuiTextElementGetText( m_NickNameEdit );
		std::wstring email = XuiTextElementGetText( m_EmailEdit );
		std::wstring password = XuiTextElementGetText( m_PasswordEdit );

		if ( nickname.empty() || email.empty() || password.empty() )
		{
		// put up error dialog
			DisplayAlertDialog( 0, m_menu, AlertDialogStyle::OK, IDS_NO_LOGIN_ENTRIES );
		}
		else
		{
		// attempt to sign in, put up "waiting" dialog, and start getting updates.
			Functor<NotSignedIn> time_func(this, &NotSignedIn::OnTimerCallback);
			Timing.PerFrame.Request( time_func );

			XuiControlSetEnable( m_SignInGamespyButton, false );
			Network.GamespySignIn( (const gsi_char*) nickname.c_str(), (const gsi_char*) email.c_str(), (const gsi_char*) password.c_str() );
			press_handled = true;
		}
	}
	else if( obj == m_ExitButton || obj == m_BackButton )
	{
		// Intercept normal back-button since it returns focus to a single player
		Return( controller_index, XuiDialogReturnStruct::DIALOG_RESULT_CANCEL ); // returns focus to any player
		press_handled= true;
	}
	
	return press_handled;
}

//

void NotSignedIn::OnTimerCallback( void )
{
	if ( Network.GamespySignInComplete() )
	{
		Functor<NotSignedIn> time_func(this, &NotSignedIn::OnTimerCallback);
		Timing.PerFrame.Cancel( time_func );

		if ( Network.GamespyIsSignedIn() )
		{
			std::wstring nickname = XuiTextElementGetText( m_NickNameEdit );
			HRESULT success = XUserSetName( 0, nickname.c_str(), eXUserSigninState_SignedInToLive );
			if ( !success )
			{
				//need to display info advising the user to enter a new name
			}
			else
			{
				
				Return( 0, XuiDialogReturnStruct::DIALOG_RESULT_OK );
			}
		}
		else
		{
		// get string from network class..
			DWORD stringID;

			switch ( Network.GamespyGetError() )
			{
			case GP_LOGIN_BAD_NICK:
				stringID = IDS_GAMESPY_LOGIN_ERROR_NICK;
				break;
			case GP_LOGIN_BAD_EMAIL:
				stringID = IDS_GAMESPY_LOGIN_ERROR_EMAIL;
				break;
			case GP_LOGIN_BAD_PASSWORD:
				stringID = IDS_GAMESPY_LOGIN_ERROR_PASSWORD;
				break;

			default:
				stringID = IDS_GAMESPY_LOGIN_ERROR_GENERAL;
				break;
			}
			DisplayAlertDialog( 0, m_menu, AlertDialogStyle::OK, stringID );
		}
	}
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void NotSignedIn::InitializeMembers()
{
	m_menu = NULL;
	m_SignInGamespyButton = NULL;
	m_SignInLocalButton = NULL;
	m_ExitButton = NULL;
	m_userIndex = 0;
}

//-----------------------------------------------------------------------------

void NotSignedIn::OnSystemUI(void* data)
{
	if (m_menu != NULL)
	{
		// SystemUI open/closed
		bool open = (data != 0);
		
		if (!open) // closed?
		{
			BYTE controllerIndex;
				
			if (0<=m_retValue.m_userIndex && m_retValue.m_userIndex<XUSER_MAX_COUNT)
			{
				controllerIndex= m_retValue.m_userIndex;
			}
			else
			{
				controllerIndex= XuiElementGetFocusUser(m_menu);
			}
			
			if (0<=m_retValue.m_userIndex && m_retValue.m_userIndex<XUSER_MAX_COUNT)
			{
				// ok
			}
			else
			{
				controllerIndex= XUSER_INDEX_ANY;
			}
			
			Return( controllerIndex, XuiDialogReturnStruct::DIALOG_RESULT_OK );
		}
	}
}

void NotSignedIn::Return( BYTE controller_index, XuiDialogReturnStruct::XuiDialogResultEnum retval )
{
	m_retValue.m_resultEnum= retval;
	m_retValue.m_userIndex= controller_index;
	
	HXUIOBJ backScene = XuiSceneGetBackScene( m_menu );
	
	if (backScene!=NULL)
	{
		XuiSceneNavigateBack( m_menu, backScene, XUSER_INDEX_ANY);
	}
	else
	{
		XuiDestroyObject( m_menu );
	}
	
	return;
}
