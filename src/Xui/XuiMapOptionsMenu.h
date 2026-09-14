#pragma once

#include "CustomXuiClass.h"

//The format for the data passed into XuiMapOptionsMenu as a void pointer.
//any data passed to XuiMapOptionsMenu will be cast as this struct
//ToDo: CustomXuiDialog?
struct XuiMapOptionsMenuData
{
	MapReference map; //the current selected MapId
};

class XuiMapOptionsMenu : public CustomXuiClass
{
public:
	XuiMapOptionsMenu();
	virtual ~XuiMapOptionsMenu();

	virtual bool HandleInit( HXUIOBJ hObj, void* data );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

private:
	HXUIOBJ m_root;

	XuiStateObject m_renameMapButton;
	XuiStateObject m_deleteMapButton;
	XuiStateObject m_backButton;

	XuiMapOptionsMenuData m_data;
};