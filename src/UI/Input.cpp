#include "stdafx.h"
#include "Input.h"

#include "ATG\AtgInput.h"
#include "Network\SignIn.h"

//Singleton
InputClass Input;

extern EventSource1 SystemUI;

void InputClass::Initialize()
{

}

void InputClass::Update()
{
	// read all game pads
	ATG::Input::GetInput();

	//only one of these panels can be active at any one time.
	if(m_keyboardRequest.isActive)
	{
		HandleKeyboardRequest();
	}
	else if(m_deviceRequest.isActive )
	{
		HandleDeviceRequest();
	}
}

bool InputClass::RequestKeyboardInput( KeyboardCallback callback, DWORD userIndex, DWORD flags, const WCHAR *defInput, const WCHAR *title, const WCHAR *desc, int length )
{
/*XXX
	if( !m_keyboardRequest.IsBusy() )
	{
		m_keyboardRequest.userIndex = userIndex;
		if( callback.IsValid() )
		{
			//watch for invalid length values
			ASSERT(length > 0 && length <= 255);
			length = Math::Min<int>(length, 255);

			m_keyboardRequest.callback = callback;

			ZeroMemory( &(m_keyboardRequest.overlapped), sizeof(XOVERLAPPED) );

			wcsncpy_s(m_keyboardTitleString, countof(m_keyboardTitleString), title, _TRUNCATE);
			wcsncpy_s(m_keyboardMessageString, countof(m_keyboardMessageString), desc, _TRUNCATE);
			m_keyboardRequest.ioMessage = XShowKeyboardUI( userIndex, flags, defInput, m_keyboardTitleString, m_keyboardMessageString, 
												m_keyboardRequest.result, length, &(m_keyboardRequest.overlapped) );

			if (m_keyboardRequest.ioMessage == ERROR_IO_PENDING )
			{
				m_keyboardRequest.isActive = true;
			}
			else
			{
				ERROR("Show keyboard failed. Error message: %d\n", m_keyboardRequest.ioMessage );
			}
		}
		else
		{
			WARNING("Keyboard Callback not valid!\n");
		}
	}
	else
	{
		WARNING("Keyboard already being displayed?\n");
	}
*/
	return false;
}

bool InputClass::RequestDeviceSelector(DeviceCallback callback, DWORD userIndex, ULONGLONG minDeviceSize, bool forceShow )
{
	if( !m_deviceRequest.IsBusy() )
	{
		if( callback.IsValid() )
		{
			m_deviceRequest.callback = callback;
			m_deviceRequest.userIndex = userIndex;
			m_deviceRequest.size = minDeviceSize;
			ZeroMemory( &(m_deviceRequest.overlapped), sizeof( XOVERLAPPED ) );
			SelectDevice( forceShow );
			return true;
		}
		else
		{
			WARNING("DeviceSelector callback not valid!\n");
		}
	}
	else
	{
		WARNING("Device selector already active!\n");
	}
	return false;
}

bool InputClass::SelectDevice( bool forceShow )
{
	ULARGE_INTEGER iBytesRequested;
	iBytesRequested.QuadPart = m_deviceRequest.size;
/*
	unsigned flags = XCONTENTFLAG_NONE;
	if( forceShow )
	{
		flags = XCONTENTFLAG_FORCE_SHOW_UI;
	}
	m_deviceRequest.deviceId = XCONTENTDEVICE_ANY;	// default unset value
	ZeroMemory( &m_deviceRequest.overlapped, sizeof(m_deviceRequest.overlapped) );
	m_deviceRequest.ioMessage = XShowDeviceSelectorUI( 
										m_deviceRequest.userIndex, // User to receive input from
										XCONTENTTYPE_SAVEDGAME,   // List only save game devices
										flags,                   // No special flags
										iBytesRequested,        // Size of the device data struct
										&(m_deviceRequest.deviceId),            // Return selected device information
										&(m_deviceRequest.overlapped) );
*/

	m_deviceRequest.isActive = true;
	switch (m_deviceRequest.ioMessage)
	{
	case S_OK:
		//only one device attached, it was auto selected?
		break;
	case ERROR_IO_PENDING:
		//no error
		break;
	default:
		// Note: one case this can fail is if Guide is already open.
		//this is an error but we will want to try again... continue processing to send the callback
		WARNING("Show device failed. Error message: %d\n", m_deviceRequest.ioMessage );
		return false;
	}
	return true;
}

