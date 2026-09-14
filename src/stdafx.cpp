// stdafx.cpp : source file that includes just the standard includes

// stdafx.obj will contain the pre-compiled type information

#include "stdafx.h"
// TODO: reference any additional headers you need in STDAFX.H

#include <shlobj.h>
#include "UI\ChatPanel.h"

extern const wchar_t * gStringLookup[];
extern const wchar_t * gStringTable[];

//

const WCHAR*		XuiLookupStringTable( HXUISTRINGTABLE table, const WCHAR* a )
{
// OUCH linear search of lots & lots of strings...make sure this isn't happening
// during gameplay...
	int i = 0;
	while ( gStringLookup[i][0] != 0 )
	{
		if ( wcscmp( a, gStringLookup[i] ) == 0 )
		{
			return XuiLookupStringTableByIndex( table, i );
		}
		i++;
	}

	return NULL;
}

WCHAR*		XuiLookupStringTableByIndex( HXUISTRINGTABLE table, int index )
{
	return (WCHAR *) gStringTable[index];
}

void ProcessKeyDownEvent( WPARAM wParam, LPARAM lParam )
{
	if ( lParam >= 0x40000000 )
		return;

	if ( Chat.IsOpen() )
	{
		return;	// is this right?
	}

	//move cursor
	//if ( wParam == VK_LEFT )
	if ( wParam == VK_NUMPAD4 )
	{
		g_KeyLX = -21917;
	}
	//else if ( wParam == VK_RIGHT )
	else if ( wParam == VK_NUMPAD6 )
	{
		g_KeyLX = 19338;
	}

	//if ( wParam == VK_UP )
	if ( wParam == VK_NUMPAD8 )
	{
		g_KeyLY = 26203;
	}
	//else if ( wParam == VK_DOWN )
	else if ( wParam == VK_NUMPAD2 )
	{
		g_KeyLY = -21253;
	}

	//zoom in / out
	if ( wParam == VK_OEM_MINUS )
	{
		g_KeyRY = -19568;
	}
	else if ( wParam == VK_OEM_PLUS )
	{
		g_KeyRY = 32767;
	}

	// buttons
	//if ( wParam == 'A' )
	//{
	//	g_wPressedButtons |= XINPUT_GAMEPAD_A;
	//}

	if ( wParam == 'A' )
	{
		g_wPressedButtons |= XINPUT_GAMEPAD_X;
	}

	if ( wParam == 'S' )
	{
		g_wPressedButtons |= XINPUT_GAMEPAD_Y;
	}

	if ( wParam == 'D' )
	{
		g_wPressedButtons |= XINPUT_GAMEPAD_B;
	}

	if ( wParam == 'Q' )
	{
		g_bPressedLeftTrigger = true;
	}

	if ( wParam == VK_SPACE )
	{
		g_bPressedRightTrigger = true;
	}

	if ( wParam == VK_TAB )
	{
		g_wPressedButtons |= XINPUT_GAMEPAD_RIGHT_THUMB;
	}

	if ( wParam == 'E' )
	{
		g_wPressedButtons |= XINPUT_GAMEPAD_RIGHT_SHOULDER;
	}

	// dpad?
	if ( wParam == VK_LEFT )
	{
		g_wPressedButtons |= XINPUT_GAMEPAD_DPAD_LEFT;
	}
	
	if ( wParam == VK_RIGHT )
	{
		g_wPressedButtons |= XINPUT_GAMEPAD_DPAD_RIGHT;
	}

	if ( wParam == VK_UP )
	{
		g_wPressedButtons |= XINPUT_GAMEPAD_DPAD_UP;
	}

	if ( wParam == VK_DOWN )
	{
		g_wPressedButtons |= XINPUT_GAMEPAD_DPAD_DOWN;
	}

	if ( wParam == VK_ESCAPE )
	{
		g_wPressedButtons |= XINPUT_GAMEPAD_START;
	}
}


