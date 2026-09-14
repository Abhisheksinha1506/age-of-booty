#include "stdafx.h"
#include "XuiEditorQuitDialog.h"
#include "Util\LicenseManager.h"

XuiEditorQuitDialog::XuiEditorQuitDialog() : CustomXuiDialog( L"XuiEditorQuitDialog", XUI_CLASS_SCENE )
{
	//nothing to do here
}

XuiEditorQuitDialog::~XuiEditorQuitDialog( )
{
	//nothing to do here
}

HRESULT XuiEditorQuitDialog::CreateInstance( HXUIOBJ hObj )
{
	if(MapEditorMode::Instance == NULL)
	{
		ERROR("XuiEditorQuitDialog cannot exist without a valid MapEditorMode instance.\n");
		return E_FAIL;
	}

	InitializeMembers();
	return S_OK;
}

bool XuiEditorQuitDialog::HandleInit( HXUIOBJ hObj, void* data )
{
	InitializeMembers();
	m_rootObj = hObj;

	XuiClass::ItemRef items[] = 
	{
		{ &m_saveButton, "saveButton" },
		{ &m_discardButton, "discardButton" },
	};
	
	GetInputData( data );

	Xui.FindChildren( m_rootObj, items, countof(items) );
	MapEditorMode::Instance->ActivateMenu();
	return false; //pass the init on to whoever is interested
}

void XuiEditorQuitDialog::HandleDestroy( HXUIOBJ hObj )
{
	SendReturnData();
	MapEditorMode::Instance->DeactivateMenu();
}

void XuiEditorQuitDialog::InitializeMembers( )
{
	m_rootObj = NULL;
	m_saveButton = NULL;
	m_discardButton = NULL;
}

bool XuiEditorQuitDialog::HandlePress(HXUIOBJ hObj, BYTE controller_index)
{
	bool close_dialog = true;

	if( hObj == m_saveButton )
	{
		if (LicenseManager.GameIsFullVersion())
		{
			m_retValue.m_resultEnum = m_retValue.DIALOG_RESULT_OK;
		}
		else
		{
			// Don't allow map saving in trial.  Also, don't close the
			// editor quit dialog if we show the trial upsell message.
			LicenseManager.DisplayTrySaveMapTrialDialog( controller_index, m_rootObj );
			close_dialog = false;
		}
	}
	else if( hObj == m_discardButton )
	{
		m_retValue.m_resultEnum = m_retValue.DIALOG_RESULT_IGNORE;
	}
	else
	{
		m_retValue.m_resultEnum = m_retValue.DIALOG_RESULT_CANCEL;
	}
	
	if (close_dialog)
	{
		m_retValue.m_userIndex= controller_index;

		//if we cancel just close the dialog and don't do anything.
		XuiDestroyObject( m_rootObj );
		m_rootObj = NULL;
	}

	return false; //pass it along
}