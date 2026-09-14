//--------------------------------------------------------------------------------------
// AtgApp.cpp
//
// Application class for samples
//
// Xbox Advanced Technology Group.
// Copyright (C) Microsoft Corporation. All rights reserved.
//--------------------------------------------------------------------------------------
#include "stdafx.h"
#include <limits.h>
#include "AtgApp.h"
#include "AtgUtil.h"
#include "XUI\XuiLayer.h"
#include "Render\Water.h"

// Ignore warning about "unused" pD3D variable
#pragma warning( disable: 4189 )

extern bool gQuit;

namespace ATG
{

//--------------------------------------------------------------------------------------
// Globals
//--------------------------------------------------------------------------------------

// Global access to the main D3D device
D3DDevice*            g_pd3dDevice = NULL;
BOOL                  g_Widescreen = FALSE;

int					  g_BackBufferWidth = 1280;
int					  g_BackBufferHeight = 720;

// Private access to the main D3D device
D3DDevice*            Application::m_pd3dDevice = NULL;

// The device-creation presentation params with reasonable defaults
D3DPRESENT_PARAMETERS Application::m_d3dpp = 
{
    640,                // BackBufferWidth;
    480,                // BackBufferHeight;
    D3DFMT_A8R8G8B8,    // BackBufferFormat;
    1,                  // BackBufferCount;
    D3DMULTISAMPLE_NONE,// MultiSampleType;
    0,                  // MultiSampleQuality;
    D3DSWAPEFFECT_DISCARD, // SwapEffect;
    NULL,               // hDeviceWindow;
    FALSE,              // Windowed;
    TRUE,               // EnableAutoDepthStencil;
    D3DFMT_D24S8,       // AutoDepthStencilFormat;
    0,                  // Flags;
    0,                  // FullScreen_RefreshRateInHz;
    D3DPRESENT_INTERVAL_IMMEDIATE, // FullScreen_PresentationInterval;
};

// Extra flags to use at Direct3D device creation time
DWORD                 Application::m_dwDeviceCreationFlags = 0;

// Flag to say whether we're in a widescreen mode or not
BOOL                  Application::m_Widescreen = false;
BOOL				  Application::m_Fullscreen = false;
BOOL				  Application::m_LowDetail = false;

Application::~Application(void)
{
	g_pd3dDevice->Release();
}

//--------------------------------------------------------------------------------------
// Name: Run()
// Desc: Creates the D3D device, calls Initialize() and enters an infinite loop
//       calling Update() and Render()
//--------------------------------------------------------------------------------------

LPDIRECT3D9 g_pD3D = NULL;

VOID Application::Run()
{
    HRESULT hr;

    // Create Direct3D
    LPDIRECT3D9 pD3D = Direct3DCreate9( D3D_SDK_VERSION );
	g_pD3D = pD3D;
	


	UINT nAdapters = pD3D->GetAdapterCount();
	D3DCAPS9 caps;
	pD3D->GetDeviceCaps( D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &caps );

	D3DDISPLAYMODE displayMode;
	pD3D->GetAdapterDisplayMode( D3DADAPTER_DEFAULT, &displayMode );

	m_d3dpp.BackBufferFormat = displayMode.Format;
	m_d3dpp.BackBufferWidth	= g_BackBufferWidth;
	m_d3dpp.BackBufferHeight = g_BackBufferHeight;
	m_d3dpp.Windowed = 1;
	m_d3dpp.hDeviceWindow = g_hWnd;
	m_d3dpp.PresentationInterval = 0;

// HACK FOR SHADER DEBUGGING
	m_dwDeviceCreationFlags = D3DCREATE_HARDWARE_VERTEXPROCESSING;
	//m_dwDeviceCreationFlags = D3DCREATE_SOFTWARE_VERTEXPROCESSING;

    // Create the D3D device
    if( FAILED( hr = pD3D->CreateDevice( D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, g_hWnd, 
                                         m_dwDeviceCreationFlags, 
                                         &m_d3dpp, (::D3DDevice**)&m_pd3dDevice ) ) )
    {
        ATG_PrintError( "Could not create D3D device!\n" );
        DebugBreak();
    }

	m_pd3dDevice->SetRenderState( D3DRS_LIGHTING, FALSE );


	// make sure widescreen variable is set correctly since no longer make a call
	// to ATG::GetVideoSettings
	if ( m_d3dpp.BackBufferWidth == 1280 || m_d3dpp.BackBufferWidth == 1152 )
	{
		m_Widescreen = TRUE;
	}
	else
	{
		m_Widescreen = FALSE;
	}

	// Allow global access to the device
    g_pd3dDevice = m_pd3dDevice;
	g_Widescreen = m_Widescreen;

    // Initialize the app's device-dependent objects
    if( FAILED( hr = Initialize() ) )
    {
        ATG_PrintError( "Call to Initialize() failed!\n" );
        DebugBreak();
    }

	MSG msg;
    // Run the game loop
	while ( !gQuit )
    {
		if( Global.SpewFrame )
		{
			SpewTimingData();
			Global.SpewFrame = false;
		}
		ResetTimingData();
		PERF_TIMING( "MainLoop" );

		if ( PeekMessage( &msg, NULL, 0, 0, PM_REMOVE ) )
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
		else
		{
			// Update the scene
			Update();

			// Render the scene
			Render();
		}
    }

	Global.GetResources().Destroy();

	m_pd3dDevice->Release();
	g_pD3D->Release();
}

//

void PreDeviceReset( void )
{
	std::list<GameEffect *>::iterator it = Global.AllGameEffects.begin();
	for ( ; it != Global.AllGameEffects.end(); ++it )
	{
		GameEffect * fx = *it;
		fx->PreDeviceReset();
	}

	Water.PreDeviceReset();
}

//

void PostDeviceReset( void )
{
	std::list<GameEffect *>::iterator it = Global.AllGameEffects.begin();
	for ( ; it != Global.AllGameEffects.end(); ++it )
	{
		GameEffect * fx = *it;
		fx->PostDeviceReset();
	}

	Water.PostDeviceReset();
}

//

LONG gWindowStyle = WS_POPUP|WS_SYSMENU|WS_CAPTION|WS_VISIBLE;
RECT gWindowRect, gClientRect;

// Make sure you pause any rendering

bool Application::ToggleLowDetail( void )
{


	m_LowDetail = !m_LowDetail;
	return true;
}

bool Application::ToggleFullscreen( void )
{
	//
	// TODO: 
	//
	// 1. call OnLostDevice() for all effects
	// 2. release render targets
	// 3. ?
	//
	PreDeviceReset();

    // Are we in windowed mode at the moment
    if(!m_Fullscreen)
    {
	// going to full screen
	// find appropriate video mode

	// For now, choose mode closest to 1280x720, highest refresh rate
	// Maybe should choose closest mode <= 1280 x 720?

		D3DDISPLAYMODE bestMode;
		unsigned bestSizeDelta = UINT_MAX;

		D3DFORMAT fmt = D3DFMT_X8R8G8B8;
		int nModes = g_pD3D->GetAdapterModeCount( D3DADAPTER_DEFAULT, fmt );
		for ( int i = 0; i < nModes; i++ )
		{
			D3DDISPLAYMODE dmode;
			g_pD3D->EnumAdapterModes( D3DADAPTER_DEFAULT, D3DFMT_X8R8G8B8, i, &dmode );
			
			unsigned dx = dmode.Width - ATG::g_BackBufferWidth;
			unsigned dy = dmode.Height - ATG::g_BackBufferHeight;

			unsigned sizeDelta = dx*dx + dy*dy;
			if ( sizeDelta < bestSizeDelta )
			{
				bestMode		= dmode;
				bestSizeDelta	= sizeDelta;
			}
			else if ( sizeDelta == bestSizeDelta )
			{
				if ( dmode.RefreshRate > bestMode.RefreshRate )
				{
					bestMode = dmode;
				}
			}
		}

		m_d3dpp.BackBufferWidth		= bestMode.Width;
		m_d3dpp.BackBufferHeight	= bestMode.Height;
		m_d3dpp.Windowed			= FALSE;

		RECT prevWindowRect;
		GetWindowRect( g_hWnd, &gWindowRect );
		GetClientRect( g_hWnd, &gClientRect );

        // Set the fullscreen mode style, clear menu if attached
        SetWindowLong(g_hWnd, GWL_STYLE, gWindowStyle);

		if(FAILED(ATG::g_pd3dDevice->Reset(&m_d3dpp)))
        {

            // Couldn't do the change, set things back
            SetWindowLong(g_hWnd, GWL_STYLE, gWindowStyle);

            // Set the window position
            SetWindowPos(g_hWnd, HWND_NOTOPMOST,
                         gWindowRect.left, gWindowRect.top,
                         (gWindowRect.right - gWindowRect.left),
                         (gWindowRect.bottom - gWindowRect.top),
                         SWP_SHOWWINDOW);

            return false;
		}

		ATG::g_BackBufferWidth	= m_d3dpp.BackBufferWidth;
		ATG::g_BackBufferHeight = m_d3dpp.BackBufferHeight;

		Debug::Print( "ToggleFullscreen switching to fullscreen backBufferWidth %d\n", m_d3dpp.BackBufferWidth );
		Debug::Print( "ToggleFullscreen switching to fullscreen backBufferHeight %d\n", m_d3dpp.BackBufferHeight );

        m_Fullscreen = true;
    }
    // We're in fullscreen mode at the moment
    else
    {
        // Set the windowed mode style, reset menu if needed
        SetWindowLong(g_hWnd, GWL_STYLE, gWindowStyle);

        // Set the Presentation Parameters, specifically

		m_d3dpp.Windowed = TRUE;
		m_d3dpp.BackBufferWidth = gClientRect.right - gClientRect.left;
		m_d3dpp.BackBufferHeight = gClientRect.bottom - gClientRect.top;

		Debug::Print( "ToggleFullscreen switching to windowed backBufferWidth %d\n", m_d3dpp.BackBufferWidth );
		Debug::Print( "ToggleFullscreen switching to windowed backBufferHeight %d\n", m_d3dpp.BackBufferHeight );

        // Other params ... upto you!!!

        // Reset D3D device
		if(FAILED(ATG::g_pd3dDevice->Reset(&m_d3dpp)))
            return false;

		ATG::g_BackBufferWidth	= m_d3dpp.BackBufferWidth;
		ATG::g_BackBufferHeight = m_d3dpp.BackBufferHeight;

        // Set the window position
        SetWindowPos(g_hWnd, HWND_NOTOPMOST,
                     gWindowRect.left, gWindowRect.top,
                     (gWindowRect.right - gWindowRect.left),
                     (gWindowRect.bottom - gWindowRect.top),
                     SWP_SHOWWINDOW);

        m_Fullscreen = false;
    }

	Global.SetViewportDim( ATG::g_BackBufferWidth, ATG::g_BackBufferHeight );

	PostDeviceReset();

    // Get new client rectangle
    //GetClientRect(m_hWnd, &ClientRect);

    return true;
}
// Unpause and start rendering

bool	Application::SwitchRes( int width, int height )
{
	PreDeviceReset();

    // Are we in windowed mode at the moment
    if(m_Fullscreen)
    {
	// going to full screen
	// find appropriate video mode

	// For now, choose mode closest to 1280x720, highest refresh rate
	// Maybe should choose closest mode <= 1280 x 720?

		D3DDISPLAYMODE bestMode;
		unsigned bestSizeDelta = UINT_MAX;

		D3DFORMAT fmt = D3DFMT_X8R8G8B8;
		int nModes = g_pD3D->GetAdapterModeCount( D3DADAPTER_DEFAULT, fmt );
		for ( int i = 0; i < nModes; i++ )
		{
			D3DDISPLAYMODE dmode;
			g_pD3D->EnumAdapterModes( D3DADAPTER_DEFAULT, D3DFMT_X8R8G8B8, i, &dmode );
			
			unsigned dx = dmode.Width - width;
			unsigned dy = dmode.Height - height;

			unsigned sizeDelta = dx*dx + dy*dy;
			if ( sizeDelta < bestSizeDelta )
			{
				bestMode		= dmode;
				bestSizeDelta	= sizeDelta;
			}
			else if ( sizeDelta == bestSizeDelta )
			{
				if ( dmode.RefreshRate > bestMode.RefreshRate )
				{
					bestMode = dmode;
				}
			}
		}

		m_d3dpp.BackBufferWidth		= bestMode.Width;
		m_d3dpp.BackBufferHeight	= bestMode.Height;
		m_d3dpp.Windowed			= FALSE;

		//RECT prevWindowRect;
		//GetWindowRect( g_hWnd, &gWindowRect );
		//GetClientRect( g_hWnd, &gClientRect );

        // Set the fullscreen mode style, clear menu if attached
        SetWindowLong(g_hWnd, GWL_STYLE, gWindowStyle);

		if(FAILED(ATG::g_pd3dDevice->Reset(&m_d3dpp)))
        {

            // Couldn't do the change, set things back
            SetWindowLong(g_hWnd, GWL_STYLE, gWindowStyle);

            // Set the window position
            SetWindowPos(g_hWnd, HWND_NOTOPMOST,
                         gWindowRect.left, gWindowRect.top,
                         (gWindowRect.right - gWindowRect.left),
                         (gWindowRect.bottom - gWindowRect.top),
                         SWP_SHOWWINDOW);

            return false;
		}

		ATG::g_BackBufferWidth	= m_d3dpp.BackBufferWidth;
		ATG::g_BackBufferHeight = m_d3dpp.BackBufferHeight;


		// setup gWindowRect and gClientRect in case we are toggling from fullscreen back to windowed
		ATG::g_Widescreen = TRUE;

		if ( ATG::g_BackBufferWidth <= 1280 && ATG::g_BackBufferWidth >= 1152 )
		{
			ATG::g_Widescreen = TRUE;
		}
		else if ( ATG::g_BackBufferWidth < 1152 )
		{
			ATG::g_Widescreen = FALSE;
		}


		gWindowRect.left = 0;
		gWindowRect.top = 0;
		gWindowRect.right = m_d3dpp.BackBufferWidth + GetSystemMetrics(SM_CXFIXEDFRAME) * 2;
		gWindowRect.bottom = m_d3dpp.BackBufferHeight + (GetSystemMetrics(SM_CYFIXEDFRAME) * 2) + GetSystemMetrics(SM_CYMENU);

		gClientRect.left = 0;
		gClientRect.top = 0;
		gClientRect.right = m_d3dpp.BackBufferWidth;
		gClientRect.bottom = m_d3dpp.BackBufferHeight;


		Debug::Print( "switchRes fullscreen backBufferWidth %d\n", m_d3dpp.BackBufferWidth );
		Debug::Print( "switchRes fullscreen backBufferHeight %d\n", m_d3dpp.BackBufferHeight );

        m_Fullscreen = true;
    }
    // We're in fullscreen mode at the moment
    else
    {
   
		//RECT prevWindowRect;
		//GetWindowRect( g_hWnd, &gWindowRect );
		//GetClientRect( g_hWnd, &gClientRect );

		
		// Set the windowed mode style, reset menu if needed
        SetWindowLong(g_hWnd, GWL_STYLE, gWindowStyle);

        // Set the Presentation Parameters, specifically

		m_d3dpp.Windowed = TRUE;
		m_d3dpp.BackBufferWidth = width;
		m_d3dpp.BackBufferHeight = height;

		Debug::Print( "backBufferWidth %d\n", m_d3dpp.BackBufferWidth );
		Debug::Print( "backBufferHeight %d\n", m_d3dpp.BackBufferHeight );

        // Other params ... upto you!!!

        // Reset D3D device
		if(FAILED(ATG::g_pd3dDevice->Reset(&m_d3dpp)))
            return false;

		ATG::g_BackBufferWidth	= m_d3dpp.BackBufferWidth;
		ATG::g_BackBufferHeight = m_d3dpp.BackBufferHeight;

		ATG::g_Widescreen = TRUE;

		if ( ATG::g_BackBufferWidth <= 1280 && ATG::g_BackBufferWidth >= 1152 )
		{
			ATG::g_Widescreen = TRUE;
		}
		else if ( ATG::g_BackBufferWidth < 1152 )
		{
			ATG::g_Widescreen = FALSE;
		}


		gWindowRect.left = 0;
		gWindowRect.top = 0;
		gWindowRect.right = width + GetSystemMetrics(SM_CXFIXEDFRAME) * 2;
		gWindowRect.bottom = height + (GetSystemMetrics(SM_CYFIXEDFRAME) * 2) + GetSystemMetrics(SM_CYMENU);

        // Set the window position
        SetWindowPos(g_hWnd, HWND_NOTOPMOST,
                     gWindowRect.left, gWindowRect.top,
                     (gWindowRect.right - gWindowRect.left),
                     (gWindowRect.bottom - gWindowRect.top),
                     SWP_SHOWWINDOW);


		GetClientRect( g_hWnd, &gClientRect );

		Debug::Print( "switchRes ClientRect %d %d %d %d\n", gClientRect.left, gClientRect.top,
			gClientRect.right, gClientRect.bottom );

        m_Fullscreen = false;
    }

	Global.SetViewportDim( ATG::g_BackBufferWidth, ATG::g_BackBufferHeight );

	PostDeviceReset();

    // Get new client rectangle
    //GetClientRect(m_hWnd, &ClientRect);

	// I believe this needs to be re-calculated when res-switch
	Xui.CalculateScalers();

    return true;
}


void Application::ResetDevice( void )
{
	PreDeviceReset();
	g_pd3dDevice->Reset( &m_d3dpp );
	PostDeviceReset();
}

} // namespace ATG