void InputClass::HandleKeyboardRequest()
{
	if( 1)//XHasOverlappedIoCompleted( &(m_keyboardRequest.overlapped) ) )
	{
		//wait for the virtual keyboard to remove itself from the screen
		if( SignIn.IsShowingUI() )
		{
			m_keyboardRequest.isActive = false;
			GetSystemUI().Request( KeyboardSystemUIFunctor() );
		}
	}
}

void InputClass::HandleDeviceRequest()
{
	if( 1) //XHasOverlappedIoCompleted( &(m_deviceRequest.overlapped) ) )
	{

		m_deviceRequest.BeginWait();

		if( SignIn.IsShowingUI() )
		{
			GetSystemUI().Request( DeviceSystemUIFunctor() );
		}
		else
		{
			FinishDeviceRequest();
		}
	}
}

InputClass::StringVerifyStatus InputClass::IsStringCensored( const String<255> &input, int userIndex )
{

	StringVerifyStatus result = InputClass::STRING_VERIFY_NOTCHECKED;
/*
	if( SignIn.IsSignedInToLive(userIndex) )
	{
		STRING_DATA stringData;
		stringData.pszString = const_cast<WCHAR*>( (const WCHAR*)input );
		stringData.wStringSize = (WORD)input.Length();

		//this is actually returned as an array but since we are only doing one at a time
		//don't need to.
		STRING_VERIFY_RESPONSE *verifyOutput = NULL;

		// returns a response structure plus an HRESULT per string
		// we can use a static buffer since we are verifying a single string
		const DWORD stringResultSize = sizeof( STRING_VERIFY_RESPONSE ) + sizeof(HRESULT);
		byte buffer[ stringResultSize ];

		verifyOutput = (STRING_VERIFY_RESPONSE*)buffer;
		ZeroMemory( verifyOutput, stringResultSize );
		
		DWORD retVal;

		//ToDo: localize.
		retVal = XStringVerify( 0, 
								"en-us", 
								1, //we are only doing 1 at a time
								&stringData,
								stringResultSize,
								verifyOutput,
								NULL ); //not doing it overlapped
		
		if( retVal == ERROR_SUCCESS )
		{
			//get the result out of the response
			HRESULT checkResult = verifyOutput->pStringResult[0];

			result = InputClass::STRING_VERIFY_BAD;
			if( checkResult == S_OK )
			{
				result = InputClass::STRING_VERIFY_GOOD;
			}
		}
	}
*/
	return result;
}

void InputClass::FinishDeviceRequest()
{
	DeviceRequestResult returnValue;
	returnValue.deviceId = m_deviceRequest.deviceId;
	m_deviceRequest.callback.Call( returnValue );
	// After callback (UserManager should be updated)
	m_deviceRequest.EndWait();
}

void InputClass::FinishKeyboardRequest()
{
/*XXX
	KeyboardRequestResult returnValue;
	returnValue.overlappedExtendedError = m_keyboardRequest.overlapped.dwExtendedError;
	returnValue.output.Set( m_keyboardRequest.result );
	returnValue.strVerifyResult = IsStringCensored( returnValue.output, m_keyboardRequest.userIndex );
	m_keyboardRequest.isActive = false;
	m_keyboardRequest.callback.Call( returnValue );
	// After callback
	m_keyboardRequest.EndWait();
*/
}

//callbacks
//These are separated because there is no way of telling from the XN_SYS_UI
//which UI device was opened or closed.
void InputClass::OnKeyboardSystemUI(void *data)
{
	bool open = (data != 0);

	//ToDo: Is it safe to assume the next close UI change is from the keyboard?
	if( !open )
	{
		GetSystemUI().Cancel( KeyboardSystemUIFunctor() );
		FinishKeyboardRequest();
	}
}

void InputClass::OnDeviceSystemUI(void *data)
{
	bool open = (data != 0);

	if( !open )
	{
		GetSystemUI().Cancel( DeviceSystemUIFunctor() );
		FinishDeviceRequest();
	}
}