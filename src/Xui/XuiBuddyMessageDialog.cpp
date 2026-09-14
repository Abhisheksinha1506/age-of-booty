//

#include "stdafx.h"
#include "XuiBuddyMessageDialog.h"

//

BuddyMessageDialog::BuddyMessageDialog() : CustomXuiDialog(L"BuddyMessageDialog", XUI_CLASS_SCENE)
{
}

//

BuddyMessageDialog::~BuddyMessageDialog()
{
}

//

bool BuddyMessageDialog::HandleInit( HXUIOBJ hObj, void* data )
{
	bool handled = false;

	m_menu = hObj;

	XuiClass::ItemRef itemList[] =
	{
		{ &m_MessageEdit,		"MessageEdit" },
		{ &m_SendButton,		"SendButton" },
		{ &m_CancelButton,		"CancelButton" },
	};

	Xui.FindChildren(m_menu, itemList, countof(itemList), NULL);

	GetInputData( data );

	return handled;
}

//

void BuddyMessageDialog::HandleDestroy( HXUIOBJ hObj )
{
	SendReturnData();
}

//

bool BuddyMessageDialog::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	bool handled = false;

	if ( hObj == m_SendButton )
	{
		std::wstring messageText = XuiTextElementGetText( m_MessageEdit );
		if ( messageText.empty() )
		{
			DisplayAlertDialog( 0, m_menu, AlertDialogStyle::OK, IDS_GAMESPY_EMPTY_BUDDY_MESSAGE );
		}
		else
		{
			m_retValue.m_stringData = messageText;
			Return( controller_index, XuiDialogReturnStruct::DIALOG_RESULT_OK );
		}
	}
	else if ( hObj == m_CancelButton )
	{
		Return( controller_index, XuiDialogReturnStruct::DIALOG_RESULT_CANCEL );
	}

	return handled;
}

//

void BuddyMessageDialog::Return( BYTE controller_index, XuiDialogReturnStruct::XuiDialogResultEnum retval )
{
	m_retValue.m_resultEnum= retval;
	m_retValue.m_userIndex= controller_index;
	
	HXUIOBJ backScene = XuiSceneGetBackScene( m_menu );
	
	if (backScene!=NULL)
	{
		XuiSceneNavigateBack( m_menu, backScene, XUSER_INDEX_ANY);
	}
	else
	{
		XuiDestroyObject( m_menu );
	}
	
	return;
}

//