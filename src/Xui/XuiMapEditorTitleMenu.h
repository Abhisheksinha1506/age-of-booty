#pragma once

#include "CustomXuiClass.h"

class XuiMapEditorTitleMenu : public CustomXuiClass
{
public:
	XuiMapEditorTitleMenu();
	virtual ~XuiMapEditorTitleMenu();

	virtual bool HandleInit(HXUIOBJ hObj);
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );
	virtual void HandleDestroy( HXUIOBJ hObj );


protected:
	XuiStateObject m_root;
	XuiStateObject m_loadMapButton;
	XuiStateObject m_newMapButton;
	XuiStateObject m_backButton;
};