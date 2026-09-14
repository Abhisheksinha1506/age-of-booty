#pragma once

#include "Xui\CustomXuiDialog.h"

#define kSignInDialogResourceName			"NotSignedIn.xur"

//-----------------------------------------------------------------------------

class NotSignedIn : public CustomXuiDialog
{
	DEFINE_CLASS_ID( NotSignedIn );
	
public: // Public member functions --------------------------------------------

	NotSignedIn();
	virtual ~NotSignedIn();

	// Navigate back to main menu
	void BackToMenu();

	void __fastcall OnTimerCallback( void );

protected: // Protected member functions --------------------------------------

	virtual bool HandleInit( HXUIOBJ hObj, void* data );
	virtual void HandleDestroy( HXUIOBJ hObj );

	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

	void __fastcall OnSystemUI(void* event_data);

private: // Private member functions ------------------------------------------

	void InitializeMembers();
	
	void Return( BYTE controller_index, XuiDialogReturnStruct::XuiDialogResultEnum retval );

private: // Private member variables ------------------------------------------

	HXUIOBJ m_menu;
	XuiStateObject m_SignInGamespyButton;
	XuiStateObject m_SignInLocalButton;
	XuiStateObject m_ExitButton;
	XuiStateObject m_BackButton;
	XuiStateObject m_NickNameEdit;
	XuiStateObject m_EmailEdit;
	XuiStateObject m_PasswordEdit;

	BYTE m_userIndex; // controller index
	BaseFunctor1<BYTE> m_callback; // callback function
};
