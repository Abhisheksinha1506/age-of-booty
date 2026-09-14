//
// Pirates360.cpp
//
// (C) 2007 -- Certain Affinity
//

#include "stdafx.h"
#include "ATG\AtgUtil.h"
#include "ATG\AtgResource.h"
#include "Render\Camera3d.h"
#include "World\Tileset.h"
#include "Modes\GameMode.h"
#include "Modes\TitleMode.h"
#include "Modes\ViewMode.h"
#include "Modes\SplashScreenMode.h"
#include "Player\PlayerManager.h"
#include "Player\UserManager.h"
#include "Player\AICharacter.h"
#include "Player\Adventure.h"
#include "ParticleSystem\ParticleManager.h"
#include "UI\ChatPanel.h"
#include "UI\StringTable.h"
#include "UI\Input.h"
#include "Util\DebugChannel.h"
#include "Util\Timing.h"
#include "Util\FileLoader.h"
#include "Util\FilePreloader.h"
#include "Util\String.h"
#include "Live\MatchmakingConfig.h"
#include "Live\Voice.h"
#include <Gamespy\common\gsAvailable.h>
#include "World\World.h"
#include "Age of Booty.h"

#include "Version.h" // define VersionId

#ifdef _DEBUG
	#define BUILD_TYPE L"(debug)"
#else
	#define BUILD_TYPE L"(release)"
#endif

const WCHAR* GetVersionString()
{
#ifdef RETAIL_BUILD

	return StringTable::Lookup(IDS_VERSION_NUMBER);

#else // detailed description for development
	static String<128> buffer;
	const WCHAR* ver = VersionId;
	if (ver[0] == L'#') // Local build vs. build machine?
	{
		buffer.Set( __DATE__ );
		buffer.Append( L" " );
		buffer.Append( BUILD_TYPE );
		buffer.Append( L" " );
		String<6> time; // HH:MM\0
		time.Set( __TIME__ ); // Note: this only updates when you do a clean rebuild?
		buffer.Append( time );
	}
	else
	{
		buffer.Set( ver );
	}
	return buffer;
#endif
}

// returns a unique 32-bit value to identify this build
unsigned GetVersionId()
{
	static unsigned version = 0;
	if (version == 0)
	{
		const WCHAR* ptr = GetVersionString();
		int sz = wcslen( ptr );
		version = CRC32( (const char*)ptr, sz*2 );
	}
	return version;
}

//-------------------------------------------------------------------------------------

struct PirateGame : ATG::Application
{
	virtual ~PirateGame();
    virtual HRESULT Initialize();
    virtual HRESULT Update();
    virtual HRESULT Render();

private:
	void __fastcall FinalizeInit();

	void	ClearNonRepeatingKeys();
};

//-------------------------------------------------------------------------------------

// (TCR #022) Break initializaion work into multiple pieces to prevent long blocking frames
struct FinalizeInitTask : BaseTask
{
	unsigned m_state;
public:
	FinalizeInitTask()
	{
		m_state = 0;
	}
	virtual void Perform()
	{
		TickTimer ticks;
		ticks.Start();
		const char* tick_text = "FinalizeInit";
		HRESULT hr;
		switch (m_state)
		{
		case 0: // 7 ms
			// initialize audio before xui (xui depends on audio)
			Audio.Instance.Initialize();
			// Initialize user-interface files
			hr = Xui.Init( &ATG::Application::m_d3dpp );
			if( FAILED(hr) )
			{
				ERROR( "Xui Failed to initialize" );
			}
		    Input.Initialize();
			FileLoader.Startup();
			tick_text = "Finalize: XUI initialize";
			break;
		case 1: // 27 ms
			hr = Global.GlobalInitializeFileIO();
			if (FAILED(hr))
			{
				ERROR( "Global class failed to initialize." );
			}
		// THIS NEEDS TO HAPPEN post- Global.GlobalInitializeFileIO() in order to
		// share textures
			Xui.SetPackage( XUI_XZP_FILE );
			tick_text = "Finalize: Resource Files";
			break;
		case 2: // 0 ms
			MapManager.Search();
			tick_text = "Finalize: Map Search";
			break;
		case 3: // 10 ms
			DebugChannel.Startup();
			StringTable::Startup();
			// can't register custom xui fonts until StringTable is available (that's where they are specified)
			Xui.RegisterCustomFonts();
			Team::Initialize();
			tick_text = "Finalize: String Table";
			break;
		case 4: // 38 ms
			hr = ParticleManager.Startup();
			if (FAILED(hr))
			{
				ERROR( "Particle Manager failed to start" );
			}
			tick_text = "Finalize: Particles";
			break;
		case 5: // 15 ms
			if( Config.Load( CONFIG_TXT_FILE ) == false )
			{
				WARNING( "Failed to load Config.txt" );
				Global.DirtyDiscError();
			}
			// Create meshes (vertex and index buffers) for the models
			Tileset.Load();
			AICharacterManager::Load();
			PlayerManager.InitPlayers();
			tick_text = "Finalize: Tileset";
			break;
		case 6: // 0 ms
			SetSuccess();
			break;
		}
		m_state++;
		ticks.Stop( tick_text );
	}
	virtual void TaskFinish()
	{
	}
	virtual void TaskFailed()
	{
	}
};
void PirateGame::FinalizeInit()
{
	TaskManager.AddTask( new FinalizeInitTask() );
}

