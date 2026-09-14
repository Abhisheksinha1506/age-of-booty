#pragma once

#include "Xui\CustomXuiDialog.h"


//-----------------------------------------------------------------------------

class XuiFlipBook : public CustomXuiDialog
{
	DEFINE_CLASS_ID( XuiFlipBook );
	
public: // Public member functions --------------------------------------------

	XuiFlipBook();
	virtual ~XuiFlipBook();

	// Navigate back to main menu
	void BackToMenu();

protected: // Protected member functions --------------------------------------

	virtual bool HandleInit( HXUIOBJ hObj, void* data );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );
	virtual bool HandleSetFocus( HXUIOBJ hObj );

private: // Private member functions ------------------------------------------

	void InitializeMembers();

	// Tests to see if the player who brought this up has signed out
	void __fastcall Update();

	void Return( BYTE controller_index, XuiDialogReturnStruct::XuiDialogResultEnum retval );

private: // Private member variables ------------------------------------------

	HXUIOBJ m_menu;

	XuiStateObject m_LShoulderButton;
	XuiStateObject m_RShoulderButton;
	XuiStateObject m_GuidePages;
	XuiStateObject m_BackButton;

	HXUIOBJ m_lastButtonFocused;

	BYTE m_userIndex; // controller index
	BaseFunctor1<BYTE> m_callback; // callback function
};
