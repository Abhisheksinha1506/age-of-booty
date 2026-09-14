#include "stdafx.h"
#include "XuiMapEditorHud.h"
#include "Modes\MapEditorMode.h"
#include "UI\StringTable.h"

static const float SAVEICON_OFFSET = 10.0f;

XuiMapEditorHud *XuiMapEditorHud::Instance = NULL;

XuiMapEditorHud::XuiMapEditorHud() : CustomXuiClass( L"XuiMapEditorHud", XUI_CLASS_SCENE )
{
	InitializeMembers();
	Instance = this;
}

XuiMapEditorHud::~XuiMapEditorHud()
{
	Instance = NULL;
}

HRESULT XuiMapEditorHud::CreateInstance( HXUIOBJ obj )
{
	if( MapEditorMode::Instance == NULL )
	{
		ERROR( "XuiMapEditorHud cannot exist without a MapEditorMode instance.\n");
		return E_FAIL;
	}

	if( !Game.EditorMode )
	{
		ERROR(" XuiMapEditorHud cannot exist outside of MapEditorMode.\n");
		return E_FAIL;
	}

	InitializeMembers();
	return S_OK;

}

bool XuiMapEditorHud::HandleInit( HXUIOBJ obj )
{
	InitializeMembers();
	m_hud = obj;

	XuiClass::ItemRef itemList[] =
	{
		{ &m_mapNameText		, "mapNameText" },
		{ &m_coordinatePanel	, "cursorPositionPanel" },
		{ &m_locationText		, "locationText" },
		{ &m_contextAButton		, "contextAButton" },
		{ &m_contextBButton		, "contextBButton" },
		{ &m_contextYButton		, "contextYButton" },
		{ &m_contextXButton		, "contextXButton" },
		{ &m_contextAButtonText , "contextAButtonText" },
		{ &m_contextBButtonText , "contextBButtonText" },
		{ &m_contextYButtonText , "contextYButtonText" },
		{ &m_contextXButtonText , "contextXButtonText" },
		{ &m_rotateLeftButtonImage, "rotateLeftButtonImage" },
		{ &m_rotateRightButtonImage, "rotateRightButtonimage" },
		{ &m_rotateText			, "rotateText" },
		{ &m_tileDescriptionText, "tileDescriptionText" },
		{ &m_prevTileImage		, "tileImage1" },
		{ &m_selTileImage		, "tileImage2" },
		{ &m_nextTileImage		, "tileImage3" },
		{ &m_debugPanel			, "DebugPanel" },
		{ &m_debugText			, "DebugText" },
	};

	Xui.FindChildren( m_hud, itemList, countof(itemList));

	return false; // keep passing Init event to anyone else who cares
}

void XuiMapEditorHud::InitializeMembers()
{
	m_hud = NULL;
	m_mapNameText = NULL;

	m_lastDispItems = -1; // Invalid to force buttons to be reset

	m_contextAButton = NULL;
	m_contextBButton = NULL;
	m_contextYButton = NULL;
	m_contextXButton = NULL;
	m_rotateLeftButtonImage = NULL;
	m_rotateRightButtonImage = NULL;
	
	m_contextAButtonText = NULL;
	m_contextBButtonText = NULL;
	m_contextYButtonText = NULL;
	m_contextXButtonText = NULL;
	m_rotateText = NULL;

	m_tileDesc = CRC::Invalid;
}

void XuiMapEditorHud::HandleDestroy( HXUIOBJ hObj )
{
	InitializeMembers();
}

void XuiMapEditorHud::SetButton(DisplayItems btn, bool value)
{
	switch (btn)
	{
	case DISP_ABUTTON:
		m_contextAButton.SetVisible( value );
		m_contextAButtonText.SetVisible( value );
		break;
	case DISP_BBUTTON:
		m_contextBButton.SetVisible( value );
		m_contextBButtonText.SetVisible( value );
		break;
	case DISP_XBUTTON:
		m_contextXButton.SetVisible( value );
		m_contextXButtonText.SetVisible( value );
		break;
	case DISP_YBUTTON:
		m_contextYButton.SetVisible( value );
		m_contextYButtonText.SetVisible( value );
		break;
	case DISP_ROTATE:
		m_rotateLeftButtonImage.SetVisible( value );
		m_rotateRightButtonImage.SetVisible( value );
		m_rotateText.SetVisible( value );
		break;
	}
}