//-------------------------------------------------------------------------------------
// Name: Initialize()
// Desc: Creates the scene.  First we compile our shaders. For the final version
//       of a game, you should store the shaders in binary form; don't call 
//       D3DXCompileShader at runtime. Next, we declare the format of our 
//       vertices, and then create a vertex buffer. The vertex buffer is basically
//       just a chunk of memory that holds vertices. After creating it, we must 
//       Lock()/Unlock() it to fill it. Finally, we set up our world, projection,
//       and view matrices.
//-------------------------------------------------------------------------------------
HRESULT PirateGame::Initialize()
{
	// Xbox LIVE and network init ---------------------------------------------
	TickTimer ticks;
	ticks.Start();
	UserManager.Startup();

	XUID xuid;
	XUserGetXUID( 0, &xuid );
	
	UserData * userData = UserManager.GetUser( 0 );
	if ( userData )
	{
		//userData->SetXuid( xuid );
		userData->GetProfileSettings()->SetEulaPreference( EulaPreference::AlwaysAccept );
	}

	Network.Initialize();
	ticks.Stop("Network initialize");

	// Does non-file i/o related initialization 
	Global.GlobalInitialize();


	Chat.Initialize();
	Chat.SetPos( 40, 40, 0, 0 );
	// Start game in Splash Screen mode
	Global.ChangeGameMode( SplashScreenMode::StaticClassId() );

	// Create resource file loading thread and start loading...
	Functor<PirateGame> callback( this, &PirateGame::FinalizeInit );
	FilePreloader.Start( callback );

	return S_OK;
}

//-------------------------------------------------------------------------------------

PirateGame::~PirateGame()
{
	AICharacterManager::Unload();
}


//-------------------------------------------------------------------------------------
// Name: Update()
// Desc: Updates the world for the next frame
//-------------------------------------------------------------------------------------

_CrtMemState memState0;
_CrtMemState memState1;
_CrtMemState diffState;
int memStateRecorded = -1;
bool recordMemState = false;

HRESULT PirateGame::Update()
{
	if ( recordMemState )
	{
		memStateRecorded++;
		if ( memStateRecorded == 0 )
		{
			_CrtMemCheckpoint( &memState0 );
		}
		else if ( memStateRecorded == 1 )
		{
			_CrtMemCheckpoint( &memState1 );
		}
		else
		{
			_CrtMemDifference( &diffState, &memState0, &memState1 );

			int dummy = 1;
		
			recordMemState = false;	
		}
	}

	PERF_TIMING( "Update" );

	// When the game is transitioning between modes, it is done slowly over the course of a few frames.
	// No other updating occurs during these transition frames.
	// This to help satisfy TCR #022 and smooth UI updates.
	if (Global.IsTransition())
	{
		Global.UpdateTransition();
		return S_OK;
	}

	//TickTimer ticks;
	//ticks.Start();

	Network.Update();

	Global.GetTimer().MarkFrame();
	float time = (float)Global.GetTimer().GetAppTime();

	Global.Update();
	DebugChannel.HandleCommands();

	// read all game pads
	ATG::Input::GetInput();
	Input.Update();

	Timing.Update(); // handle periodic callbacks

	//ticks.Stop("FRAME");

	// Update the current GameMode
	GameMode* mode = Global.GetActiveMode();
	if (mode != NULL)
	{
		mode->Update();
	}

	Network.PostUpdate();

	if (!Game.IsPaused())
	{
		ParticleManager.Update( Global.GetDT() );
	}

	// Todo: limit calls per second? (20fps vs. 60fps)
	Audio.Instance.Update();

	if ( 0 )
	{
		WCHAR * frameRate = Global.GetTimer().GetFrameRate();
		std::wstring wFPS( frameRate );
		std::string FPS( wFPS.begin(), wFPS.end() );
		Debug::Print( "%s\n", FPS.c_str() );
	}

#if 0
	TickTimer ticks;
	ticks.Start();
	HANDLE heap = GetProcessHeap();
	BOOL ok = HeapValidate( heap, 0, NULL);
	ASSERT(ok);
	ticks.Stop("HeapValidate");
#endif


	ClearNonRepeatingKeys();

	return S_OK;
}