void ProcessKeyUpEvent( WPARAM wParam, LPARAM lParam )
{
	if ( wParam == VK_OEM_3 )
	{
		if ( Chat.IsOpen() )
		{
			Chat.Close();
		}
		else
		{
			Chat.Open();
		}
	}

//	Debug::Print( "key up: %X %X\n", (unsigned int ) wParam, (unsigned int ) lParam );
	if ( wParam == VK_NUMPAD4 || wParam == VK_NUMPAD6 )
	{
		g_KeyLX = 0;
	}

	if ( wParam == VK_NUMPAD8 || wParam == VK_NUMPAD2 )
	{
		g_KeyLY = 0;
	}

	if ( wParam == VK_OEM_MINUS || wParam == VK_OEM_PLUS )
	{
		g_KeyRY = 0;
	}

	//if ( wParam == 'A' )
	//{
	//	g_wPressedButtons &= ~XINPUT_GAMEPAD_A;
	//}

	if ( wParam == 'A' )
	{
		g_wPressedButtons &= ~XINPUT_GAMEPAD_X;
	}

	if ( wParam == 'S' )
	{
		g_wPressedButtons &= ~XINPUT_GAMEPAD_Y;
	}

	if ( wParam == 'D' )
	{
		g_wPressedButtons &= ~XINPUT_GAMEPAD_B;
	}

	if ( wParam == 'Q' )
	{
		g_bPressedLeftTrigger = false;
	}

	if ( wParam == VK_SPACE )
	{
		g_bPressedRightTrigger = false;
	}

	if ( wParam == VK_TAB )
	{
		g_wPressedButtons &= ~XINPUT_GAMEPAD_RIGHT_THUMB;
	}

	if ( wParam == 'E' )
	{
		g_wPressedButtons &= ~XINPUT_GAMEPAD_RIGHT_SHOULDER;
	}

	if ( wParam == VK_LEFT )
	{
		g_wPressedButtons &= ~XINPUT_GAMEPAD_DPAD_LEFT;
	}
	
	if ( wParam == VK_RIGHT )
	{
		g_wPressedButtons &= ~XINPUT_GAMEPAD_DPAD_RIGHT;
	}

	if ( wParam == VK_UP )
	{
		g_wPressedButtons &= ~XINPUT_GAMEPAD_DPAD_UP;
	}

	if ( wParam == VK_DOWN )
	{
		g_wPressedButtons &= ~XINPUT_GAMEPAD_DPAD_DOWN;
	}

	if ( wParam == VK_ESCAPE )
	{
		g_wPressedButtons &= ~XINPUT_GAMEPAD_START;
	}

	XuiKeyUpEvent( wParam );
}

void ProcessCharEvent(WPARAM wParam, LPARAM lParam )
{
	if ( Chat.IsOpen() )
	{
		Chat.Key( wParam );
	}
	else	// chat gets exclusive key events?
	{
		XuiCharEvent( wParam );
	}
}

void ProcessMouseEvent(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam )
{
	static bool bInWindow;

	int xPos = LOWORD(lParam); 
	int yPos = HIWORD(lParam); 

	RECT wrect;
	bool success = GetWindowRect( hWnd, &wrect );

	int width = wrect.right - wrect.left;
	int height = wrect.bottom - wrect.top;

	int centerx = ( width >> 1 );
	int centery = ( height >> 1 );

	if ( message == WM_MOUSELEAVE )
	{
		bInWindow = false;
		g_prevMouseX = g_curMouseX;
		g_prevMouseY = g_curMouseY;

		g_MouseLX = 0;
		g_MouseLY = 0;
	}

	if ( message == WM_MOUSEHOVER )
	{
		g_prevMouseX = g_curMouseX;
		g_prevMouseY = g_curMouseY;

		g_MouseLX = 0;
		g_MouseLY = 0;
	}

	if ( message == WM_MOUSEMOVE )
	{
		if ( !bInWindow )
		{
			bInWindow = true;
			TRACKMOUSEEVENT tme;
			
           tme.cbSize = sizeof(TRACKMOUSEEVENT);
           tme.dwFlags = TME_LEAVE | TME_HOVER;
           tme.hwndTrack = hWnd;
		   tme.dwHoverTime = 10;
           TrackMouseEvent(&tme);
		}

		g_curMouseX = xPos;
		g_curMouseY = yPos;

		RECT thresholdRect;
		thresholdRect.left = (int)(0.1f * (float)width);
		thresholdRect.right = width - (int)(0.1f * (float)width);
		thresholdRect.top = (int)(0.175f * (float)height);
		thresholdRect.bottom = height - (int)(0.175f * (float)height);

		Vector3 v( xPos - centerx, yPos - centery, 0 );
		v.Normalize();

		v.x *= 32767;
		v.y *= 32767;

		g_KeyLX = 0;
		g_KeyLY = 0;

		g_MouseLX = 0;
		g_MouseLY = 0;

		if ( xPos > thresholdRect.right || xPos < thresholdRect.left )
		{
			g_MouseLX = (int)v.x;
		}
			
		if ( yPos > thresholdRect.bottom || yPos < thresholdRect.top )
		{
			g_MouseLY = -(int)v.y;
		}

	}

	if ( message == WM_MOUSEWHEEL )
	{
		if( (int)wParam > 0 )
			g_KeyRY = 32767;

		if ( (int)wParam < 0 )
			g_KeyRY = -32767;
	}

	XuiMouseEvent( message, g_curMouseX, g_curMouseY );
}

