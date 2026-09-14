#include "stdafx.h"
#include "Input.h"
#include "DInput.h"


Input::Input()
{
	m_input = NULL;
	m_keyboard = NULL;
	ZeroMemory( m_kbdState, sizeof(m_kbdState) );
}


Input::~Input()
{
}


bool Input::InitKeyboard()
{
	if( FAILED(DirectInput8Create( GetModuleHandle(NULL), DIRECTINPUT_VERSION, IID_IDirectInput8, (VOID**)&m_input, NULL )) )
		return false;

	if( FAILED( m_input->CreateDevice( GUID_SysKeyboard, &m_keyboard, NULL ) ) )
		return false;

	if( FAILED( m_keyboard->SetDataFormat( &c_dfDIKeyboard ) ) )
		return false;

	DWORD coopFlags = DISCL_EXCLUSIVE | DISCL_FOREGROUND;
	HRESULT hr = m_keyboard->SetCooperativeLevel( Global.GetHwnd(), coopFlags );

	m_keyboard->Acquire();

	return true;
}


void Input::Update()
{
    HRESULT hr;

    if( m_keyboard == NULL) 
        return;
    
    // Get the input's device state, and put the state in dims
    ZeroMemory( m_kbdState, sizeof(m_kbdState) );
    hr = m_keyboard->GetDeviceState( sizeof(m_kbdState), m_kbdState );
    if( FAILED(hr) ) 
    {
        // DirectInput may be telling us that the input stream has been
        // interrupted.  We aren't tracking any state between polls, so
        // we don't have any special reset that needs to be done.
        // We just re-acquire and try again.
        
        // If input is lost then acquire and keep trying 
        hr = m_keyboard->Acquire();
        while( hr == DIERR_INPUTLOST ) 
            hr = m_keyboard->Acquire();

        // hr may be DIERR_OTHERAPPHASPRIO or other errors.  This
        // may occur when the app is minimized or in the process of 
        // switching, so just try again later 
        return;
    }
}
