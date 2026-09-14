#include "stdafx.h"
#include "XuiMapEditorEula.h"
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

MapEditorEula::MapEditorEula() : CustomXuiDialog(L"MapEditorEula", XUI_CLASS_SCENE)
{
	InitializeMembers();
}

MapEditorEula::~MapEditorEula()
{
	// deconstructor doesn't have anything to do
}

//-----------------------------------------------------------------------------

bool MapEditorEula::HandleInit( HXUIOBJ hObj, void* data )
{
	m_menu = hObj;

	XuiClass::ItemRef itemList[] =
	{
		{ &m_AlwaysAgreeButton,		"AlwaysAgreeButton" },
		{ &m_AgreeOneTimeButton,	"AgreeOneTimeButton" },
		{ &m_Disagree,				"Disagree" },
		{ &m_LShoulderButton,		"LShoulderButton" },
		{ &m_RShoulderButton,		"RShoulderButton" },
		{ &m_EulaPages,				"EulaPages" },
		{ &m_BackButton,			"BackButton" }
	};
	Xui.FindChildren(m_menu, itemList, countof(itemList), NULL);
	
	GetInputData( data );
	
	Functor<MapEditorEula> func( this, &MapEditorEula::Update );
	Timing.PerFrame.Request( func );

	return false;	// keep passing Init event to anyone else who cares
}

void MapEditorEula::HandleDestroy( HXUIOBJ hObj )
{
	Functor<MapEditorEula> func( this, &MapEditorEula::Update );
	Timing.PerFrame.Cancel( func );
	SendReturnData();
}

//-----------------------------------------------------------------------------

bool MapEditorEula::HandlePress( HXUIOBJ obj, BYTE controller_index )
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
	if( obj == m_AlwaysAgreeButton )
	{
		if( settings != NULL )
		{
			settings->SetEulaPreference(EulaPreference::AlwaysAccept);
		}
		Return( controller_index, XuiDialogReturnStruct::DIALOG_RESULT_OK );
		press_handled= true;
	}
	else if( obj == m_AgreeOneTimeButton )
	{
		if( settings != NULL )
		{
			settings->SetEulaPreference(EulaPreference::AlwaysShow);
		}
		Return( controller_index, XuiDialogReturnStruct::DIALOG_RESULT_OK );
		press_handled= true;
	}
	else if( obj == m_Disagree )
	{
		if( settings != NULL )
		{
			settings->SetEulaPreference(EulaPreference::AlwaysShow);
		}
		Return( controller_index, XuiDialogReturnStruct::DIALOG_RESULT_CANCEL );
		press_handled= true;
	}
	else if( obj == m_LShoulderButton )
	{
		XuiTabSceneGotoPrev( m_EulaPages );
	}
	else if( obj == m_RShoulderButton )
	{
		XuiTabSceneGotoNext( m_EulaPages );
	}
	else if( obj == m_BackButton )
	{
		Return( controller_index, XuiDialogReturnStruct::DIALOG_RESULT_CANCEL );
		press_handled = true;
	}
	
	return press_handled;
}

// Callbacks for when contained entities lose and gain focus
bool MapEditorEula::HandleSetFocus( HXUIOBJ hObj )
{
	if(	(hObj == m_AlwaysAgreeButton) ||
		(hObj == m_AgreeOneTimeButton) ||
		(hObj == m_Disagree) )
	{
		m_lastButtonFocused = hObj;
	}
	else
	{
		XuiElementSetFocus( m_lastButtonFocused );
	}
	return true;
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void MapEditorEula::InitializeMembers()
{
	m_menu = NULL;

	m_AlwaysAgreeButton = NULL;
	m_AgreeOneTimeButton = NULL;
	m_Disagree = NULL;
	m_LShoulderButton = NULL;
	m_RShoulderButton = NULL;
	m_EulaPages = NULL;

	m_lastButtonFocused = NULL;
}

//-----------------------------------------------------------------------------

void MapEditorEula::Update()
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

void MapEditorEula::Return( BYTE controller_index, XuiDialogReturnStruct::XuiDialogResultEnum retval )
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