// TODO: Implement RETAIL_BUILD versions of asserts

//#include "Xbdm.h"	// for DmIsDebuggerPresent
static std::map<__int64, bool> s_ignore_file_line_asserts;
static char s_assert_file[1024];
static int s_assert_line;

void PreAssert( const char* file, int line )
{
	strncpy( s_assert_file, file, sizeof(s_assert_file) - 1 );
	s_assert_line = line;
}


void DebugShowError( const char* strFormat, ... )
{
	// Build the error message
    va_list pArgList;
    va_start( pArgList, strFormat );
    char tmp_msg[2048];
    vsnprintf_s( tmp_msg, ARRAYSIZE(tmp_msg), _TRUNCATE, strFormat, pArgList );
	va_end( pArgList );

	// Always output the error
	ATG::DebugSpew( "%s(%d): %s", s_assert_file, s_assert_line, tmp_msg );

#ifdef _DEBUG
	DebugBreak();
#endif

	// Build a unique value based on the current file and line number
	CrcValue file_crc = CRC32( s_assert_file );
	__int64 error_index = ((__int64)file_crc << 32) | (__int64)s_assert_line;

	// If we've been told before to ignore this error, skip it
	if( s_ignore_file_line_asserts[ error_index ] )
	{
		return;
	}

	// Check to see if a debugger is present so we can offer to break in
	bool debugger = true;//DmIsDebuggerPresent() == TRUE;

	DWORD processor_id = 0;//GetCurrentProcessorNumber();

	// Only show fancy errors if they happen on the same processor as the render thread
	if( processor_id != 0 )
	{
		if( debugger )
		{
			DebugBreak();
		}
	}
	else
	{

	/*
		LPCWSTR debugger_button_names[3] = { L"Ignore Once", L"Always Ignore", L"Debug" };
		LPCWSTR no_debugger_button_names[3] = { L"Ignore Once", L"Always Ignore", L"Reboot" };
		MESSAGEBOX_RESULT result;
		XOVERLAPPED overlapped;
		ZeroMemory( &overlapped, sizeof(overlapped) );

		// TODO: Be safer with string lengths?
		char msg[2048];
		sprintf( msg, "%s(%d)\n%s", s_assert_file, s_assert_line, tmp_msg );
		WCHAR wmsg[2048];
		mbstowcs( wmsg, msg, ARRAYSIZE(wmsg) );

		HRESULT hr = XShowMessageBoxUI(
			0,		//DWORD dwUserIndex,
			L"Error!",		//LPCWSTR wszTitle,
			wmsg,		//LPCWSTR wszText,
			3,		//DWORD cButtons,
			debugger ? debugger_button_names : no_debugger_button_names,		//LPCWSTR *pwszButtons,
			0,		//DWORD dwFocusButton,
			XMB_NOICON,		//DWORD dwFlags,
			&result,		//PMESSAGEBOX_RESULT pResult,
			&overlapped		//PXOVERLAPPED *pOverlapped
			);

		while( XHasOverlappedIoCompleted(&overlapped) == false )
		{
			Sleep( 10 );
			Global.GetDevice()->Present( NULL, NULL, NULL, NULL );
		}

		switch( result.dwButtonPressed )
		{
			case 0:
				break;
			case 1:
				s_ignore_file_line_asserts[ error_index ] = true;
				break;
			case 2:
				if( debugger )
				{
					DebugBreak();
				}
				else
				{
					DmReboot( DMBOOT_TITLE );
				}
				break;
		}
	*/
	}
}