void XuiMapEditorHud::UpdateMapName()
{
	MapEditorMode *mode = MapEditorMode::Instance;
	const WCHAR *mapName = mode->GetMapName();
	m_mapNameText.SetText( mapName );
}

void XuiMapEditorHud::UpdateCursorPosition()
{
	// Coordinates are an advanced feature and so hidden until requested.
	// Only visible when right stick is held pressed-in like a button.
	BYTE userIndex = MapEditorMode::GetUserIndex();
	ATG::GAMEPAD *pad = ATG::Input::GetPad( userIndex );
	if (pad != NULL)
	{
		int button = ( pad->wLastButtons & XINPUT_GAMEPAD_RIGHT_THUMB );
		m_coordinatePanel.SetVisible( button!=0 );
	}

	MapEditorMode *mode = MapEditorMode::Instance;
	char cursorLoc[256];
	Point loc = mode->GetCursorHexPos();
	sprintf_s(cursorLoc, "%d, %d", loc.X, loc.Y );
	m_locationText.SetText( cursorLoc );
}

void XuiMapEditorHud::UpdateButtonLegend(unsigned int displayFlags)
{
	if( displayFlags != m_lastDispItems )
	{
		m_lastDispItems = displayFlags;	
		SetButton( DISP_ABUTTON, (displayFlags & DISP_ABUTTON) == DISP_ABUTTON );
		SetButton( DISP_BBUTTON, (displayFlags & DISP_BBUTTON) == DISP_BBUTTON );
		SetButton( DISP_XBUTTON, (displayFlags & DISP_XBUTTON) == DISP_XBUTTON );
		SetButton( DISP_YBUTTON, (displayFlags & DISP_YBUTTON) == DISP_YBUTTON );
		SetButton( DISP_ROTATE, (displayFlags & DISP_ROTATE) == DISP_ROTATE );
	}

}

void XuiMapEditorHud::UpdateTileSelector()
{
	MapEditorMode *mode = MapEditorMode::Instance;
	CrcValue newDesc = CRC::Invalid;
	Tile *selTile = mode->GetSelectedTile();
	Tile *prevTile = MapEditorMode::Instance->GetPrevTile( selTile );
	Tile *nextTile = MapEditorMode::Instance->GetNextTile( selTile );
 
	ASSERT( prevTile && nextTile && selTile );
	if( prevTile )
	{
		XuiImageElementSetImagePath( m_prevTileImage, prevTile->m_tileSelectorTexture );
	}

	if( selTile )
	{
		XuiImageElementSetImagePath( m_selTileImage, selTile->m_tileSelectorTexture );
		newDesc = selTile->m_editorDesc;
	}

	if( nextTile )
	{
		XuiImageElementSetImagePath( m_nextTileImage, nextTile->m_tileSelectorTexture );
	}

	if( newDesc != m_tileDesc )
	{
		const char *stringTag = CRC::Lookup( newDesc );
		const WCHAR *newText = StringTable::LookupId( stringTag );
		m_tileDesc = newDesc;
		if( newText == NULL )
		{
			newText = StringTable::GetInvalidString();
		}
		m_tileDescriptionText.SetText( newText );
	}
}

void XuiMapEditorHud::Update( unsigned int displayFlags, Camera3d* camera )
{
	MapEditorMode *mode = MapEditorMode::Instance;
	if( mode )
	{
		UpdateMapName();
		UpdateCursorPosition();
		UpdateButtonLegend( displayFlags );
		UpdateTileSelector();
		m_miniStats.RefreshDisplay( NULL, camera );
	}
}

void XuiMapEditorHud::ShowDebugText( const WCHAR *text )
{
	if ((m_debugText != NULL) && (m_debugPanel != NULL))
	{
		m_debugPanel.SetVisible( true );
		m_debugText.SetText( text );
	}
}
