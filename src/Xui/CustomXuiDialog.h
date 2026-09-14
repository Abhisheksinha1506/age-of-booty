#pragma once
#include "CustomXuiClass.h"
//#include "Functor.h"

//CustomXuiDialog is a special case Xui panel that conforms to the following specifications:
//1) They are created through the Xui.ShowDialog function
//2) They are designed to take a XuiDialogInputStruct as an input, which contains a callback.
//   Upon completion they invoke this callback.
//3) Through the callback this function will return a XuiDialogReturnStruct which contains an 
//   enum XuiDialogResultEnum as well as the ClassId of the function.  The callback should accept
//   a XuiDialogReturnStruct as a parameter.
//4) All classes which inherit from this class must make use of the DEFINE_CLASS_ID macro.
//   This is enforced through the pure virtual GetClassId function.
//Usage: A CustomXuiDialog functions much the same way a CustomXuiClass does.
// The constructor should use CustomXuiDialog( LPCWSTR, LPCWSTR ) instead of CustomXuiClass.
// The HandleInit function should use the version that accecepts a void*
// It should call GetInputData( void* ) where you pass the void pointer from the init call.
// HandleDestroy() should call SendReturnData
// HandlePress, depending on what button was pressed, should set the m_retValue to the correct
// value.  Either OK, CANCEL, or IGNORE.
// The class which is set to recieve notification upon dialog completion should have a handle
// function which accepts the XuiDialogReturnStruct as a parameter.

///////////////////////////////////////////////////////////////////////////////

struct XuiDialogReturnStruct
{
public:
	enum XuiDialogResultEnum
	{
		DIALOG_RESULT_UNKNOWN,
		DIALOG_RESULT_OK,
		DIALOG_RESULT_CANCEL,
		DIALOG_RESULT_IGNORE,
	} m_resultEnum;

	std::wstring	m_stringData;		// added on pc because text input needs to work differently
	ClassId			m_classId;
	
	BYTE			m_userIndex;

	XuiDialogReturnStruct()
	{
		m_resultEnum = DIALOG_RESULT_UNKNOWN;
		m_classId = NULL;
		m_userIndex= XUSER_INDEX_NONE;
	}

	bool IsOkay() const
	{
		return (m_resultEnum == DIALOG_RESULT_OK);
	}

	void SetOkay(BYTE user)
	{
		m_resultEnum = DIALOG_RESULT_OK;
		m_userIndex = user;
	}
};

///////////////////////////////////////////////////////////////////////////////

class CustomXuiDialog : public CustomXuiClass
{
public:
	virtual ClassId GetClassId() = 0;

public:
	CustomXuiDialog(LPCWSTR className, LPCWSTR baseClass);
	~CustomXuiDialog();

	virtual void GetInputData( void* data );
	virtual void SendReturnData();

protected:
	XuiDialogReturnStruct m_retValue;
	XuiDialogInputStruct m_inputValue;
};