//

HRESULT XUserGetXUID( int index, XUID* xuid )
{
	assert( index == 0 );

	static GUID guid;

	static bool created = false;
	if ( !created )
	{
		CoCreateGuid( &guid );
		created = true;
	}

// this might be dangerous...
	XUID d1 = guid.Data1;
	XUID d2 = guid.Data2;
	XUID d3 = guid.Data3;

	*xuid = XUID( d1 << 32 ) | XUID( d2 << 16 ) | XUID( d3 );

	return S_OK;
}

//

XUSER_SIGNIN_STATE XUserGetSigninState( int user )
{
	return g_XUserData[user].mSignInState;
	/*
	if ( user == 0 )
	{
		return eXUserSigninState_SignedInToLive;
	}
	else
	{
		return eXUserSigninState_NotSignedIn;
	}
	*/
	
}

HRESULT XUserSetName( DWORD index, LPCWSTR name, DWORD signInState )
{
	g_XUserData[index].mUserName = name;
	
	// need to perform a check here if we are connecting to gamespy to see if
	// we can use this nickname
	// may also need to check here against other players to see if nickname is valid


	// if nickname is valid, set the signed in state based on whether we are on gamespy
	// or playing a LAN game
	g_XUserData[index].mSignInState = signInState;

	// for now, return success
	return 1;
}

HRESULT	XUserGetName( DWORD index, wchar_t *array, int arraySize )
{
	if ( g_XUserData[index].mUserName.size() > 0 )
	{
		wcscpy( array, g_XUserData[index].mUserName.c_str() );
	}
	else
	{
		DWORD size = arraySize;
		GetComputerNameW( array, &size );
	}
	return S_OK;
}

DWORD XGetLocale( void )
{
	return XC_LOCALE_UNITED_STATES;
}

//

HRESULT XUserReadAchievements( int * achievementBuffer, int achievementBufferLength, int userIndex )
{
	char path[MAX_PATH];
	if ( SHGetSpecialFolderPath( g_hWnd, path, CSIDL_APPDATA, TRUE ) )
	{
		strcat( path, "\\AgeOfBooty" );

		char achievementFileName[MAX_PATH];
		sprintf( achievementFileName, "%s\\pla.dat", path );

		struct achievementFile
		{
			unsigned char a[Achievement::MAX];
		};

		achievementFile af;

		FILE * f = fopen( achievementFileName, "rb" );
		if ( f )
		{
			fread( &af, sizeof( af ), 1, f );	

			for ( int i = 0; i < Achievement::MAX && i < achievementBufferLength; i++ )
			{
				achievementBuffer[i] = (int) af.a[i];
			}

			fclose( f );
			f = NULL;
		}
		else
		{
		// no achievements have been saved
			memset( achievementBuffer, 0, sizeof( achievementBuffer[0] ) * achievementBufferLength );
		}

		return S_OK;
	}
	else 
	{
		return E_FAIL;
	}
}

//

DWORD XUserWriteAchievements( int nAchievements, XUSER_ACHIEVEMENT * xa, void * a )
{
	char savePath[MAX_PATH];
	if ( SHGetSpecialFolderPath( g_hWnd, savePath, CSIDL_APPDATA, TRUE ) )
	{
		strcat( savePath, "\\AgeOfBooty" );
		SHCreateDirectoryEx( g_hWnd, savePath, NULL );
	}
	else
	{
		return E_FAIL;
	}

	char achievementFileName[MAX_PATH];
	sprintf( achievementFileName, "%s\\pla.dat", savePath );

	struct achievementFile
	{
		unsigned char a[Achievement::MAX];
	};

	achievementFile af;

// read existing data if present
	FILE * f = fopen( achievementFileName, "rb" );
	if ( f )
	{
		fread( &af, sizeof( af ), 1, f );	
		fclose( f );
		f = NULL;
	}
	else
	{
	// no existing achiemevent data, starting from zero
		memset( &af, 0, sizeof ( af ) );
	}

	for ( int i = 0; i < nAchievements; i++ )
	{
		XUSER_ACHIEVEMENT * ach = xa + i;
		
		af.a[ach->dwAchievementId] = 1;
	}

	f = fopen( achievementFileName, "wb" );
	if ( f )
	{
		fwrite( &af, sizeof( af ), 1, f );
		fclose( f );
	}
	else
	{
	// error - unable to save achievements...
		return E_FAIL;
	}

	return ERROR_SUCCESS;
}

