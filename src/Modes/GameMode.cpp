#include "stdafx.h"
#include "GameMode.h"
#include "UI\ChatPanel.h"
#include "XUI\Xui.h"

bool ShowFPS = true;
bool ShowVersion = true;

//-----------------------------------------------------------------------------

GameMode::GameMode()
{
	m_active = false;
}


GameMode::~GameMode()
{
}


void GameMode::Begin()
{
	m_active = true;
}


void GameMode::End()
{
	m_active = false;
}


void GameMode::Update()
{
	Chat.Update();
}

void GameMode::DrawWorld()
{
}

//-----------------------------------------------------------------------------

#ifndef RETAIL_BUILD

bool ShowTitleSafe = false;

void DrawTitleSafe()
{
	D3DDevice* device = Global.GetDevice();
	device->SetRenderState( D3DRS_ZENABLE, FALSE );
	device->SetRenderState( D3DRS_FILLMODE, D3DFILL_WIREFRAME);
 
	Viewport vport;
	device->GetViewport(&vport);

	D3DXMATRIX proj;
	D3DXMatrixOrthoOffCenterRH(&proj, (float)vport.X,(float)vport.Width, (float)vport.Y,(float)vport.Height, -1,1);
	XMMATRIX xproj;
	memcpy(&xproj, &proj, sizeof(proj));

	Camera3d camera;
	camera.SetViewMatrix( Matrix::Identity );
	camera.SetProjMatrix( xproj );

	static GameEffect TestEffect;
	if (!TestEffect.IsValid())
	{
		TestEffect.Load("Shaders\\unlit.bin");
	}

	CustomPrimitive* box = NULL;

	if (box == NULL)
	{
		box = new CustomPrimitive( &TestEffect, D3DPT_TRIANGLELIST, 9 );
		//box = new CustomPrimitive( &TestEffect, D3DPT_LINESTRIP, 4 );
		box->SetTexture("White","TextureSampler");

		for (int i=0; i<2; i++)
		{
			float TitleSafe = (i==0) ? 0.80f : 0.90f; // 90% of X and Y screen space

			float safeW = (float)vport.Width * TitleSafe;
			float safeH = (float)vport.Height * TitleSafe;

			float X0 = vport.Width/2 - safeW/2;
			float X1 = vport.Width/2 + safeW/2;

			float Y0 = vport.Height/2 - safeH/2;
			float Y1 = vport.Height/2 + safeH/2;

			box->BeginBuild();

			box->AddPoint(Vector3(X0,Y0,0));	box->AddUV(Vector2(0,0));
			box->AddPoint(Vector3(X1,Y0,0));	box->AddUV(Vector2(0,0));
			box->AddPoint(Vector3(X1,Y0+0.1f,0));	box->AddUV(Vector2(0,0));

			box->AddPoint(Vector3(X1,Y0,0));	box->AddUV(Vector2(0,0));
			box->AddPoint(Vector3(X1,Y1,0));	box->AddUV(Vector2(0,0));
			box->AddPoint(Vector3(X1+0.1f,Y1,0));	box->AddUV(Vector2(0,0));

			box->AddPoint(Vector3(X0,Y1,0));	box->AddUV(Vector2(0,0));
			box->AddPoint(Vector3(X1,Y1,0));	box->AddUV(Vector2(0,0));
			box->AddPoint(Vector3(X1,Y1+0.1f,0));	box->AddUV(Vector2(0,0));

			box->AddPoint(Vector3(X0,Y0,0));	box->AddUV(Vector2(0,0));
			box->AddPoint(Vector3(X0,Y1,0));	box->AddUV(Vector2(0,0));
			box->AddPoint(Vector3(X0+0.1f,Y1,0));	box->AddUV(Vector2(0,0));

			box->EndBuild();

			Matrix xform = Matrix::Identity;
			box->Draw( camera, &xform );
		}
	}

	device->SetRenderState( D3DRS_ZENABLE, TRUE );
	device->SetRenderState( D3DRS_FILLMODE, D3DFILL_SOLID);

	delete box;
	box = NULL;
}

#include "util\DebugChannel.h"

VOID RCmdShowSafe( int argc, char* argv[] )
{
	ShowTitleSafe = !ShowTitleSafe;
    
	if (ShowTitleSafe)
		DebugChannel.Printf("TitleSafe visible.\n");
	else
		DebugChannel.Printf("TitleSafe hidden.\n");
}

CONSOLE("ShowSafe", RCmdShowSafe, "toggle Title Safe Area display");

#endif

//-----------------------------------------------------------------------------

