#include "stdafx.h"
#include "XuiFlipBook.h"
//#include "XuiLobbyMenu.h"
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

XuiFlipBook::XuiFlipBook() : CustomXuiDialog(L"XuiFlipBook", XUI_CLASS_SCENE)
{
	InitializeMembers();
}

XuiFlipBook::~XuiFlipBook()
{
	// deconstructor doesn't have anything to do
}

//-----------------------------------------------------------------------------

bool XuiFlipBook::HandleInit( HXUIOBJ hObj, void* data )
{
	m_menu = hObj;

	XuiClass::ItemRef itemList[] =
	{
		{ &m_LShoulderButton,		"LShoulderButton" },
		{ &m_RShoulderButton,		"RShoulderButton" },
		{ &m_GuidePages,			"XuiTabScene1" },
		{ &m_BackButton,			"XuiBackButton1" }
	};
	Xui.FindChildren(m_menu, itemList, countof(itemList), NULL);
	
	//GetInputData( data );
	
	//Functor<XuiFlipBook> func( this, &XuiFlipBook::Update );
	//Timing.PerFrame.Request( func );

	return false;	// keep passing Init event to anyone else who cares
}

void XuiFlipBook::HandleDestroy( HXUIOBJ hObj )
{
	//Functor<XuiFlipBook> func( this, &XuiFlipBook::Update );
	//Timing.PerFrame.Cancel( func );
	//SendReturnData();
}

//-----------------------------------------------------------------------------

bool XuiFlipBook::HandlePress( HXUIOBJ obj, BYTE controller_index )
{
	bool press_handled = false;

	// Grab the 
	UserData *user = UserManager.GetUser(controller_index);
	TitleProfileSettings *settings = NULL;
	if( user != NULL )
	{
		settings = user->GetProfileSettings();
	}

	// If this user is signed in, go ahead and return success.
	if( obj == m_LShoulderButton )
	{
		XuiTabSceneGotoPrev( m_GuidePages );
	}
	else if( obj == m_RShoulderButton )
	{
		XuiTabSceneGotoNext( m_GuidePages );
	}
	else if( obj == m_BackButton )
	{
		Return( controller_index, XuiDialogReturnStruct::DIALOG_RESULT_CANCEL );
		press_handled = true;
	}
	
	return press_handled;
}

// Callbacks for when contained entities lose and gain focus
bool XuiFlipBook::HandleSetFocus( HXUIOBJ hObj )
{
	if ( m_lastButtonFocused )
	{
		XuiElementSetFocus( m_lastButtonFocused );
	}

	return true;
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void XuiFlipBook::InitializeMembers()
{
	m_menu = NULL;

	m_LShoulderButton = NULL;
	m_RShoulderButton = NULL;
	m_GuidePages = NULL;

	m_lastButtonFocused = NULL;
}

//-----------------------------------------------------------------------------

void XuiFlipBook::Update()
{
	if( m_lastButtonFocused != NULL )
	{
		BYTE user = XuiElementGetFocusUser( m_lastButtonFocused );
		if( (user >= 0) && (user < XUSER_MAX_COUNT) )
		{
			// If the user signs out while the eula is up, cancel
			if( SignIn.IsSignedIn(user) == false )
			{
				Return( user, XuiDialogReturnStruct::DIALOG_RESULT_CANCEL );
			}
		}
	}
}

//-----------------------------------------------------------------------------

void XuiFlipBook::Return( BYTE controller_index, XuiDialogReturnStruct::XuiDialogResultEnum retval )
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