//

void	PirateGame::ClearNonRepeatingKeys()
{
	bool	xinputGamepadRightThumb( false );
	if ( g_wPressedButtons & XINPUT_GAMEPAD_RIGHT_THUMB )
	{
		xinputGamepadRightThumb = true;
	}

	g_wPressedButtons = 0;

	if ( xinputGamepadRightThumb )
	{
		g_wPressedButtons |= XINPUT_GAMEPAD_RIGHT_THUMB;
	}

	// clear left trigger
	g_bPressedLeftTrigger = false;
	g_bPressedRightTrigger = false;
}

//

void HandleDeviceLost( void )
{

}

//-------------------------------------------------------------------------------------
// Name: Render()
// Desc: Draws the scene
//-------------------------------------------------------------------------------------

//

HRESULT PirateGame::Render()
{
	PERF_TIMING( "Render" );

	// Display the current GameMode
	GameMode *mode = Global.GetActiveMode();
	if (mode != NULL)
	{
	// check for device lost.
		HRESULT hr = Global.GetDevice()->TestCooperativeLevel();
		if ( hr == D3DERR_DEVICELOST || hr == D3DERR_DEVICENOTRESET )
		{
			ResetDevice();
		}

		mode->DrawFull();
	}
	else // mode transition
	{
	/*
		// TCR #022
		// Re-render the same front buffer scene.
		// This is required for the Xbox UI to draw smoothly.
		D3DDevice* device = Global.GetDevice();
		D3DTexture* front = NULL;
		device->GetFrontBuffer( &front );
		device->SynchronizeToPresentationInterval();
		device->Swap( front, NULL );
	*/
	}

#if 0 // Help debug frame timing
	static float lastTime = 0;
	float curTime = Global.GetTime();
	float delta = curTime - lastTime;
	const char* fmt = (delta < 0.067f) ? "-----------------------FRAME @ %0.3f (%0.3f)\n" : "-----------------------FRAME @ %0.3f <(%0.3f)>\n";
	Debug::Print( fmt, curTime, curTime-lastTime );
	lastTime = curTime;
#endif

	return S_OK;
}

//-------------------------------------------------------------------------------------
// Name: main()
// Desc: The application's entry point
//-------------------------------------------------------------------------------------
/*
void __cdecl main()
{
    PirateGame atgApp;
	ATG::GetVideoSettings( &atgApp.m_d3dpp.BackBufferWidth, &atgApp.m_d3dpp.BackBufferHeight, &atgApp.m_Widescreen );
#if 0 // makes HUD text un-readable
	if (atgApp.m_d3dpp.BackBufferWidth == 640)
	{
		// Anti-aliasing
		atgApp.m_d3dpp.BackBufferWidth = 640*2;
		atgApp.m_d3dpp.BackBufferHeight = 480*2;
	}
#endif
    atgApp.Run();
}
*/
XUserStruct g_XUserData[MAX_USER_INDEX];

HINSTANCE g_hInstance = 0;
HWND g_hWnd = 0;

short g_KeyLX = 0;
short g_KeyLY = 0;
short g_KeyRX = 0;
short g_KeyRY = 0;

WORD  g_wPressedButtons = 0;
WORD  g_wPressedKeyCode = 0;

bool  g_bPressedLeftTrigger = false;
bool  g_bPressedRightTrigger = false;

int	  g_prevMouseX = 0;
int   g_prevMouseY = 0;
int   g_curMouseX = 0;
int   g_curMouseY = 0;

short g_MouseLX = 0;
short g_MouseLY = 0;

bool gQuit = false;

