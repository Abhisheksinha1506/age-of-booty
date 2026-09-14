#pragma once

#include "CustomXuiClass.h"

//-----------------------------------------------------------------------------

class XuiNetworkMenu : public CustomXuiClass
{
public: // Public member functions --------------------------------------------

	XuiNetworkMenu();
	virtual ~XuiNetworkMenu();

	void Update();

protected: // Protected member functions --------------------------------------

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );
	virtual bool HandleSetFocus( HXUIOBJ hObj );
	virtual bool HandleLoseFocus( HXUIOBJ hObj );

	FunctorSignal<XuiNetworkMenu> SignInFunction()
	{
		return FunctorSignal<XuiNetworkMenu>(this, &XuiNetworkMenu::OnSignInChanged );
	}

	void __fastcall OnSignInChanged( BaseSignal *data );

private: // Private member functions ------------------------------------------

	void InitializeMembers();
	void NavigateBack();

private: // Private member variables ------------------------------------------

	HXUIOBJ m_menu;

	XuiStateObject m_XboxLiveButton;
	XuiStateObject m_SystemLinkButton;
	XuiStateObject m_LocalButton;

	XuiStateObject m_BackButton;

	XuiStateObject m_DescriptionText;
};
