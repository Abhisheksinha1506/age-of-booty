//-----------------------------------------------------------------------------
// Implements our new game menu
//
// HelpAndOptions.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiHelpAndOptions.h"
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

XuiHelpAndOptions::XuiHelpAndOptions() : CustomXuiClass(L"HelpAndOptions", XUI_CLASS_SCENE)
{
	InitializeMembers();
}

XuiHelpAndOptions::~XuiHelpAndOptions()
{
	// d'tor doesn't have anything to do
}

//-----------------------------------------------------------------------------

HRESULT XuiHelpAndOptions::CreateInstance( HXUIOBJ hObj )
{
	if (m_menu != NULL)
	{
		ERROR("Singleton!");
		return E_INVALIDARG;
	}

	return S_OK;
}

//-----------------------------------------------------------------------------

bool XuiHelpAndOptions::HandleInit( HXUIOBJ hObj )
{
	m_menu = hObj;

	XuiClass::ItemRef itemList[] =
	{
		{ &m_GameDisplay,		"GameDisplay",			IDS_MenuItemDescriptionGameDisplay },
		{ &m_GameVolume,		"GameVolume",			IDS_MenuItemDescriptionGameVolume },
		{ &m_GameControls,		"GameControls",			IDS_MenuItemDescriptionGameControls	 },
		{ &m_MapEditorControls,	"MapEditorControls",	IDS_MenuItemDescriptionMapEditorControls },
		{ &m_Controls,			"Controls",				IDS_MenuItemDescriptionControls },
		{ &m_Credits,			"Credits",				IDS_MenuItemDescriptionCredits },
		{ &m_Settings,			"Settings",				IDS_MenuItemDescriptionSettings },

		{ &m_DescriptionText,	"DescriptionText",	INVALID_STRING_ID },
	};
	Xui.FindChildren(m_menu, itemList, countof(itemList), &s_objectDescriptions);

	m_lastFocusedItem = NULL;

#ifdef GAMESPY_BETA_BUILD
	XuiControlSetEnable( m_MapEditorControls, false );
#endif

	return false;	// keep passing Init event to anyone else who cares
}

//-----------------------------------------------------------------------------

void XuiHelpAndOptions::HandleDestroy( HXUIOBJ hObj )
{
	InitializeMembers();
}

//-----------------------------------------------------------------------------

bool XuiHelpAndOptions::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	bool press_handled = false;

/*XXX
	if( hObj == m_GameVolume )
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
	else if( hObj == m_GameDisplay )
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
			input.m_callback = Functor1<XuiHelpAndOptions,XuiDialogReturnStruct&>(this, &XuiHelpAndOptions::GameDisplay);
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
			input.m_callback = Functor1<XuiHelpAndOptions,XuiDialogReturnStruct&>(this, &XuiHelpAndOptions::DefaultDevice);
			Xui.DisplayDialog( kSignInDialogResourceName, PlayerId::Invalid, &input, m_menu, controller_index );
		}
	}
*/
	return press_handled;
}

//-----------------------------------------------------------------------------

bool XuiHelpAndOptions::HandleSetFocus( HXUIOBJ hObj )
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

bool XuiHelpAndOptions::HandleLoseFocus( HXUIOBJ hObj )
{
	m_DescriptionText.SetText( "" );
	return true;
}

bool XuiHelpAndOptions::OnSetFocus(XUIMessageSetFocus* msg)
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

void XuiHelpAndOptions::InitializeMembers()
{
	m_menu = NULL;

	m_GameDisplay = NULL;
	m_GameVolume = NULL;
	m_GameControls = NULL;
	m_MapEditorControls = NULL;
	m_Credits = NULL;

	m_DescriptionText = NULL;
}
