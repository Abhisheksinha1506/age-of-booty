#include "stdafx.h"
#include "XuiLayer.h"
#include "XuiEditorSaveDialog.h"

XuiEditorSaveDialog::XuiEditorSaveDialog() : CustomXuiDialog( L"XuiEditorSaveDialog", XUI_CLASS_SCENE )
{
	//nothing to do here
}

XuiEditorSaveDialog::~XuiEditorSaveDialog( )
{
	//nothing to do here
}

HRESULT XuiEditorSaveDialog::CreateInstance( HXUIOBJ hObj )
{
	if(MapEditorMode::Instance == NULL)
	{
		ERROR("XuiEditorSaveDialog cannot exist without a valid MapEditorMode instance.\n");
		return E_FAIL;
	}

	InitializeMembers();
	return S_OK;
}

bool XuiEditorSaveDialog::HandleInit( HXUIOBJ hObj, void* data )
{
	InitializeMembers();
	m_rootObj = hObj;

	XuiClass::ItemRef items[] = 
	{
		{ &m_saveButton, "saveButton" },
		{ &m_discardButton, "discardButton" },
		{ &m_saveGameNameEditBox, "SaveGameName" }
	};
	
	GetInputData( data );

	Xui.FindChildren( m_rootObj, items, countof(items) );
	MapEditorMode::Instance->ActivateMenu();

	if ( m_saveGameNameEditBox )
	{
		XuiTextElementSetText( m_saveGameNameEditBox, m_inputValue.m_mapname.c_str() );
	}

	return false; //pass the init on to whoever is interested
}

void XuiEditorSaveDialog::HandleDestroy( HXUIOBJ hObj )
{
	SendReturnData();
	MapEditorMode::Instance->DeactivateMenu();
}

void XuiEditorSaveDialog::InitializeMembers( )
{
	m_rootObj = NULL;
	m_saveButton = NULL;
	m_discardButton = NULL;
	m_saveGameNameEditBox = NULL;
}

bool XuiEditorSaveDialog::HandlePress(HXUIOBJ hObj, BYTE controller_index)
{
	if( hObj == m_saveButton )
	{
		// use DIALOG_RESULT_IGNORE here instead of DIALOG_RESULT_OK
		// because Certain Affinity code calls an OnSaveAs() method
		// if DIALOG_RESULT_OK and at this point we want the 
		// OnSave() method in parent dialog called which will be called
		// if DIALOG_RESULT_IGNORE method returned
		m_retValue.m_resultEnum = m_retValue.DIALOG_RESULT_IGNORE;
	}
	else if( hObj == m_discardButton )
	{
		m_retValue.m_resultEnum = m_retValue.DIALOG_RESULT_CANCEL;
	}
	//else
	//{
	//	m_retValue.m_resultEnum = m_retValue.DIALOG_RESULT_CANCEL;
	//}
	
	if ( hObj == m_saveButton || hObj == m_discardButton )
	{
		m_retValue.m_stringData = XuiTextElementGetText( m_saveGameNameEditBox );

		m_retValue.m_userIndex= controller_index;

		//if we cancel just close the dialog and don't do anything.
		XuiDestroyObject( m_rootObj );
		m_rootObj = NULL;
	}

	return false; //pass it along
}

bool XuiEditorSaveDialog::HandleKeyDown(BYTE userIndex, DWORD keyCode )
{
	if ( keyCode == VK_RETURN )
	{
		XuiLayer::XuiElement* el = (XuiLayer::XuiElement *)(&m_saveGameNameEditBox);
		m_retValue.m_resultEnum = m_retValue.DIALOG_RESULT_OK;
		m_retValue.m_stringData = el->mText;

		XuiDestroyObject( m_rootObj );
		m_rootObj = NULL;
	}

	return false;
}