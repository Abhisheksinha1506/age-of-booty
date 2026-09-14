#pragma once

#include "CustomXuiDialog.h"
#include "UI\Input.h"

#define kSignInDialogResourceName			"DialogSignIn.xur"

class XuiSignInDialog : public CustomXuiDialog
{
	DEFINE_CLASS_ID( XuiSignInDialog );
public: // Public member functions --------------------------------------------

	XuiSignInDialog();
	virtual ~XuiSignInDialog();

protected: // Protected member functions --------------------------------------

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj, void* data );
	virtual void HandleDestroy();
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

private: // Private member functions ------------------------------------------

	void InitializeMembers( );
	void __fastcall OnSystemUI(void* data);
	void Return( BYTE controller_index, XuiDialogReturnStruct::XuiDialogResultEnum retval );

private: // Private member variables ------------------------------------------
	HXUIOBJ m_rootObj;
	XuiStateObject m_SignInButton;
	XuiStateObject m_CancelButton;

	// Because this dialog is created by looking at raw input,
	// it instantly gets a button press that should be ignored
	float m_createTime;
};
