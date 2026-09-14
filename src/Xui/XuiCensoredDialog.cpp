#include "stdafx.h"
#include "XuiCensoredDialog.h"

#include "Modes\MapEditorMode.h"

XuiCensoredDialog::XuiCensoredDialog() 
: CustomXuiDialog( L"XuiCensoredDialog", XUI_CLASS_SCENE )
{
	//nothing to do here
}

XuiCensoredDialog::~XuiCensoredDialog( )
{
	//nothing to do here
}

HRESULT XuiCensoredDialog::CreateInstance( HXUIOBJ hObj )
{
	InitializeMembers();
	return S_OK;
}

bool XuiCensoredDialog::HandleInit( HXUIOBJ hObj, void* data )
{
	InitializeMembers();
	m_rootObj = hObj;

	XuiClass::ItemRef items[] = 
	{
		{ &m_renameMapButton, "renameMapButton" },
		{ &m_continueButton, "continueButton" },
	};
	
	Xui.FindChildren( m_rootObj, items, countof(items) );
	if( Game.EditorMode )
	{
		MapEditorMode::Instance->ActivateMenu();
	}

	GetInputData( data );

	return false; //pass the init on to whoever is interested
}

void XuiCensoredDialog::HandleDestroy( HXUIOBJ hObj )
{
	if( Game.EditorMode )
	{
		MapEditorMode::Instance->DeactivateMenu();
	}

	SendReturnData();
}

void XuiCensoredDialog::InitializeMembers( )
{
	m_rootObj = NULL;
	m_renameMapButton = NULL;
	m_continueButton = NULL;
}

bool XuiCensoredDialog::HandlePress(HXUIOBJ hObj, BYTE controller_index)
{
	if( hObj == m_renameMapButton )
	{
		m_retValue.m_resultEnum = XuiDialogReturnStruct::DIALOG_RESULT_OK;
	}
	else if( hObj == m_continueButton )
	{
		m_retValue.m_resultEnum = XuiDialogReturnStruct::DIALOG_RESULT_IGNORE;	
	}
	else
	{
		m_retValue.m_resultEnum = XuiDialogReturnStruct::DIALOG_RESULT_CANCEL;
	}
	
	m_retValue.m_userIndex= controller_index;

	HXUIOBJ backScene = XuiSceneGetBackScene( m_rootObj );
	XuiSceneNavigateBack( m_rootObj, backScene, controller_index );
	return false; //pass it along
}