#include "stdafx.h"
#include "XuiMapSize.h"
#include "World\MapTile.h"
#include "Modes\MapEditorMode.h"

HXUIOBJ XuiMapSize::m_XuiMapSize = NULL;

XuiMapSize::XuiMapSize() : CustomXuiClass(L"XuiMapSize", XUI_CLASS_SCENE)
{
}

XuiMapSize::~XuiMapSize()
{
}

HRESULT XuiMapSize::CreateInstance( HXUIOBJ hObj )
{
	// It's expected that there's only one instance
	// of this class in existence at any given time
	if( MapEditorMode::Instance == NULL )
	{
		ERROR("XuiMapSize cannot exist without a MapEditorMode instance.\n");
		return E_FAIL;
	}
	
	if (m_XuiMapSize != NULL)
	{
		return E_FAIL; // singleton!
	}

	InitializeMembers();
	return S_OK;
}

bool XuiMapSize::HandleInit( HXUIOBJ hObj )
{
	m_XuiMapSize = hObj;
	XuiClass::ItemRef itemList[] =
	{
		{ &m_mapWidth, "mapWidth" },
		{ &m_mapHeight, "mapHeight" },
		{ &m_backButton, "backButton" },
	};

	Xui.FindChildren( m_XuiMapSize, itemList, countof(itemList), NULL);
	GetValues();
	MapEditorMode::Instance->ActivateMenu();
	XuiSliderSetRange( m_mapWidth, MapTileGrid::MinWidth, MapTileGrid::MaxWidth );
	XuiSliderSetRange( m_mapHeight, MapTileGrid::MinHeight, MapTileGrid::MaxHeight );

	HRESULT sync = XuiElementSyncVisual( m_mapWidth );
	sync = XuiElementSyncVisual( m_mapHeight );

	return false;
}

void XuiMapSize::HandleDestroy( HXUIOBJ hObj )
{
	//DeviceChangeEvents.Cancel( OnDeviceChangeFunctor() );

	InitializeMembers();
	SetValues();
	MapEditorMode::Instance->DeactivateMenu();
}

bool XuiMapSize::HandleValueChanged(HXUIOBJ hObj, int value )
{
	SetValues();
	return true;
}

void XuiMapSize::GetValues()
{
	Point mapSize = MapEditorMode::Instance->GetNewMapSize();
	m_mapWidth.SetValue( mapSize.X );
	m_mapHeight.SetValue( mapSize.Y );
}

void XuiMapSize::SetValues()
{
	if( m_XuiMapSize != NULL )
	{
		int width = m_mapWidth.GetValue();
		int height = m_mapHeight.GetValue();
		MapEditorMode::Instance->SetMapSize( Point(width,height) );
	}
}

void XuiMapSize::InitializeMembers()
{
	m_XuiMapSize = NULL;
	GetValues();
}

bool XuiMapSize::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	if( hObj == m_backButton )
	{
			XuiDestroyObject( m_XuiMapSize );
	}

	return false;
}

// STATIC FUNCTION
void XuiMapSize::Close()
{
	if (m_XuiMapSize != NULL)
	{
		// NavigateBack()
		HXUIOBJ back = XuiSceneGetBackScene( m_XuiMapSize );
		XuiSceneNavigateBack( m_XuiMapSize, back, XUSER_INDEX_ANY );
	}
}