DWORD XUserSetContext( BYTE user, DWORD context, DWORD value )
{
	return 0;
}

//

HRESULT XUserMuteListQuery( DWORD local_user, XUID remote_xuid, BOOL * muted )
{
	*muted = FALSE;
	return S_OK;
}

//

HRESULT	XNetXnAddrToInAddr( const XNADDR* host, const XNKID* sid, IN_ADDR* hostAddr)
{
	HRESULT result;
	if ( host && hostAddr )
	{
		hostAddr->s_addr = host->ipAddress;
		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}

	return result;
}

HRESULT	XNetInAddrToXnAddr( IN_ADDR hostAddr, XNADDR* host, const XNKID* sid)
{
	HRESULT result;
	if ( host )
	{
		host->ipAddress = hostAddr.s_addr;
		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}
	return result;
}

//

std::list<XSESSION_LOCAL_DETAILS *> gXSessions;

//

ULONGLONG gNonce = 30000;

//

DWORD XSessionCreate( DWORD sessionType, BYTE user,  DWORD dwMaxPublicSlots, DWORD dwMaxPrivateSlots, ULONGLONG* nonce, XSESSION_INFO* si, XOVERLAPPED* h1, HANDLE* nshandle )
{
	XSESSION_LOCAL_DETAILS * xld = new XSESSION_LOCAL_DETAILS;
	xld->dwGameType					= sessionType;
	xld->dwMaxPublicSlots			= dwMaxPublicSlots;
	xld->dwMaxPrivateSlots			= dwMaxPrivateSlots;
	xld->sessionInfo				= *si;
	xld->qwNonce					= gNonce++;
	xld->dwUserIndexHost			= user;
	xld->eState						= XSESSION_STATE_LOBBY;
	xld->dwActualMemberCount		= 0;
	xld->dwAvailablePrivateSlots	= xld->dwMaxPrivateSlots;
	xld->dwAvailablePublicSlots		= xld->dwMaxPublicSlots;
	xld->pSessionMembers			= new XSESSION_MEMBER[xld->dwMaxPublicSlots + xld->dwMaxPrivateSlots ];
	
	memset( xld->pSessionMembers, 0xff, sizeof( XSESSION_MEMBER ) * (xld->dwMaxPrivateSlots + xld->dwMaxPublicSlots ) );

	gXSessions.push_back( xld );

	*nshandle	= xld;
	*nonce		= xld->qwNonce;

	return ERROR_IO_PENDING;
}

DWORD XSessionJoinLocal( HANDLE nshandle, int listsSize, const DWORD* userList, const BOOL* privList, void* a )
{
	DWORD result = E_FAIL;

	XSESSION_LOCAL_DETAILS * xld = (XSESSION_LOCAL_DETAILS *) nshandle;
	std::list<XSESSION_LOCAL_DETAILS *>::const_iterator it = std::find( gXSessions.begin(), gXSessions.end(), xld );
	if ( it != gXSessions.end() )
	{
		for ( int i = 0; i < listsSize; i++ )
		{
			xld->pSessionMembers[xld->dwActualMemberCount++].dwUserIndex = userList[i];
			xld->dwAvailablePublicSlots--;
		}

		result = S_OK;
	}

	return result;
}

