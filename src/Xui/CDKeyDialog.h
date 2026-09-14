#pragma once

#include "XUI\CustomXuiDialog.h"

//

class CDKeyDialog : public CustomXuiDialog
{
	DEFINE_CLASS_ID(CDKeyDialog);

public:

	CDKeyDialog();
	~CDKeyDialog();

protected:

	void __fastcall OnTimerCallback( void );

	virtual bool HandleInit( HXUIOBJ hObj, void* data );
	virtual void HandleDestroy( HXUIOBJ hObj );

	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

	void InitializeMembers();

	void Return( BYTE controller_index, XuiDialogReturnStruct::XuiDialogResultEnum retval );

	HXUIOBJ m_menu;

	XuiStateObject m_keyEdit;
	XuiStateObject m_exitButton;
};