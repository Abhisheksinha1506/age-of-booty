#pragma once

#include "CustomXuiClass.h"

class XuiInMapEditorMenu : public CustomXuiClass
{
public:
	XuiInMapEditorMenu( );
	virtual ~XuiInMapEditorMenu() ;

	virtual HRESULT CreateInstance( HXUIOBJ obj );
	virtual bool HandleInit( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );
	virtual void HandleDestroy( HXUIOBJ hObj );

private:
	void InitializeMembers( );

protected:
	HXUIOBJ m_root;

	XuiStateObject m_saveMapButton;
	XuiStateObject m_saveMapAsButton;
	XuiStateObject m_loadMapButton;
	XuiStateObject m_mainMenuButton;
	XuiStateObject m_backButton;
	XuiStateObject m_resizeMapButton;
	XuiStateObject m_deviceSelectButton;
};
