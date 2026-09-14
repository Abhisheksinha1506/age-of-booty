//-----------------------------------------------------------------------------
// Implements game selection for SystemLink
//
// ChooseMap.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiGameList.h"
#include "Network\NetSession.h"
#include "Modes\LobbyMode.h"

//=============================================================================
// XuiChooseGame::GameList
//=============================================================================
XuiChooseGame::GameList::GameList() //: CustomXuiClass(L"GameList", XUI_CLASS_LIST) 
{
}

//=============================================================================
XuiChooseGame::GameList::~GameList() 
{
}

//=============================================================================

HRESULT XuiChooseGame::GameList::OnInit(XUIMessageInit *pInitData, BOOL& bHandled)
{
	SetInstance();
	UpdateList();
	Xui.UpdateSource.Request( UpdateFunctor() );
	return S_OK;
}

HRESULT XuiChooseGame::GameList::OnDestroy()
{
	Xui.UpdateSource.Cancel( UpdateFunctor() );
	return S_OK;
}

//-----------------------------------------------------------------------------

void XuiChooseGame::GameList::UpdateList()
{
	int oldSize = m_list.size();

	// Todo: preserve order of persistent items?
	m_list.clear();

	NetSession* session = Network.GetSession();
	if( session->CanTryJoin() )
	{
		// Only display games if we're in a state where we can try to join them
		unsigned count = session->NumGames();
		for (unsigned i=0; i<count; ++i)
		{
			const NetGameList::Item* item = session->GetGame(i);
			// copy to non-volatile list
			m_list.push_back( *item );
		}
	}

	// Todo: is there are cleaner Size changed message?
	int newSize = m_list.size();
	if (newSize > oldSize)
	{
		XuiListInsertItems( m_hObj, 0, 1 );
	}
	else if (newSize < oldSize)
	{
		XuiListDeleteItems( m_hObj, 0, 1 );
	}

	// Are there any games to select?
	if (m_list.size() > 0)
	{
		// Has selected item been lost?
		int cur = XuiListGetCurSel( m_hObj, NULL );
		if (cur == -1)
		{
			// Select last item in list
			// ex. system-link game is hosted then goes away causing list to shrink
			int last = m_list.size()-1;
			XuiListSetCurSel( m_hObj, last );
		}
	}
}

//-----------------------------------------------------------------------------

HRESULT XuiChooseGame::GameList::OnGetSourceDataText(XUIMessageGetSourceText *pGetSourceTextData, BOOL& bHandled)
{
    if( 0 == pGetSourceTextData->iData )
	{
		//UpdateList();
		unsigned index = (unsigned)pGetSourceTextData->iItem;
		if (index < m_list.size())
		{
			const NetGameList::Item& item = m_list[index];
			pGetSourceTextData->szText = item.GetName();
			bHandled = TRUE;
		}
    }
	return S_OK;
}

HRESULT XuiChooseGame::GameList::OnGetItemCountAll(XUIMessageGetItemCount *pGetItemCountData, BOOL& bHandled)
{
	UpdateList();
	pGetItemCountData->cItems = m_list.size();
	bHandled = TRUE;
	return S_OK;
}

void XuiChooseGame::GameList::OnUpdate()
{
	UpdateList();
}

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

XuiChooseGame::XuiChooseGame()
:CustomXuiClass(L"ChooseGame", XUI_CLASS_SCENE)
{
	InitializeMembers();
	//m_customList = new GameList();
}


XuiChooseGame::~XuiChooseGame()
{
	// d'tor doesn't have anything to do
}

//-----------------------------------------------------------------------------

HRESULT XuiChooseGame::CreateInstance( HXUIOBJ hObj )
{
	if (m_menu != NULL)
	{
		ERROR("Singleton!");
		return E_INVALIDARG;
	}
	return S_OK;
}

//-----------------------------------------------------------------------------

bool XuiChooseGame::HandleInit( HXUIOBJ hObj )
{
	InitializeMembers();

	m_menu = hObj;

	XuiClass::ItemRef itemList[] =
	{
		{ &m_GameList,	"GameList" },
	};
	Xui.FindChildren(m_menu, itemList, countof(itemList));

	Xui.UpdateSource.Request( UpdateFunctor() );

	Network.JoinFailedEvent.Request( JoinFailedFunctor() );

	return false;	// keep passing Init event to anyone else who cares
}

void XuiChooseGame::HandleDestroy( HXUIOBJ hObj )
{
	Xui.UpdateSource.Cancel( UpdateFunctor() );

	Network.JoinFailedEvent.Cancel( JoinFailedFunctor() );

	NetSession* session = Network.GetSession();
	if (session->IsJoined())
	{
		session->StopSearch();
	}
	else // back button -> SystemLink menu
	{
		session->RequestDestroySession(); // stop searching and reset session
	}

	InitializeMembers();
}

//-----------------------------------------------------------------------------

void XuiChooseGame::OnUpdate()
{
	NetSession* session = Network.GetSession();
	if (session->IsJoined())
	{
		// Todo: joined vs. failed?
		//HXUIOBJ back = XuiSceneGetBackScene( m_menu );
		//XuiSceneNavigateBack( m_menu, back, XUSER_INDEX_ANY );
		XuiDestroyObject( m_menu );
	}
	if (session->IsJoining())
	{
		XuiElementEnableInput(m_menu, false);
	}
	else
	{
		if (!XuiElementInputEnabled(m_menu))
		{
			XuiElementEnableInput(m_menu, true);
			//XuiElementSetFocus(m_menu);
		}
	}
}

//-----------------------------------------------------------------------------

bool XuiChooseGame::HandlePress( HXUIOBJ obj, BYTE controller_index )
{
	bool press_handled = false;
	if( obj == m_GameList )
	{
		int selected = XuiListGetCurSel( m_GameList, NULL );

		GameList* list = GetListPointer();
		if (list != NULL)
		{
			if( Network.GetSession()->CanTryJoin() )
			{
				Network.GetSession()->TryJoin( list->Get(selected) );
			}
		}
#if 0
		// Todo: don't navigate until result?
		HXUIOBJ back = XuiSceneGetBackScene( m_menu );
		XuiSceneNavigateBack( m_menu, back, XUSER_INDEX_ANY );
#endif
		press_handled = true;
	}

	return press_handled;
}

//-----------------------------------------------------------------------------

void XuiChooseGame::OnJoinFailed()
{
	// Todo: message saying...
	//      "The game is full."
	//      "This game only has 1 opening and you have 2-players signed in."
	DisplayAlertDialog(
		XUSER_INDEX_ANY,
		NULL,
		AlertDialogStyle::OK,
		IDS_ALERT_JOIN_FAILED_DIALOG_MESSAGE, // Todo: custom message that game is probably full?
		IDS_ALERT_JOIN_FAILED_DIALOG_TITLE);
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void XuiChooseGame::InitializeMembers()
{
	m_menu = NULL;
}

//=============================================================================
// Statis functions
//=============================================================================

void XuiChooseGame::RegisterControls()
{
	HRESULT hr = GameList::Register();
	assert(hr == S_OK);
}
