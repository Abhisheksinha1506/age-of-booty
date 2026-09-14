#pragma once

//This is a CustomXuiDialog - It must be launched with Xui.DisplayDialog not Xui.SceneCreate

#include "CustomXuiDialog.h"

class XuiRenameMapDialog : public CustomXuiDialog
{
	DEFINE_CLASS_ID( XuiRenameMapDialog );
public:
	XuiRenameMapDialog();
	~XuiRenameMapDialog();

	virtual bool HandleInit( HXUIOBJ hObj, void* data );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress(HXUIOBJ hObj, BYTE controller_index );

private:
	HXUIOBJ m_root;

	XuiStateObject m_backButton;
	XuiStateObject m_captureAButton;
};