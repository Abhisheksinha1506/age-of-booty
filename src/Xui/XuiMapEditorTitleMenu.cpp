#include "stdafx.h"
#include "XuiMapEditorTitleMenu.h"

#include "Modes\MapEditorMode.h"
#include "XuiMapList.h"
#include "XuiDescriptionScene.h"

XuiMapEditorTitleMenu::XuiMapEditorTitleMenu() : CustomXuiClass( L"MapEditorTitleMenu", XUI_CLASS_SCENE )
{
}

XuiMapEditorTitleMenu::~XuiMapEditorTitleMenu()
{
}

bool XuiMapEditorTitleMenu::HandleInit( HXUIOBJ hObj )
{
	XuiObjectDescriptionMap* descriptions = NULL;

	HXUIOBJ descObject = Xui.FindChild( hObj, L"description" );
	XuiDescription* desc = XuiDescription::FromObject( descObject );
	if (desc != NULL)
	{
		// Associate descriptions for our buttons with this control
		descriptions = desc->GetDescriptions();
	}

	XuiClass::ItemRef items[] =
	{
		{ &m_loadMapButton, "LoadMapButton", IDS_MenuItemDescriptionLoadMap },
		{ &m_newMapButton, "NewMapButton", IDS_MenuItemDescriptionNewMap },
		{ &m_backButton, "backButton", INVALID_STRING_ID },
	};

	m_root = hObj;
	Xui.FindChildren(m_root, items, countof(items), descriptions);
	return false;
}

bool XuiMapEditorTitleMenu::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	bool bHandled = false;
	if( hObj == m_backButton )
	{
		HXUIOBJ back = XuiSceneGetBackScene( m_root );
		if( back )
		{
			XuiSceneNavigateBack( m_root, back, XUSER_INDEX_ANY );
		}
		else
		{
			XuiDestroyObject( m_root );
		}
		bHandled = true;
	}
	else if( hObj == m_newMapButton )
	{
		MapEditorMode::SetUserIndex( controller_index, false ); 
		Global.ChangeGameMode( MapEditorMode::StaticClassId() );
	}
	else if( hObj == m_loadMapButton )
	{
		MapEditorMode::SetUserIndex( controller_index, true ); 
		Global.ChangeGameMode( MapEditorMode::StaticClassId() );
	}

	return bHandled;
}

void XuiMapEditorTitleMenu::HandleDestroy(HXUIOBJ hObj)
{
	m_root = NULL;
}