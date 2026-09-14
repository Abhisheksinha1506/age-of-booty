#pragma once

#include "CustomXuiClass.h"

//-----------------------------------------------------------------------------

class XuiSystemLink : public CustomXuiClass
{
public: // Public member functions --------------------------------------------

	XuiSystemLink();
	virtual ~XuiSystemLink();

	void Update();

protected: // Protected member functions --------------------------------------

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );
	virtual bool HandleSetFocus( HXUIOBJ hObj );
	virtual bool HandleLoseFocus( HXUIOBJ hObj );

private: // Private member functions ------------------------------------------

	void InitializeMembers();
	void NavigateBack();

private: // Private member variables ------------------------------------------

	HXUIOBJ m_menu;

	XuiStateObject m_FindSysLinkButton;
	XuiStateObject m_CreateSysLinkButton;

	XuiStateObject m_DescriptionText;
};
