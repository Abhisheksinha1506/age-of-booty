#pragma once

#include "CustomXuiClass.h"

//-----------------------------------------------------------------------------

class XuiXboxLive : public CustomXuiClass
{
public: // Public member functions --------------------------------------------

	XuiXboxLive();
	virtual ~XuiXboxLive();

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

	XuiStateObject m_OfficialMatchButton;
	XuiStateObject m_PrivateMatchButton;
	//XuiStateObject m_HostLiveGameButton;
	//XuiStateObject m_FindLiveGameButton;
	XuiStateObject m_BackButton;

	XuiStateObject m_DescriptionText;
};
