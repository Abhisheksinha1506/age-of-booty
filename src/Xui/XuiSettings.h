#pragma once

#include "CustomXuiClass.h"

//-----------------------------------------------------------------------------

class XuiSettings : public CustomXuiClass
{
public: // Public member functions --------------------------------------------

	XuiSettings();
	virtual ~XuiSettings();

protected: // Protected member functions --------------------------------------

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );
	virtual bool HandleSetFocus( HXUIOBJ hObj );
	virtual bool HandleLoseFocus( HXUIOBJ hObj );
	virtual bool OnSetFocus(XUIMessageSetFocus* msg);

private: // Private member functions ------------------------------------------

	void InitializeMembers();
	void MapEditorAgreement(XuiDialogReturnStruct &returnData);
	void __fastcall GameDisplay(XuiDialogReturnStruct &returnData);
	void __fastcall DefaultDevice(XuiDialogReturnStruct &returnData);

private: // Private member variables ------------------------------------------

	HXUIOBJ m_menu;

	XuiStateObject m_GameDisplay;
	XuiStateObject m_GameVolume;
	XuiStateObject m_DefaultDevice;

	XuiStateObject m_DescriptionText;

	HXUIOBJ m_lastFocusedItem;
};