DWORD XSessionLeaveLocal( HANDLE hSession, DWORD dwUserCount, const DWORD* pdwUserIndexes, PXOVERLAPPED pXOverlapped )
{
	DWORD result = E_FAIL;
	XSESSION_LOCAL_DETAILS * xld = (XSESSION_LOCAL_DETAILS *) hSession;
	std::list<XSESSION_LOCAL_DETAILS *>::const_iterator it = std::find( gXSessions.begin(), gXSessions.end(), xld );
	if ( it != gXSessions.end() )
	{
		for ( DWORD i = 0; i < dwUserCount; i++ )
		{
			DWORD user = pdwUserIndexes[i];
			for ( int j = 0; j < xld->dwActualMemberCount; j++ )
			{
				if ( xld->pSessionMembers[j].dwUserIndex == user )
				{
					xld->dwActualMemberCount--;
					xld->dwAvailablePublicSlots++;
				// slide everything down.
					for ( int k = j; k < xld->dwActualMemberCount; k++ )
					{
						xld->pSessionMembers[k] = xld->pSessionMembers[k+1];
					}
					result = ERROR_IO_PENDING;
					break;
				}
			}
		}
	}

	return result;
}

DWORD XSessionLeaveRemote( HANDLE hSession, DWORD dwXuidCount,const XUID* pXuids, PXOVERLAPPED pXOverlapped )
{
	DWORD result = E_FAIL;

	XSESSION_LOCAL_DETAILS * xld = (XSESSION_LOCAL_DETAILS *) hSession;
	std::list<XSESSION_LOCAL_DETAILS *>::const_iterator it = std::find( gXSessions.begin(), gXSessions.end(), xld );
	if ( it != gXSessions.end() )
	{
		for ( DWORD i = 0; i < dwXuidCount; i++ )
		{
			DWORD user = pXuids[i];
			for ( int j = 0; j < xld->dwActualMemberCount; j++ )
			{
				if ( xld->pSessionMembers[j].dwUserIndex == user )
				{
					xld->dwActualMemberCount--;
					xld->dwAvailablePublicSlots++;
				// slide everything down.
					for ( int k = j; k < xld->dwActualMemberCount; k++ )
					{
						xld->pSessionMembers[k] = xld->pSessionMembers[k+1];
					}
					result = S_OK;
					break;
				}
			}
		}
	}
	return result;
}

DWORD XSessionJoinRemote( HANDLE nshandle, int listsSize, const XUID* userList, const BOOL* privList, void* a )
{
	DWORD result = E_FAIL;

	XSESSION_LOCAL_DETAILS* xld = (XSESSION_LOCAL_DETAILS*) nshandle;
	std::list<XSESSION_LOCAL_DETAILS *>::const_iterator it = std::find( gXSessions.begin(), gXSessions.end(), xld );
	if ( it != gXSessions.end() )
	{
		for ( int i = 0; i < listsSize; i++ )
		{
			xld->pSessionMembers[xld->dwActualMemberCount].dwUserIndex	= userList[i];
			xld->pSessionMembers[xld->dwActualMemberCount].dwFlags		= 0;
			xld->dwActualMemberCount++;
			xld->dwAvailablePublicSlots--;
		}

		result = S_OK;
	}

	return result;
}

DWORD XSessionStart( HANDLE nshandle, int unused, void* xoverlapped )
{
	DWORD result = E_FAIL;

	XSESSION_LOCAL_DETAILS * xld = (XSESSION_LOCAL_DETAILS *) nshandle;
	std::list<XSESSION_LOCAL_DETAILS *>::const_iterator it = std::find( gXSessions.begin(), gXSessions.end(), xld );
	if ( it != gXSessions.end() )
	{
		xld->eState = XSESSION_STATE_INGAME;
		result = ERROR_IO_PENDING;
	}

	return result;
}

DWORD XSessionWriteStats( HANDLE nshandle, const XUID xuid, DWORD numViews, const XSESSION_VIEW_PROPERTIES* pViews, XOVERLAPPED* pXOverlapped )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return 0;
}

DWORD XSessionFlushStats( HANDLE nshandle, XOVERLAPPED* pXOverlapped )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return 0;
}

