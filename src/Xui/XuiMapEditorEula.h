#pragma once

#include "Xui\CustomXuiDialog.h"

#define kMapEditorEulaDialogResourceName			"MapEditorEula.xur"

//-----------------------------------------------------------------------------

class MapEditorEula : public CustomXuiDialog
{
	DEFINE_CLASS_ID( MapEditorEula );
	
public: // Public member functions --------------------------------------------

	MapEditorEula();
	virtual ~MapEditorEula();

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

	XuiStateObject m_AlwaysAgreeButton;
	XuiStateObject m_AgreeOneTimeButton;
	XuiStateObject m_Disagree;
	XuiStateObject m_LShoulderButton;
	XuiStateObject m_RShoulderButton;
	XuiStateObject m_EulaPages;
	XuiStateObject m_BackButton;

	HXUIOBJ m_lastButtonFocused;

	BYTE m_userIndex; // controller index
	BaseFunctor1<BYTE> m_callback; // callback function
};
