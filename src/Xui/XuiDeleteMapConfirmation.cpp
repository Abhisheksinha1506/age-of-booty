#include "stdafx.h"
#include "XuiDeleteMapConfirmation.h"

#include "XuiMapList.h"

XuiDeleteMapConfirmation::XuiDeleteMapConfirmation()
: CustomXuiClass( L"XuiDeleteMapConfirmation", XUI_CLASS_SCENE )
{
	
}

XuiDeleteMapConfirmation::~XuiDeleteMapConfirmation()
{

}

bool XuiDeleteMapConfirmation::HandleInit(HXUIOBJ hObj, void *data)
{
	m_root = hObj;
	XuiClass::ItemRef items[] =
	{
		{ &m_cancelDeleteMapButton, "cancelDeleteMapButton" },
		{ &m_confirmDeleteMapButton, "confirmDeleteMapButton" },
		{ &m_backButton, "backButton" },
	};

	Xui.FindChildren( m_root, items, countof(items) );

	if( data )
	{
		m_data = *(static_cast<XuiDeleteMapConfirmationData*>(data));
	}

	return false;
}

bool XuiDeleteMapConfirmation::HandlePress(HXUIOBJ hObj, BYTE controller_index)
{
	bool bHandled = false;
	if( hObj == m_backButton )
	{
		bHandled = true;
		HXUIOBJ backScene = XuiSceneGetBackScene( m_root );
		XuiSceneNavigateBack( m_root, backScene, controller_index );
	}
	else if( hObj == m_cancelDeleteMapButton )
	{
		bHandled = true;
		HXUIOBJ backScene = XuiSceneGetBackScene( m_root );
		XuiSceneNavigateBack( m_root, backScene, controller_index );
	}
	else if( hObj == m_confirmDeleteMapButton )
	{
		XuiChooseMap::instance->DeleteMap( m_data.map, controller_index );
		
		//navigate back twice, to skip the MapOptionsMenu
		HXUIOBJ backScene = XuiSceneGetBackScene( m_root );
		backScene = XuiSceneGetBackScene( backScene );

		XuiSceneNavigateBack( m_root, backScene, controller_index );
		bHandled = true;
	}

	return bHandled;
}