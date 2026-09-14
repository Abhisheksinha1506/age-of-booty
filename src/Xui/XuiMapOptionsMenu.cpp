#include "stdafx.h"
#include "XuiMapOptionsMenu.h"

#include "XuiMapList.h"
#include "XuiDeleteMapConfirmation.h"

XuiMapOptionsMenu::XuiMapOptionsMenu()
:CustomXuiClass( L"XuiMapOptionsMenu", XUI_CLASS_SCENE )
{

}

XuiMapOptionsMenu::~XuiMapOptionsMenu()
{

}

///////////////////////////////////////////////////////////////////////////////
bool XuiMapOptionsMenu::HandleInit( HXUIOBJ hObj, void* data )
{
	XuiClass::ItemRef items[] =
	{
		{ &m_renameMapButton, "renameMapButton" },
		{ &m_deleteMapButton, "deleteMapButton" },
		{ &m_backButton, "backButton" },
	};

	m_root = hObj;
	Xui.FindChildren( m_root, items, countof(items) );

	if( data )
	{
		m_data = *(static_cast<XuiMapOptionsMenuData*>(data));
	}

	return false;
}

bool XuiMapOptionsMenu::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	bool bHandled = false;
	bool bNavBack = false;

	if( hObj == m_renameMapButton )
	{
		XuiChooseMap *instance = XuiChooseMap::instance;
		if( instance )
		{
			const MapInfo *mapInfo = MapManager.FindMap( m_data.map );
			if( mapInfo )
			{
				bool bIgnoreCensor = false;
				bool  bLaunchKeyboard = true;
				instance->RenameUserMap( m_data.map, mapInfo->GetName(), bIgnoreCensor, bLaunchKeyboard );
			}
		}
		else
		{
			ERROR("Attempting to rename a user map, XuiChooseMap instance invalid?\n");
		}

		bHandled = true;
		bNavBack = true;
	}
	else if( hObj == m_deleteMapButton )
	{
		if( m_data.map.IsValid() )
		{
			XuiDeleteMapConfirmationData data;
			data.map = m_data.map;
			HXUIOBJ confirm = Xui.SceneCreate( "DeleteMapConfirmation.xur", PlayerId::Invalid, &data );
			if( confirm )
			{
				bool bStayVisible = true;
				XuiSceneNavigateForward( m_root, bStayVisible, confirm, controller_index );
			}
			bHandled = true;
			bNavBack = false;
		}
	}
	else if( hObj == m_backButton )
	{
		bHandled = true;
		bNavBack = true;
	}

	if( bNavBack )
	{
		if( m_root )
		{
			HXUIOBJ backScene = XuiSceneGetBackScene(m_root);
			if( backScene )
			{
				XuiSceneNavigateBack( m_root, backScene, controller_index ); 
			}
			else
			{
				ERROR( "Could not find back scene.\n");
				XuiDestroyObject( m_root );
				m_root = NULL;
			}
		}
		else
		{
			ERROR( "Could not find root.\n");
		}
	}

	return bHandled;
}