DWORD XSessionEnd( HANDLE nshandle, void* a )
{
	DWORD result = E_FAIL;

	XSESSION_LOCAL_DETAILS * xld = (XSESSION_LOCAL_DETAILS *) nshandle;
	std::list<XSESSION_LOCAL_DETAILS *>::const_iterator it = std::find( gXSessions.begin(), gXSessions.end(), xld );
	if ( it != gXSessions.end() )
	{
		xld->eState = XSESSION_STATE_REPORTING;
		result = ERROR_IO_PENDING;
	}

	return result;
}

DWORD XSessionDelete( HANDLE nshandle, void* a )
{
	DWORD result = E_FAIL;

	XSESSION_LOCAL_DETAILS * xld = (XSESSION_LOCAL_DETAILS *) nshandle;
	std::list<XSESSION_LOCAL_DETAILS *>::iterator it = std::find( gXSessions.begin(), gXSessions.end(), xld );
	if ( it != gXSessions.end() )
	{
		delete [] xld->pSessionMembers;
		delete xld;

		gXSessions.erase( it );

		result = ERROR_IO_PENDING;
	}

	return result;
}

DWORD XSessionModify ( HANDLE hSession, DWORD dwFlags, DWORD dwMaxPublicSlots, DWORD dwMaxPrivateSlots, PXOVERLAPPED pXOverlapped )
{
	DWORD result = E_FAIL;
	XSESSION_LOCAL_DETAILS * xld = (XSESSION_LOCAL_DETAILS*) hSession;
	if ( xld )
	{
		std::list<XSESSION_LOCAL_DETAILS *>::iterator it = std::find( gXSessions.begin(), gXSessions.end(), xld );
		if ( it != gXSessions.end() )
		{
			xld->dwFlags			= dwFlags;
			xld->dwMaxPublicSlots	= dwMaxPublicSlots;
			xld->dwMaxPrivateSlots	= dwMaxPrivateSlots;

			result = ERROR_IO_PENDING;
		}
	}
	return result;
}

//

DWORD XSessionSearchEx( DWORD dwProcedureIndex, DWORD dwUserIndex, DWORD dwNumResults, DWORD dwNumUsers, WORD wNumProperties, WORD wNumContexts, PXUSER_PROPERTY pSearchProperties, PXUSER_CONTEXT pSearchContexts, DWORD* pcbResultsBuffer, PXSESSION_SEARCHRESULT_HEADER pSearchResults, PXOVERLAPPED pXOverlapped )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return 0;
}

DWORD XSessionGetDetails( HANDLE hSession, DWORD* pcbResultsBuffer, XSESSION_LOCAL_DETAILS* pSessionDetails, PXOVERLAPPED pXOverlapped )
{
	DWORD result = E_FAIL;

	XSESSION_LOCAL_DETAILS * xld = (XSESSION_LOCAL_DETAILS *) hSession;
	std::list<XSESSION_LOCAL_DETAILS *>::iterator it = std::find( gXSessions.begin(), gXSessions.end(), xld );
	if ( it != gXSessions.end() )
	{
		pSessionDetails->dwActualMemberCount		= xld->dwActualMemberCount;
		pSessionDetails->dwAvailablePrivateSlots	= xld->dwAvailablePrivateSlots;
		pSessionDetails->dwAvailablePublicSlots		= xld->dwAvailablePublicSlots;
		pSessionDetails->dwFlags					= xld->dwFlags;
		pSessionDetails->dwGameMode					= xld->dwGameMode;
		pSessionDetails->dwGameType					= xld->dwGameType;
		pSessionDetails->dwMaxPrivateSlots			= xld->dwMaxPrivateSlots;
		pSessionDetails->dwMaxPublicSlots			= xld->dwMaxPublicSlots;
		pSessionDetails->dwReturnedMemberCount		= xld->dwReturnedMemberCount;
		pSessionDetails->dwUserIndexHost			= xld->dwUserIndexHost;
		pSessionDetails->eState						= xld->eState;
		pSessionDetails->qwNonce					= xld->qwNonce;
		pSessionDetails->sessionInfo				= xld->sessionInfo;
		pSessionDetails->xnkidArbitration			= xld->xnkidArbitration;

	// point to existing, or copy?
		pSessionDetails->pSessionMembers			= xld->pSessionMembers;

		result = S_OK;
	}

	return result;
}

//