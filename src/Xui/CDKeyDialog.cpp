//

#include "stdafx.h"
#include <algorithm>
#include "Xui\CDKeyDialog.h"

//

CDKeyDialog::CDKeyDialog() : CustomXuiDialog(L"CDKeyDialog", XUI_CLASS_SCENE)
{
	InitializeMembers();
}

CDKeyDialog::~CDKeyDialog()
{

}

bool CDKeyDialog::HandleInit( HXUIOBJ hObj, void* data )
{
	m_menu = hObj;

	XuiClass::ItemRef itemList[] =
	{
		{ &m_exitButton,		"ExitButton" },
		{ &m_keyEdit,			"CDKeyEdit" },
	};

	Xui.FindChildren(m_menu, itemList, countof(itemList), NULL);

	GetInputData( data );	

	XuiTextElementSetMaxTextLength( m_keyEdit, 19 );
	XuiControlSetEnable( m_exitButton, false );

	Functor<CDKeyDialog> time_func(this, &CDKeyDialog::OnTimerCallback);
	Timing.PerFrame.Request( time_func );

	return true;
}

//

void CDKeyDialog::OnTimerCallback()
{
	LPCWSTR text = XuiTextElementGetText( m_keyEdit );
	if ( wcslen(text) == 19 )
	{
		XuiControlSetEnable(m_exitButton, true);
	}
	else
	{
		XuiControlSetEnable(m_exitButton, false);
	}
}

//

void CDKeyDialog::HandleDestroy( HXUIOBJ hObj )
{
	SendReturnData();
}

//

std::string g_CDKey;

//

bool CDKeyDialog::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	if ( hObj == m_exitButton )
	{
		Functor<CDKeyDialog> time_func(this, &CDKeyDialog::OnTimerCallback);
		Timing.PerFrame.Cancel( time_func );

		LPCWSTR text = XuiTextElementGetText(m_keyEdit);
		std::wstring wkey = text;

		g_CDKey = std::string( wkey.begin(), wkey.end());

	// convert lower to upper
		std::transform( g_CDKey.begin(), g_CDKey.end(), g_CDKey.begin(), toupper );

		Return( 0, XuiDialogReturnStruct::DIALOG_RESULT_OK );
		return true;
	}
	return false;
}

//

void CDKeyDialog::InitializeMembers()
{

}

//

void CDKeyDialog::Return( BYTE controller_index, XuiDialogReturnStruct::XuiDialogResultEnum retval )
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
}

//
