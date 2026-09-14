#pragma once

//#include "DInput.h"

// TODO: Give Input class an overhaul so it's more abstracted.
//       Normal code shouldn't have to use DIK key codes
class Input
{
public: // Public member functions =====================================
	Input();
	~Input();
	bool InitKeyboard();
	void Update();
//	bool IsDown( unsigned char DIK_CODE );
//	bool IsUp( unsigned char DIK_CODE );

private: // Private member variables ==========================================
	LPDIRECTINPUT8 m_input;				// The DirectInput object
//	LPDIRECTINPUTDEVICE8 m_keyboard;	// The keyboard device 
//	unsigned char m_kbdState[256];
};


//=============================================================================
// Inline implementation
//=============================================================================

#if 0
inline bool Input::IsDown( unsigned char DIK_CODE )
{
	return (m_kbdState[DIK_CODE] & 0x80) != 0;
}


inline bool Input::IsUp( unsigned char DIK_CODE )
{
	return (m_kbdState[DIK_CODE] & 0x80) == 0;
}
#endif