void GameMode::DrawUI()
{
	Xui.Update();
	Xui.Render();

	Chat.Draw();

#ifndef RETAIL_BUILD
	if (ShowTitleSafe)
	{
		DrawTitleSafe();
	}
#endif
}

//-----------------------------------------------------------------------------

D3DRECT TileRects[2] =
{
	{   0, 0,  640, 720 },
	{ 640, 0, 1280, 720 },
};

void GameMode::DrawFull()
{
	D3DDevice* device = Global.GetDevice();

/*
	static D3DTexture* m_FrontBufferTexture = NULL;
	static D3DTexture* m_SceneResolveTexture = NULL;
	static D3DTexture* m_TilingRenderTarget = NULL;

	if (m_FrontBufferTexture == NULL)
	{
		device->CreateTexture( 1280,720,
                                 1, 0,
                                 D3DFMT_LE_X8R8G8B8, 
                                 D3DPOOL_DEFAULT,
                                 &m_FrontBufferTexture, 
                                 NULL );
	}
	if (m_SceneResolveTexture == NULL)
	{
		device->CreateTexture( 1280,720, 
                                 1, 0,
                                 D3DFMT_X8R8G8B8, 
                                 D3DPOOL_DEFAULT,
                                 &m_SceneResolveTexture, 
                                 NULL );
	}

	DWORD dwTileWidth = XGNextMultiple( 640, GPU_EDRAM_TILE_WIDTH_2X );
	DWORD dwTileHeight = XGNextMultiple( 720, GPU_EDRAM_TILE_HEIGHT_2X );

    // Use custom EDRAM allocation to create the rendertargets.
    // The color rendertarget is placed at address 0 in EDRAM.
    D3DSURFACE_PARAMETERS SurfaceParams;
    memset(&SurfaceParams, 0, sizeof(D3DSURFACE_PARAMETERS));
    SurfaceParams.Base = 0;
    hr = device->CreateRenderTarget( dwTileWidth, dwTileHeight, 
                                           D3DFMT_A8R8G8B8,
                                           CurrentScenario.MSAAType, 
                                           0, FALSE,
                                           &m_TilingRenderTarget, 
                                           &SurfaceParams );

*/

#if 1
	// TODO: What buffers need clearing every frame?

	//Debug::Print( "vp %d %d\n", Global.GetMainViewport().Width, Global.GetMainViewport().Height );
	//Debug::Print( "bb %d %d\n", ATG::g_BackBufferWidth, ATG::g_BackBufferHeight );

	device->SetViewport( &Global.GetMainViewport() );
	device->Clear( 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_XRGB(0,0,0), 1.0f, 0 );
#else
    // Set our tiled render target.
    device->SetRenderTarget( 0, m_TilingRenderTarget );
    device->SetDepthStencilSurface( m_TilingDepthStencil );

    D3DVECTOR4 ClearColor = { 1, 0, 0, 0 };
	device->BeginTiling(0,_countof(TileRects),TileRects, &ClearColor, 1.0f, 0);
#endif


	if( SUCCEEDED( device->BeginScene() ) )
	{
		DrawWorld();
		DrawUI();

		device->EndScene();
	}

#if 1
	HRESULT hr = device->Present( NULL, NULL, NULL, NULL );
	if ( hr == D3DERR_DEVICELOST )
	{
		gApp->ResetDevice();
	}
#else
    device->EndTiling( D3DRESOLVE_RENDERTARGET0 | 
        D3DRESOLVE_ALLFRAGMENTS | 
        D3DRESOLVE_CLEARRENDERTARGET | 
        D3DRESOLVE_CLEARDEPTHSTENCIL, 
        NULL, m_SceneResolveTexture,
        &ClearColor, 1.0f, 0L, NULL );

    // Set the full screen rendertarget.
    device->SetRenderTarget( 0, m_pPostRenderTarget );
    device->SetDepthStencilSurface( NULL );

	// RENDER UI

    // Synchronize to presentation interval before the final resolve, so we do
    // not see tearing at 30Hz or 60Hz presentation intervals.
    device->SynchronizeToPresentationInterval();

    // Resolve the rendered scene back to the front buffer.
    device->Resolve( D3DRESOLVE_RENDERTARGET0 | D3DRESOLVE_CLEARRENDERTARGET,
        NULL,
        m_FrontBufferTexture,
        NULL,
        0, 0, 
        &ClearColor, 
        1.0f, 0, NULL );

    // Swap to the current front buffer, so we can see it on screen.
    device->Swap( m_FrontBufferTexture, NULL );
#endif
}
