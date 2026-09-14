#pragma once

#include "CustomXuiClass.h"
#include "XuiMiniStats.h"

class XuiMapEditorHud : public CustomXuiClass
{
public:
	enum DisplayItems 
	{ 
		DISP_NONE = 0, 
		DISP_ABUTTON = 1, 
		DISP_BBUTTON = 2, 
		DISP_XBUTTON = 4, 
		DISP_YBUTTON = 8, 
		DISP_ROTATE = 16,
		DISP_SAVEBUTTON = 32,
	};

public:

	XuiMapEditorHud();
	virtual ~XuiMapEditorHud();

	static XuiMapEditorHud *Instance;

	virtual HRESULT CreateInstance( HXUIOBJ obj );
	virtual bool HandleInit( HXUIOBJ obj );
	virtual void HandleDestroy( HXUIOBJ hObj );

	void Update(unsigned int displayFlags, Camera3d* camera );

	void ShowDebugText( const WCHAR *text );

	MiniStatsManager* GetMiniStats()
	{
		return &m_miniStats;
	}

private:
	void InitializeMembers();
	void SetButton(DisplayItems btn, bool value);
	
	void UpdateMapName();
	void UpdateCursorPosition();
	void UpdateButtonLegend( unsigned displayFlags );
	void UpdateTileSelector();

protected:
	HXUIOBJ m_hud;
	XuiStateObject m_mapNameText;

	XuiStateObject m_coordinatePanel;	// Coordinates (X,Y)
	XuiStateObject m_locationText;		// X,Y text inside coordinate panel

	XuiImage m_contextAButton;
	XuiImage m_contextBButton;
	XuiImage m_contextYButton;
	XuiImage m_contextXButton;
	XuiImage m_rotateLeftButtonImage;
	XuiImage m_rotateRightButtonImage;
	
	XuiStateObject m_contextAButtonText;
	XuiStateObject m_contextBButtonText;
	XuiStateObject m_contextYButtonText;
	XuiStateObject m_contextXButtonText;
	XuiStateObject m_rotateText;
	XuiStateObject m_tileDescriptionText;

	XuiStateObject m_prevTileImage;
	XuiStateObject m_selTileImage;
	XuiStateObject m_nextTileImage;

	// Used for displaying debug info
	XuiStateObject m_debugPanel;
	XuiStateObject m_debugText;

	MiniStatsManager m_miniStats;

private:
	unsigned int m_lastDispItems;
	CrcValue m_tileDesc;
};