ATG::Application * gApp = NULL;

//

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	int wmId, wmEvent;
	PAINTSTRUCT ps;
	HDC hdc;
	static char sAnsiChar[3];

	switch (message) 
	{
		case WM_ACTIVATE:
			{
				static bool sActivationState = false;
				bool active = LOWORD(wParam) != 0;
				bool minimized = HIWORD(wParam) != 0;

				if ( minimized )
				{
					if ( !Game.IsPaused() )
						Game.Pause( GameClass::PauseReason::WindowMinimize );
				}
				else
				{
					if ( Game.IsPaused() )
						Game.Resume( GameClass::PauseReason::WindowMinimize );
				}

				// we only handle activation when we're not minimized.
				bool willActivate = active && !minimized;

				::ShowCursor( !willActivate );
			
				sActivationState = willActivate;
				
				return DefWindowProc(hWnd, message, wParam, lParam);
			}
			break;
		
		case WM_SYSKEYDOWN:
			if ( wParam == VK_RETURN )
			{
				gApp->ToggleFullscreen();
			}
			else
			{
				return DefWindowProc(hWnd, message, wParam, lParam );
			}
			break;

		case WM_KEYDOWN:
			{
				ProcessKeyDownEvent( wParam, lParam );
			}
			break;

		
		case WM_KEYUP:
			{
				ProcessKeyUpEvent( wParam, lParam );
			}
			break;

		
		case WM_INPUTLANGCHANGE:

			return DefWindowProc(hWnd,message,wParam,lParam);


		case WM_IME_CHAR:
			{		
				sAnsiChar[1] = LOBYTE((WORD)wParam);
				sAnsiChar[0] = HIBYTE((WORD)wParam);
				sAnsiChar[2] = '\0';
		
				//int count = MultiByteToWideChar(gCurrentCodePage, MB_ERR_INVALID_CHARS, sAnsiChar, sizeof(sAnsiChar), temp, 10); // (LPWSTR) &event.mCharCode, 10) ;
			}
			break;

		case WM_IME_STARTCOMPOSITION:
			{
			}
			break;

		case WM_IME_ENDCOMPOSITION:
			{
			}
		break;


		case WM_CHAR:
			{
				sAnsiChar[2] = '\0';
				sAnsiChar[1] = '\0';
				sAnsiChar[0] = LOBYTE((WORD) wParam) ;

				ProcessCharEvent( wParam, lParam );
				// convert to unicode.
//				MultiByteToWideChar(gCurrentCodePage, 0, sAnsiChar, -1, (LPWSTR) &event.mCharCode, 1) ;
			}
			break;

		case WM_INPUTLANGCHANGEREQUEST:
			return 0L;
			break;

		//
		// All mouse events get processed by the same function
		//
		case WM_LBUTTONDOWN:
			g_wPressedButtons |= XINPUT_GAMEPAD_A;
			ProcessMouseEvent( hWnd, message, wParam, lParam );
			break;
		case WM_LBUTTONUP:
			g_wPressedButtons &= ~XINPUT_GAMEPAD_A;
			ProcessMouseEvent( hWnd, message, wParam, lParam );
			break;
		case WM_MBUTTONDOWN:
			g_wPressedButtons |= XINPUT_GAMEPAD_RIGHT_THUMB;
			ProcessMouseEvent( hWnd, message, wParam, lParam );
			break;
		case WM_MBUTTONUP:
			g_wPressedButtons &= ~XINPUT_GAMEPAD_RIGHT_THUMB;
			ProcessMouseEvent( hWnd, message, wParam, lParam );
			break;
		case WM_LBUTTONDBLCLK:
		case WM_MBUTTONDBLCLK:
		case WM_RBUTTONDOWN:
			g_wPressedButtons |= XINPUT_GAMEPAD_Y;
			ProcessMouseEvent( hWnd, message, wParam, lParam );
		case WM_RBUTTONUP:
			//g_wPressedButtons &= ~XINPUT_GAMEPAD_Y;
			//ProcessMouseEvent( hWnd, message, wParam, lParam );
		case WM_RBUTTONDBLCLK:
		case WM_MOUSEMOVE:
		case WM_MOUSELEAVE:
		case WM_MOUSEHOVER:
		case WM_MOUSEWHEEL:
			ProcessMouseEvent(hWnd, message, wParam, lParam);
			break;

		case WM_COMMAND:
			wmId    = LOWORD(wParam); 
			wmEvent = HIWORD(wParam); 
		/*
			// Parse the menu selections:
			switch (wmId)
			{
				case IDM_ABOUT:
					DialogBox(gInstance, (LPCTSTR)IDD_ABOUTBOX, hWnd, (DLGPROC)About);
					break;

				case IDM_EXIT:
					application->Quit();
					break;

				default:
				   return DefWindowProc(hWnd, message, wParam, lParam);
			}
		*/
			break;

		case WM_PAINT:
			{
				hdc = BeginPaint(hWnd, &ps);
				
				RECT r;
				r = ps.rcPaint;

			// if we're in splash screen mode, need to tell DirectShow to repaint.
				GameMode * mode = Global.GetActiveMode();
				if ( mode && mode->GetClassId() == SplashScreenMode::StaticClassId() )
				{
					SplashScreenMode * ssm = (SplashScreenMode *) mode;
					ssm->ForceVideoPaint( hWnd, hdc );
				}

				EndPaint(hWnd, &ps);
			}
			break;
	
		case WM_HOTKEY:
			{
			}
			break;

		case WM_CLOSE:
			gQuit = true;
			break;

		case WM_DESTROY:
			PostQuitMessage(0);
			break;

		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
	}

	return 0;
}

