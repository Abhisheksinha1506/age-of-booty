#pragma once
#include "CustomXuiClass.h"

struct XuiDeleteMapConfirmationData
{
	MapReference map; //the current selected MapId
};

class XuiDeleteMapConfirmation : public CustomXuiClass
{
public:
	XuiDeleteMapConfirmation();
	virtual ~XuiDeleteMapConfirmation();

	virtual bool HandleInit( HXUIOBJ hObj, void* data );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

private:
	HXUIOBJ m_root;

	XuiStateObject m_cancelDeleteMapButton;
	XuiStateObject m_confirmDeleteMapButton;
	XuiStateObject m_backButton;

	XuiDeleteMapConfirmationData m_data;
};