#include "stdafx.h"
#include "CustomXuiDialog.h"

XuiDialogReturnStruct CastXuiDialogReturn(void* data)
{
	XuiDialogReturnStruct result = *(static_cast<XuiDialogReturnStruct*>(data));
	return result;
}

/////////////////////////////////////////////////////////////////////

CustomXuiDialog::CustomXuiDialog(LPCWSTR className, LPCWSTR baseClass)
  : CustomXuiClass( className, baseClass )
{

}

CustomXuiDialog::~CustomXuiDialog()
{

}

void CustomXuiDialog::GetInputData(void *data)
{
	assert( data != NULL );
	m_inputValue = *static_cast<XuiDialogInputStruct*>(data);
}

void CustomXuiDialog::SendReturnData()
{
	m_retValue.m_classId = GetClassId();
	if( m_inputValue.m_callback.IsValid() )
	{
		m_inputValue.m_callback.Call( m_retValue );
	}
	else
	{
		//###stefan - this is OK; error dialogs are often just informational & don't return anything to the invoker
		//WARNING("CustomXuiDialog: Given callback was invalid.\n");
	}
}