//

void EnableFPUExceptions(void)
{
// ENABLE FPU Exceptions for testing
	int cw = _controlfp( 0,0 );

// Set the exception masks OFF, turn exceptions on.
	cw &=~(_EM_OVERFLOW|_EM_ZERODIVIDE|_EM_DENORMAL|_EM_INVALID);

// Set the control word.
	_controlfp( cw, MCW_EM );
}
void DisableFPUExceptions(void)
{
// DISABLE FPU Exceptions for testing
	int cw = _controlfp( 0,0 );

// Set the exception masks OFF, turn exceptions on.
	cw |= (_EM_OVERFLOW|_EM_ZERODIVIDE|_EM_DENORMAL|_EM_INVALID);

// Set the control word.
	_controlfp( cw, MCW_EM );
}

//

int gGameTCPPort = 2300;
int gBroadcastUDPPort = 2301;

//

LONG WINAPI Pirates360ExceptionHandler( LPEXCEPTION_POINTERS ep );

//

int WinMain( HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd )
{
#ifndef NDEBUG
	EnableFPUExceptions();
#endif

	SetUnhandledExceptionFilter( Pirates360ExceptionHandler );

	g_hInstance = hInstance;

	WNDCLASSEX wcex;

	wcex.cbSize = sizeof(WNDCLASSEX); 

	wcex.style			= CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc	= (WNDPROC)WndProc;
	wcex.cbClsExtra		= 0;
	wcex.cbWndExtra		= 0;
	wcex.hInstance		= hInstance;
	wcex.hIcon			= (HICON)LoadImage(hInstance, (LPCTSTR)ID_ICON, IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
	wcex.hCursor		= LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground	= (HBRUSH)(COLOR_WINDOW+1);
	wcex.lpszMenuName	= NULL;//(LPCSTR)IDC_JBSHELL;
	wcex.lpszClassName	= "AgeOfBootyWNDClass";
	wcex.hIconSm		= (HICON)LoadImage(wcex.hInstance, (LPCTSTR)ID_ICON, IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR);

	RegisterClassEx(&wcex);


	// need to try and guess the correct width and height here
	// for now, we guessed 1024 && 768
	int sx = GetSystemMetrics( SM_CXSCREEN );
	int sy = GetSystemMetrics( SM_CYSCREEN );

	// preferred configuration
	int width = 1280;
	int height = 720;
	ATG::g_Widescreen = TRUE;

	if ( sx <= 1280 && sx > 1152 )
	{
		width = 1152;
		height = 720;
		ATG::g_Widescreen = TRUE;
	}
	else if ( sx <= 1152 )
	{
		width = 1024;
		height = 768;
	
		// if not 16:9 or 16:10 aspect ratio, not widescreen
		ATG::g_Widescreen = FALSE;
	}
	
	// tell the global so directx can create the proper sized surface
	// also, so that scaling on gui elements can be made to work
	ATG::g_BackBufferWidth = width;
	ATG::g_BackBufferHeight = height;

	DWORD windowWidth  = width  +  GetSystemMetrics(SM_CXFIXEDFRAME) * 2;
	DWORD windowHeight = height + (GetSystemMetrics(SM_CYFIXEDFRAME) * 2) + GetSystemMetrics(SM_CYMENU);

	g_hWnd = CreateWindowEx( 0, "AgeOfBootyWNDClass", "Age of Booty", WS_POPUP | WS_SYSMENU | WS_CAPTION | WS_MINIMIZEBOX, CW_USEDEFAULT, CW_USEDEFAULT, windowWidth, windowHeight, NULL, NULL, g_hInstance, 0 );

	ShowWindow(g_hWnd, nShowCmd);
	UpdateWindow(g_hWnd);

	ShowCursor( TRUE );

	CoInitialize( NULL );

// check for command line switches
	if ( lpCmdLine && strlen( lpCmdLine ) > 0 )
	{
		if ( ( lpCmdLine[0] == '-' ) && ( lpCmdLine[1] == 'a' ) )
		{
			AudioClass::Enable		= false;
			AudioClass::AllowEnable = false;
		}
		else if ( ( lpCmdLine[0] == '-' ) && ( lpCmdLine[1] == 'v' ) )
		{
			VoiceClass::Enable = false;
		}
	}

	FILE * fPort = fopen( "port.txt", "rt" );
	if ( fPort )
	{
		int port = -1;

		fscanf( fPort, "%d\n", &port );
		if ( port > 0 )
		{
			gGameTCPPort = port;
		}
		port = -1;
		fscanf( fPort, "%d\n", &port );
		if ( port > 0 )
		{
			gBroadcastUDPPort = port;
		}

		fclose( fPort );
	}

	memset( g_XUserData, 0, sizeof(g_XUserData) );

	PirateGame atgApp;
	gApp = &atgApp;

	atgApp.Run();

	FileLoader.Shutdown();

	World.Shutdown();
	Network.Shutdown();

	return 0;
}

//


#include <dbghelp.h>
#include <io.h>
#pragma comment( lib, "dbghelp.lib" )

//

void CreateMiniDump( EXCEPTION_POINTERS* pep ) 
{
// find unique filename
	char filename[256];
	int fileIndex = 0;
	do
	{

		sprintf( filename, "aob%05d.dmp", fileIndex++ );

	} while ( _access( filename, 0 ) != -1 );

	HANDLE hFile = CreateFile( filename, GENERIC_READ | GENERIC_WRITE, 
	0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL ); 

	if( ( hFile != NULL ) && ( hFile != INVALID_HANDLE_VALUE ) ) 
	{
	// Create the minidump 

		MINIDUMP_EXCEPTION_INFORMATION mdei; 

		mdei.ThreadId           = GetCurrentThreadId(); 
		mdei.ExceptionPointers  = pep; 
		mdei.ClientPointers     = FALSE; 

		MINIDUMP_TYPE mdt       = MiniDumpNormal; 

		BOOL rv = MiniDumpWriteDump( GetCurrentProcess(), GetCurrentProcessId(), 
		  hFile, mdt, (pep != 0) ? &mdei : 0, 0, 0 ); 

		if( !rv ) 
		{
		  _tprintf( _T("MiniDumpWriteDump failed. Error: %u \n"), GetLastError() ); 
		}
		else 
		{
		  _tprintf( _T("Minidump created.\n") ); 
		}

	// Close the file 

		CloseHandle( hFile ); 
	}
	else 
	{
		_tprintf( _T("CreateFile failed. Error: %u \n"), GetLastError() ); 
	}
}

//

LONG WINAPI Pirates360ExceptionHandler( LPEXCEPTION_POINTERS ep )
{
	CreateMiniDump( ep );

	return EXCEPTION_EXECUTE_HANDLER;
}

//

void Debug::Print(const char* strFormat, ...)
{
#if defined(DEBUG_OUTPUT_ENABLED)
	va_list pArgList;
	va_start( pArgList, strFormat );
	CHAR str[1024];
	vsnprintf_s( str, _countof(str), _TRUNCATE, strFormat, pArgList );
	OutputDebugStringA( str );
	va_end( pArgList );


// TEMP HACK
#ifdef _DEBUG
	if ( str[0] == 'M' && str[1] == 'P' )
	{
		std::string s( str );
		std::wstring text( s.begin(), s.end() );
		Chat.AddLine( text, 0xffffffff );
	}
#endif

#endif //DEBUG_OUTPUT_ENABLED
}

//