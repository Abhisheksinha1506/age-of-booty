//-----------------------------------------------------------------------------
// Implements game selection for SystemLink
//
// ChooseMap.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "CustomXuiDialog.h"
#include "XuiBuddyList.h"
#include "Network\NetSession.h"
#include "Modes\LobbyMode.h"

//=============================================================================
// XuiBuddyDialog::BuddyList
//=============================================================================
XuiBuddyDialog::BuddyList::BuddyList() //: CustomXuiClass(L"BuddyList", XUI_CLASS_LIST) 
{
}

//=============================================================================
XuiBuddyDialog::BuddyList::~BuddyList() 
{
}

//=============================================================================

HRESULT XuiBuddyDialog::BuddyList::OnInit(XUIMessageInit *pInitData, BOOL& bHandled)
{
	SetInstance();
	UpdateList();
	Xui.UpdateSource.Request( UpdateFunctor() );
	return S_OK;
}

HRESULT XuiBuddyDialog::BuddyList::OnDestroy()
{
	Xui.UpdateSource.Cancel( UpdateFunctor() );
	return S_OK;
}

//-----------------------------------------------------------------------------

void XuiBuddyDialog::BuddyList::UpdateList()
{
	int oldSize = m_list.size();

	// Todo: preserve order of persistent items?
	m_list.clear();
	m_listText.clear();

	NetworkClass::GamespyBuddyList::const_iterator it = Network.mGamespyBuddies.begin();
	for ( ; it != Network.mGamespyBuddies.end(); ++it )
	{
		const NetworkClass::GamespyBuddyInfo & bi = *it;

		m_list.push_back( bi );

		std::wstring listText( bi.mNickname );
		listText += L" (";
		listText += bi.mName;
		listText += L") ";
		listText += bi.mStatus;

	// in Comrade beta, location string is an ugly URL, not user-friendly
		//listText += L" ";
		//listText += bi.mLocation;

		m_listText.push_back( listText );
	}

	// Todo: is there are cleaner Size changed message?
	int newSize = m_list.size();
	if (newSize > oldSize)
	{
		XuiListInsertItems( m_hObj, 0, newSize-oldSize );
	}
	else if (newSize < oldSize)
	{
		XuiListDeleteItems( m_hObj, 0, oldSize-newSize );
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

HRESULT XuiBuddyDialog::BuddyList::OnGetSourceDataText(XUIMessageGetSourceText *pGetSourceTextData, BOOL& bHandled)
{
    if( 0 == pGetSourceTextData->iData )
	{
		//UpdateList();
		unsigned index = (unsigned)pGetSourceTextData->iItem;
		if (index < m_list.size())
		{
			const std::wstring & text = m_listText[index];
			pGetSourceTextData->szText = text.c_str();
			bHandled = TRUE;
		}
    }
	return S_OK;
}

HRESULT XuiBuddyDialog::BuddyList::OnGetItemCountAll(XUIMessageGetItemCount *pGetItemCountData, BOOL& bHandled)
{
	UpdateList();
	pGetItemCountData->cItems = m_list.size();
	bHandled = TRUE;
	return S_OK;
}

void XuiBuddyDialog::BuddyList::OnUpdate()
{
	UpdateList();
}

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

XuiBuddyDialog::XuiBuddyDialog()
:CustomXuiClass(L"BuddyDialog", XUI_CLASS_SCENE)
{
	InitializeMembers();
	//m_customList = new BuddyList();
}


XuiBuddyDialog::~XuiBuddyDialog()
{
	// d'tor doesn't have anything to do
}

//-----------------------------------------------------------------------------

HRESULT XuiBuddyDialog::CreateInstance( HXUIOBJ hObj )
{
	if (m_menu != NULL)
	{
		ERROR("Singleton!");
		return E_INVALIDARG;
	}
	return S_OK;
}

//-----------------------------------------------------------------------------

bool XuiBuddyDialog::HandleInit( HXUIOBJ hObj )
{
	InitializeMembers();

	m_menu = hObj;

	XuiClass::ItemRef itemList[] =
	{
		{ &m_BuddyList,	"BuddyList" },
	};
	Xui.FindChildren(m_menu, itemList, countof(itemList));

	Xui.UpdateSource.Request( UpdateFunctor() );

	return false;	// keep passing Init event to anyone else who cares
}

void XuiBuddyDialog::HandleDestroy( HXUIOBJ hObj )
{
	Xui.UpdateSource.Cancel( UpdateFunctor() );

	InitializeMembers();
}

//-----------------------------------------------------------------------------

void XuiBuddyDialog::OnUpdate()
{
}

//-----------------------------------------------------------------------------

bool XuiBuddyDialog::HandlePress( HXUIOBJ obj, BYTE controller_index )
{
	bool press_handled = false;
	if( obj == m_BuddyList )
	{
		int selected = XuiListGetCurSel( m_BuddyList, NULL );
/* XXX disable messaging...
		BuddyList* list = GetListPointer();
		if (list != NULL)
		{				
			m_SelectedBuddyNickname = list->m_list[selected].mNickname;

			XuiDialogInputStruct input;
			input.m_callback = Functor1<XuiBuddyDialog,XuiDialogReturnStruct&>(this,&XuiBuddyDialog::HandleMessageDialog);

			Xui.DisplayDialog( "BuddyMessageDialog.xur", PlayerId::Invalid, &input, m_menu, 0 );
		}

		press_handled = true;
*/
	}

	return press_handled;
}

//

void XuiBuddyDialog::HandleMessageDialog( XuiDialogReturnStruct &result )
{
	if ( result.IsOkay() && !result.m_stringData.empty() )
	{
		Network.GamespySendBuddyMessage( m_SelectedBuddyNickname, result.m_stringData );
	}
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void XuiBuddyDialog::InitializeMembers()
{
	m_menu = NULL;
}

//=============================================================================
// Statis functions
//=============================================================================

void XuiBuddyDialog::RegisterControls()
{
	HRESULT hr = BuddyList::Register();
	assert(hr == S_OK);
}

//

