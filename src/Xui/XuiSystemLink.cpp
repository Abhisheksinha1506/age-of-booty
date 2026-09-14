//-----------------------------------------------------------------------------
// Implements our new game menu
//
// SystemLink.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiSystemLink.h"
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

XuiSystemLink::XuiSystemLink() : CustomXuiClass(L"SystemLink", XUI_CLASS_SCENE)
{
	InitializeMembers();
}

XuiSystemLink::~XuiSystemLink()
{
	// d'tor doesn't have anything to do
}

//-----------------------------------------------------------------------------

HRESULT XuiSystemLink::CreateInstance( HXUIOBJ hObj )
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

bool XuiSystemLink::HandleInit( HXUIOBJ hObj )
{
	m_menu = hObj;

	XuiClass::ItemRef itemList[] =
	{
		{ &m_FindSysLinkButton,		"FindSysLinkButton",	IDS_MenuItemDescriptionFindSysLink },
		{ &m_CreateSysLinkButton,	"CreateSysLinkButton",	IDS_MenuItemDescriptionCreateSysLink },
		{ &m_DescriptionText,		"DescriptionText",		INVALID_STRING_ID },
	};
	Xui.FindChildren(m_menu, itemList, countof(itemList), &s_objectDescriptions);

	return false;	// keep passing Init event to anyone else who cares
}

//-----------------------------------------------------------------------------

void XuiSystemLink::HandleDestroy( HXUIOBJ hObj )
{
	InitializeMembers();
}

//-----------------------------------------------------------------------------

bool XuiSystemLink::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	bool press_handled = false;

	NetSession* session = Network.GetSession();

	bool ok = false;
	bool load_lobby = false;
	if (hObj == m_CreateSysLinkButton)
	{
		ok = session->HostSystemLink();
		if ( ok == false )
		{
			// Note: this happens if network cable is unplugged
			WARNING("HostSystemLink() failed.\n");
			DisplayAlertDialog( controller_index, m_menu, AlertDialogStyle::OK, IDS_ALERT_FAILED_TO_INITIATE_SYSTEM_LINK_SESSION_MESSAGE );
			Audio.Instance.PlayCue(AudioCue::LoginFailed);
		}
		else
		{
			load_lobby = true;
		}
	}
	else if (hObj == m_FindSysLinkButton)
	{
		load_lobby = false;

		// Set the lobby owner here
		LobbyMode::SetUserIndex( controller_index );

		ok = session->FindSystemLink();
		if (ok)
		{
			HXUIOBJ back = XuiSceneGetBackScene(m_menu);
			assert(back != NULL);
			HXUIOBJ fwd = Xui.SceneCreate("ChooseGame.xur", PlayerId::Invalid);
			if (fwd != NULL)
			{
				BYTE user = GameLobby::Get().GetLobbyOwnerIndex();
				bool stayVisible = false ;
				HRESULT hr = XuiSceneNavigateForward( m_menu, stayVisible, fwd, user );
				if (hr != S_OK)
				{
					ERROR("Navigate failed?\n");
					XuiDestroyObject(fwd);
				}
			}
		}
		else
		{
			// Note: this happens if network cable is unplugged
			WARNING("FindSystemLink() failed.\n");
			DisplayAlertDialog( controller_index, m_menu, AlertDialogStyle::OK, IDS_ALERT_FAILED_TO_INITIATE_SYSTEM_LINK_SESSION_MESSAGE );
			Audio.Instance.PlayCue(AudioCue::LoginFailed);
		}
	}

	if( load_lobby == true )
	{
		LobbyMode::SetUserIndex( controller_index );
		Global.ChangeGameMode( LobbyMode::StaticClassId() );
	}

	if (ok)
	{
		press_handled = true;
	}

	return press_handled;
}

//-----------------------------------------------------------------------------

bool XuiSystemLink::HandleSetFocus( HXUIOBJ hObj )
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

bool XuiSystemLink::HandleLoseFocus( HXUIOBJ hObj )
{
	m_DescriptionText.SetText( "" );
	return true;
}

//-----------------------------------------------------------------------------

void XuiSystemLink::Update()
{
	if (m_menu == NULL)
	{
		return; // menu not active
	}
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void XuiSystemLink::InitializeMembers()
{
	m_menu = NULL;

	m_FindSysLinkButton = NULL;
	m_CreateSysLinkButton = NULL;

	m_DescriptionText = NULL;
}
