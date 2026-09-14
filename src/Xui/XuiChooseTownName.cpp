#include "stdafx.h"
#include "XuiChooseTownName.h"

#include "Modes\MapEditorMode.h"
#include "UI\StringTable.h"

extern const wchar_t* GetTownName( unsigned index );

XuiChooseTownName::TownNameList::TownNameList() : CustomXuiClass( L"XuiChooseMapList", XUI_CLASS_LIST )
{

}

XuiChooseTownName::TownNameList::~TownNameList()
{

}

void XuiChooseTownName::TownNameList::UpdateList()
{
}

bool XuiChooseTownName::TownNameList::HandleGetSourceText(int iItem, LPCWSTR *outText)
{
	MapEditorMode *mode = MapEditorMode::Instance;
	if( mode )
	{
		int tableId = mode->GetTownNames()->GetIdByIndex( iItem );
		(*outText) = GetTownName( tableId );
		return true;
	}

	return false;
}

bool XuiChooseTownName::TownNameList::HandleGetItemCount(XUI_ITEMCOUNT countType, int *outCount)
{
	if( countType == XUI_ITEMCOUNT_ALL )
	{
		MapEditorMode *mode = MapEditorMode::Instance;
		if( mode )
		{
			(*outCount) = mode->GetTownNames()->GetNumberOfAvailableNames();
			return true;
		}
	}

	return false;

}

//=============================================================================================
XuiChooseTownName::XuiChooseTownName() : CustomXuiClass( L"XuiChooseTownName", XUI_CLASS_SCENE )
{
	InitializeMembers();
	m_townNameList = new TownNameList();
}

XuiChooseTownName::~XuiChooseTownName()
{
	if( m_townNameList != NULL )
	{
		delete m_townNameList;
		m_townNameList = NULL;
	}
}

bool XuiChooseTownName::HandleInit( HXUIOBJ hObj, void* data )
{
	InitializeMembers();
	m_rootObj = hObj;

	XuiClass::ItemRef itemList[] =
	{ 
		{ &m_townNameListObj, "MapList" },
		{ &m_backButtonText, "BackText" },
	};

	Xui.FindChildren( m_rootObj, itemList, countof(itemList));

	int count;
	if ( m_townNameList->HandleGetItemCount( XUI_ITEMCOUNT_ALL, &count ) && m_townNameListObj )
	{
		XuiListInsertItems( m_townNameListObj, 0, count );
	}

	m_townNameList->UpdateList();

	if(data)
	{
		m_buildingFacet = (BuildingFacet*)data;
	}

	MapEditorMode::Instance->ActivateMenu();
	return false;
}

void XuiChooseTownName::HandleDestroy( HXUIOBJ hObj )
{
	MapEditorMode::Instance->DeactivateMenu();
	InitializeMembers();
}

//-----------------------------------------------------------------------------

void XuiChooseTownName::NavigateBack(BYTE userIndex)
{
	//BYTE user = MapEditorMode::GetUserIndex();
	HXUIOBJ back = XuiSceneGetBackScene(m_rootObj);
	assert(back != NULL);
	HRESULT hr = XuiSceneNavigateBack(m_rootObj, back, userIndex);
	if (hr != S_OK)
	{
		ERROR("Navigate failed?\n");
	}
}

//-----------------------------------------------------------------------------

bool XuiChooseTownName::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	//ToDo: Fix this so only certain buttons trigger.
	if( hObj == m_townNameListObj )
	{
		int selected = XuiListGetCurSel( hObj, NULL );
		AvailableTownNameList *nameList = MapEditorMode::Instance->GetTownNames();
		int nameId = nameList->GetIdByIndex( selected );
		if( nameId != -1 ) // invalid
		{
			int oldId = m_buildingFacet->GetNameId();
			m_buildingFacet->SetNameId( nameId );
			nameList->Remove(nameId);
			if( oldId >= 0) // valid?
				nameList->Add(oldId);
			// Close the dialog
			NavigateBack( controller_index );
			// Stop processing, otherwise app crashes because navigate destroys the panel.
			return true; // fully handled
		}
	}
	else if ( hObj == m_backButtonText )
	{
		NavigateBack( controller_index );
		return true;
	}

	return false;
}

void XuiChooseTownName::InitializeMembers()
{
	m_townNameListObj = NULL;
}