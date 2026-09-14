//-----------------------------------------------------------------------------
// Implements our new game menu
//
// Settings.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiSettings.h"
#include "XuiLobbyList.h"
#include "Player\PlayerManager.h"
#include "Modes\PlayMode.h"
#include "Modes\LobbyMode.h"
//#include "Xonline.h"
#include "Network\NetSession.h"
#include "Network\SignIn.h"
#include "UI\StringTable.h"
#include "XuiMapEditorEula.h"
#include "XuiNotSignedIn.H"

static XuiObjectDescriptionMap s_objectDescriptions;

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

XuiSettings::XuiSettings() : CustomXuiClass(L"Settings", XUI_CLASS_SCENE)
{
	InitializeMembers();
}

XuiSettings::~XuiSettings()
{
	// d'tor doesn't have anything to do
}

//-----------------------------------------------------------------------------

HRESULT XuiSettings::CreateInstance( HXUIOBJ hObj )
{
	if (m_menu != NULL)
	{
		ERROR("Singleton!");
		return E_INVALIDARG;
	}

	return S_OK;
}

//-----------------------------------------------------------------------------

bool XuiSettings::HandleInit( HXUIOBJ hObj )
{
	m_menu = hObj;

	XuiClass::ItemRef itemList[] =
	{
		//{ &m_GameDisplay,		"GameDisplay",			IDS_MenuItemDescriptionGameDisplay },
		{ &m_GameVolume,		"GameVolume",			IDS_MenuItemDescriptionGameVolume },
		//{ &m_DefaultDevice,		"DefaultDevice",		IDS_MenuItemDescriptionDefaultDevice },

		{ &m_DescriptionText,	"DescriptionText",	INVALID_STRING_ID },
	};
	Xui.FindChildren(m_menu, itemList, countof(itemList), &s_objectDescriptions);

	m_lastFocusedItem = NULL;

	return false;	// keep passing Init event to anyone else who cares
}

//-----------------------------------------------------------------------------

void XuiSettings::HandleDestroy( HXUIOBJ hObj )
{
	InitializeMembers();
}

//-----------------------------------------------------------------------------

bool XuiSettings::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	bool press_handled = false;

	if( hObj == m_GameVolume )
	{
	// on PC, no reason to force sign-in to set volume...
		if ( 1 ) //SignIn.IsSignedIn( controller_index ) )
		{
			HXUIOBJ volume = Xui.SceneCreate( "SetGameVolume.xur", PlayerId::Invalid, &controller_index );
			if( volume )
			{
				// Remember which button had focus when navigating away
				m_lastFocusedItem = hObj;

				bool bStayVisible = true;
				XuiSceneNavigateForward( m_menu, bStayVisible, volume, controller_index );
			}
		}
		else
		{
			XuiDialogInputStruct input;
			//input.m_callback = NULL;
			Xui.DisplayDialog( kSignInDialogResourceName, PlayerId::Invalid, &input, m_menu, controller_index );
		}
	}
	else if( hObj != 0 && hObj == m_GameDisplay )
	{	
		if( SignIn.IsSignedIn( controller_index ) )
		{
			// Remember which button had focus when navigating away
			m_lastFocusedItem = hObj;

			HXUIOBJ titleSafe = Xui.SceneCreate( "TitleSafeAdjust.xur", PlayerId::Invalid );
			bool stayVisible = true;
			XuiSceneNavigateForward( m_menu, stayVisible, titleSafe, controller_index );
		}
		else
		{
			XuiDialogInputStruct input;
			input.m_callback = Functor1<XuiSettings,XuiDialogReturnStruct&>(this, &XuiSettings::GameDisplay);
			Xui.DisplayDialog( kSignInDialogResourceName, PlayerId::Invalid, &input, m_menu, controller_index );
		}
	}
	else if( hObj == m_DefaultDevice )
	{
		if( SignIn.IsSignedIn( controller_index ) )
		{
			bool bForceShow = true;
			UserManager.RequestDevice( controller_index, bForceShow );
		}
		else
		{
			XuiDialogInputStruct input;
			input.m_callback = Functor1<XuiSettings,XuiDialogReturnStruct&>(this, &XuiSettings::DefaultDevice);
			Xui.DisplayDialog( kSignInDialogResourceName, PlayerId::Invalid, &input, m_menu, controller_index );
		}
	}
	
	return press_handled;
}

//-----------------------------------------------------------------------------

bool XuiSettings::HandleSetFocus( HXUIOBJ hObj )
{
	DWORD description_id = INVALID_STRING_ID;

	XuiObjectDescriptionMap::iterator it;
	it = s_objectDescriptions.find( hObj );
	if( it != s_objectDescriptions.end() )
	{
		description_id = it->second;
	}

	const WCHAR *description = L"";
	if( description_id != INVALID_STRING_ID )
	{
		description = StringTable::Lookup( description_id );
	}
	m_DescriptionText.SetText( description );
	return true;
}

bool XuiSettings::HandleLoseFocus( HXUIOBJ hObj )
{
	m_DescriptionText.SetText( "" );
	return true;
}

bool XuiSettings::OnSetFocus(XUIMessageSetFocus* msg)
{
	// When this scene gets focus, see if there's a button that
	// should receive default focus
	bool handled = false;

	if (m_lastFocusedItem != NULL)
	{
		HRESULT hr = XuiElementSetFocus(m_lastFocusedItem);
		m_lastFocusedItem = NULL;
		handled = (hr == S_OK);
	}

	return handled;
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void XuiSettings::InitializeMembers()
{
	m_menu = NULL;

	m_GameDisplay = NULL;
	m_GameVolume = NULL;
	m_DefaultDevice = NULL;

	m_DescriptionText = NULL;
}

void XuiSettings::MapEditorAgreement(XuiDialogReturnStruct &returnData)
{
	// nop
}

void XuiSettings::GameDisplay(XuiDialogReturnStruct &returnData)
{
	// nop
}

void XuiSettings::DefaultDevice(XuiDialogReturnStruct &returnData)
{
	// nop
}