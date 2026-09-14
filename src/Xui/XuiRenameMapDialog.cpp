#include "stdafx.h"
#include "XuiRenameMapDialog.h"

XuiRenameMapDialog::XuiRenameMapDialog()
: CustomXuiDialog( L"XuiMapNameConflict", XUI_CLASS_SCENE )
{

}

XuiRenameMapDialog::~XuiRenameMapDialog()
{
	//nothing for d'tor
}

bool XuiRenameMapDialog::HandleInit(HXUIOBJ hObj, void *data)
{
	m_root = hObj;

	XuiClass::ItemRef items[] =
	{
		{ &m_backButton, "backButton" },
		{ &m_captureAButton, "captureAButton" },
	};

	Xui.FindChildren( m_root, items, countof(items) );
	GetInputData( data );

	Xui.LockInput( XUSER_INDEX_ANY, hObj );

	return false;
}

void XuiRenameMapDialog::HandleDestroy(HXUIOBJ hObj)
{
	Xui.UnlockInput( XUSER_INDEX_ANY, hObj );

	SendReturnData();
}

bool XuiRenameMapDialog::HandlePress(HXUIOBJ hObj, BYTE controller_index)
{
	bool bHandled = false;
	if( hObj == m_backButton )
	{
		m_retValue.m_resultEnum = m_retValue.DIALOG_RESULT_CANCEL;
		bHandled = true;
	}
	else if( hObj == m_captureAButton )
	{
		m_retValue.m_resultEnum = m_retValue.DIALOG_RESULT_OK;
		bHandled = true;
	}
	
	m_retValue.m_userIndex= controller_index;

	if( bHandled )
	{
		HXUIOBJ backScene = XuiSceneGetBackScene( m_root );
		XuiSceneNavigateBack( m_root, backScene, controller_index );
	}

	return bHandled;
}