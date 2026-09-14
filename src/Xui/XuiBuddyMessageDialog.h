#pragma once

//

#include "CustomXuiDialog.h"

//

class BuddyMessageDialog : public CustomXuiDialog
{
	DEFINE_CLASS_ID( BuddyMessageDialog );

public:

	BuddyMessageDialog();
	virtual ~BuddyMessageDialog();

	// Navigate back
	void BackToMenu();

	void __fastcall OnTimerCallback( void );

protected: // Protected member functions --------------------------------------

	virtual bool HandleInit( HXUIOBJ hObj, void* data );
	virtual void HandleDestroy( HXUIOBJ hObj );

	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );


private: // Private member functions ------------------------------------------

	void InitializeMembers();
	
	void Return( BYTE controller_index, XuiDialogReturnStruct::XuiDialogResultEnum retval );

private: // Private member variables ------------------------------------------

	HXUIOBJ m_menu;
	XuiStateObject m_MessageEdit;
	XuiStateObject m_SendButton;
	XuiStateObject m_CancelButton;

	BYTE m_userIndex; // controller index
	BaseFunctor1<BYTE> m_callback; // callback function
};


//