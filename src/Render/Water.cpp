#include "stdafx.h"
#include "Water.h"
#include "Camera3d.h"
#include "Util\Plane.h"
#include "World\World.h"

// Singleton
WaterClass Water;

//-----------------------------------------------------------------------------

static float Border = 1800; // extra water edge around map tiles

static float waterHeight = 0.0f; // Y-coordinate

static GameEffect m_effect; // special effect file for water with reflections

// One shared target for reflection/refraction passes
//D3DSurface* m_renderTarget = NULL;
static D3DSurface* m_depthBuffer = NULL;

static D3DTexture* m_refractionMap = NULL;
static D3DTexture* m_reflectionMap = NULL;

static Matrix m_reflectionViewMatrix;

static D3DTexture* m_waterImage = NULL; // pirate face
static D3DTexture* m_hexImage = NULL;
static D3DTexture* m_hexEdgeImage = NULL;
static D3DTexture* m_waterBumpMap = NULL;

static D3DViewport m_origViewport;
static D3DSurface* m_origTarget = NULL;
static D3DSurface* m_origDepth = NULL;

static D3DVertexDeclaration* WaterVertexDecl = NULL;

static D3DVECTOR4 ClearColor( 0,0,0,0 );

static D3DXCOLOR White(1,1,1,1);

//-----------------------------------------------------------------------------

struct VertexPositionTexture
{
	Vector3 Position;
	Vector2 TexCoord;

	static D3DVERTEXELEMENT9* Elements()
	{
		static D3DVERTEXELEMENT9 decl[] = 
		{
			{ 0,  0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
			{ 0, 12, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
			D3DDECL_END()
		};
		return decl;
	}

	static D3DVertexDeclaration* GetVertexDecl(D3DDevice* device)
	{
		static D3DVertexDeclaration* decl = NULL;
		if (decl == NULL)
		{
			D3DVERTEXELEMENT9* elems = Elements();
			if( FAILED( device->CreateVertexDeclaration( elems, &decl ) ) )
			{
				ASSERT(0);
			}
		}
		return decl;
	}
};

	D3DVertexDeclaration* GetWaterVertexDecl()
	{
		if (WaterVertexDecl == NULL)
		{
			D3DDevice* device = Global.GetDevice();
			WaterVertexDecl = VertexPositionTexture::GetVertexDecl( device );
		}
		return WaterVertexDecl;
	}

//-----------------------------------------------------------------------------

Point GetTargetSize()
{
	// Note: the aspect ratio does not have to match the camera viewport.
	// It's okay to stretch/warp since it's used for a blurry reflection.

	int width = Global.RenderFlags.WaterDetailWidth;
	int height = Global.RenderFlags.WaterDetailHeight;

#ifdef _XBOX
	// Xbox EDRAM is allocated in 80x16 blocks for 1xMSAA
	// round up to full blocks so we're not wasting memory
	int rem = width % GPU_EDRAM_TILE_WIDTH_1X;
	if (rem > 0)
	{
		width += GPU_EDRAM_TILE_WIDTH_1X - rem;
	}
	rem = height % GPU_EDRAM_TILE_HEIGHT_1X;
	if (rem > 0)
	{
		height += GPU_EDRAM_TILE_HEIGHT_1X - rem;
	}
#endif

	return Point(width,height);
}

//-----------------------------------------------------------------------------

D3DSurface* WaterClass::CreateRenderTarget()
{
	D3DDevice* device = Global.GetDevice();

	D3DFORMAT format = D3DFMT_X8R8G8B8;

	D3DSurface* surface = NULL;

	Point size = GetTargetSize();

    if( FAILED( device->CreateRenderTarget( size.X, size.Y, format, D3DMULTISAMPLE_NONE,
                                                  0L, FALSE, &surface, NULL ) ) )
    {
        ERROR( "Could not create a render target for the font texture!\n" );
        return NULL;
    }
	return surface;
}

//-----------------------------------------------------------------------------

GameEffect WaterClass::s_mapEdgeEffect;

//

void WaterClass::Initialize()
{
	HRESULT hr;

	// Already initialized?
	if (m_effect.IsValid())
	{
		return;
	}

	D3DDevice* device = Global.GetDevice();

	if ( m_effect.IsValid() == false )
	{
		if (!m_effect.Load("Shaders\\water.bin")) // Blue.fx
		{
			FATAL("missing water effect file!");
		}
	}

	if (GetWaterVertexDecl() == NULL)
	{
		assert(0);
		return;
	}

	Point res = GetTargetSize();

	//m_renderTarget = CreateRenderTarget();

	assert(m_depthBuffer == NULL);
	hr = device->CreateDepthStencilSurface(res.X,res.Y, D3DFMT_D24S8, D3DMULTISAMPLE_NONE, 0, FALSE, &m_depthBuffer, NULL);
	assert(hr == S_OK);

	hr = device->CreateTexture(res.X, res.Y, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &m_reflectionMap, NULL);
	assert(hr == S_OK);
	hr = device->CreateTexture(res.X, res.Y, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &m_refractionMap, NULL);
	assert(hr == S_OK);

	m_waterImage = Global.GetResources().GetTexture("WaterImage");
	m_waterImage->AddRef();
	m_hexImage = Global.GetResources().GetTexture("HexGrid");
	m_hexImage->AddRef();
	m_waterBumpMap = Global.GetResources().GetTexture("WaterBump");
	m_waterBumpMap->AddRef();
	m_hexEdgeImage = Global.GetResources().GetTexture("HexGrid_EdgeOfMap");
    //SetUpWaterVertices();

	if ( s_mapEdgeEffect.IsValid() == false )
	{
		if (!s_mapEdgeEffect.Load("Shaders\\mapedge.bin"))
		{
			FATAL("missing cursor effect file!");
		}
	}

	m_mapEdgeHex = new CustomPrimitive( &s_mapEdgeEffect, D3DPT_TRIANGLEFAN, 8 );
	m_mapEdgeHex->SetTexture( "HexGrid_EdgeOfMap", "xTexture" );


#define HEX_WIDTH (100.0f)
#define HEX_HEIGHT (92.0f-4.0f)

	m_mapEdgeHex->BeginBuild();

	float u0 = 0.165f;
	float u1 = 0.835f;
	float v0 = 0.0f;
	float v1 = 1.0f;

	float umid0 = u0 + 0.5f * (0.5f - u0);
	float umid1 = 0.5f + 0.5f * ( u1 - 0.5f );

	float x[] = { 0.0f, -HEX_WIDTH, -0.5*HEX_WIDTH, 0.5*HEX_WIDTH, HEX_WIDTH, 0.5*HEX_WIDTH, -0.5*HEX_WIDTH, -HEX_WIDTH };
	float z[] = { 0.0f, 0.0f, -HEX_HEIGHT, -HEX_HEIGHT, 0.0f, HEX_HEIGHT, HEX_HEIGHT, 0.0f };
	float u[] = { 0.5f, u0, umid0, umid1, u1, umid1, umid0, u0 };
	float v[] = { 0.5f, 0.5f, v1, v1, 0.5f, v0, v0, 0.5f };

	for ( int i = 0; i < 8; i++ )
	{
		m_mapEdgeHex->AddPoint( Vector3( x[i], 0.5f, z[i] ) );
		m_mapEdgeHex->AddUV( Vector2( u[i], v[i] ) );
	}

	m_mapEdgeHex->EndBuild();


//Global.RenderFlags.WaterReflection = false;
//Global.RenderFlags.WaterRefraction = false;
}

//-----------------------------------------------------------------------------

void WaterClass::Release()
{
	// Todo: release all assets!

	if ( m_depthBuffer )
	{
		m_depthBuffer->Release();
		m_depthBuffer = NULL;
	}

	if ( m_refractionMap )
	{
		m_refractionMap->Release();
		m_refractionMap = NULL;
	}
	if (  m_reflectionMap )
	{
		m_reflectionMap->Release();
		m_reflectionMap = NULL;
	}
	if ( m_waterImage )
	{
		m_waterImage->Release();
		m_waterImage = NULL; // pirate face
	}
	if ( m_waterBumpMap )
	{
		m_waterBumpMap->Release();
		m_waterBumpMap = NULL;
	}

	if ( WaterVertexDecl )
	{
		WaterVertexDecl->Release();
		WaterVertexDecl = NULL;
	}

	if ( m_mapEdgeHex )
	{
		delete m_mapEdgeHex;
		m_mapEdgeHex = NULL;
	}
}

//-----------------------------------------------------------------------------

void PushRenderTarget(D3DSurface* newTarget)
{
	assert(m_origTarget == NULL);

	HRESULT hr;
	D3DDevice* device = Global.GetDevice();
	hr = device->GetViewport(&m_origViewport);
	assert(hr == S_OK);
	hr = device->GetRenderTarget(0, &m_origTarget);
	assert(hr == S_OK);
    hr = device->SetRenderTarget(0, newTarget);
	assert(hr == S_OK);

	D3DVIEWPORT9 vp;
	vp.X = 0;
	vp.Y = 0;
	vp.Width = Global.RenderFlags.WaterDetailWidth;
	vp.Height = Global.RenderFlags.WaterDetailHeight;
	vp.MinZ = 0.0f;
	vp.MaxZ = 1.0f;
	device->SetViewport( &vp );

	hr = device->GetDepthStencilSurface(&m_origDepth);
	assert(hr == S_OK);

	hr = device->SetDepthStencilSurface(m_depthBuffer);
	assert(hr == S_OK);
}

void PopRenderTarget()
{
	assert(m_origTarget != NULL);
	assert(m_origDepth != NULL);

	HRESULT hr;
	D3DDevice* device = Global.GetDevice();

	hr = device->SetDepthStencilSurface(m_origDepth);
	assert(hr == S_OK);
	m_origDepth->Release();

    hr = device->SetRenderTarget(0, m_origTarget);
	assert(hr == S_OK);
	m_origTarget->Release();
	hr = device->SetViewport(&m_origViewport);
	assert(hr == S_OK);

	m_origTarget = NULL;
}

//-----------------------------------------------------------------------------

void CheckResize()
{
#if 0 // Todo?
    // Change reflection target resolution if needed
    if (m_renderTarget->Width != Global.RenderFlags.WaterDetailRes)
    {
		m_reflectionRenderTarg->Release(); // Dispose();
        m_reflectionRenderTarg = CreateRenderTarget();
    }
#endif
}

//-----------------------------------------------------------------------------

byte sky_color[3] = { 32, 32, 100 };

Matrix WaterClass::ReflectionBegin(const Camera3d& camera)
{
	D3DDevice* device = Global.GetDevice();

	CheckResize();

    SetReflectionViewMatrix(camera);

	Vector3 planeNormalDirection = Vector3::UnitY;
    Vector4 planeCoefficients(planeNormalDirection, -waterHeight + 1.0f);

	Matrix camMatrix = m_reflectionViewMatrix * camera.ProjectionMatrix();
	Matrix invCamMatrix = Matrix::Invert(camMatrix);
	invCamMatrix = Matrix::Transpose(invCamMatrix);

	planeCoefficients = Vector4::Transform(planeCoefficients, invCamMatrix);
    Plane reflectionClipPlane( planeCoefficients );
	device->SetClipPlane(0, reflectionClipPlane.Pointer());
	device->SetRenderState(D3DRS_CLIPPLANEENABLE, D3DCLIPPLANE0);

    // device viewport gets changed by render target
	//PushRenderTarget( m_renderTarget );
	LPDIRECT3DSURFACE9 renderTarget;
	m_reflectionMap->GetSurfaceLevel( 0, &renderTarget );
	PushRenderTarget( renderTarget );

	renderTarget->Release();

	HRESULT hr;
    hr = device->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_XRGB(sky_color[0],sky_color[1],sky_color[2]), 1.0f, 0);
	assert(hr == S_OK);

    return m_reflectionViewMatrix;
}

void WaterClass::ReflectionEnd()
{
	HRESULT hr;
	D3DDevice* device = Global.GetDevice();

/*XXX
	// Todo: is resolve/clear faster?
    hr = device->Resolve( D3DRESOLVE_RENDERTARGET0, // | D3DRESOLVE_CLEARRENDERTARGET,
        NULL,
        m_reflectionMap,
        NULL,
        0, 0, 
        &ClearColor, 
        1.0f, 0, NULL );
	assert(hr == S_OK);
*/
	// Restore original render target
	PopRenderTarget();

	device->SetRenderState(D3DRS_CLIPPLANEENABLE, 0);
}

//-----------------------------------------------------------------------------

Matrix WaterClass::RefractionBegin(const Camera3d& camera)
{
	D3DDevice* device = Global.GetDevice();

#if 0 // Todo?
    // Change reflection target resolution if needed
    if (m_refractionRenderTarg->Width != Global.RenderFlags.WaterDetailRes)
    {
        m_refractionRenderTarg->Release(); //.Dispose();
        m_refractionRenderTarg = CreateRenderTarget();
    }
#endif

    Vector3 planeNormalDirection(0, -1, 0);
    //planeNormalDirection.Normalize();
    Vector4 planeCoefficients(planeNormalDirection, waterHeight + 5.0f);

	Matrix camMatrix = Matrix(camera.ViewMatrix()) * Matrix(camera.ProjectionMatrix());
	Matrix invCamMatrix = Matrix::Invert(camMatrix);
	invCamMatrix = Matrix::Transpose(invCamMatrix);

	planeCoefficients = Vector4::Transform(planeCoefficients, invCamMatrix);
    Plane refractionClipPlane(planeCoefficients);
	device->SetClipPlane(0, refractionClipPlane);
	device->SetRenderState(D3DRS_CLIPPLANEENABLE, D3DCLIPPLANE0);

    // device viewport gets changed by render target
	LPDIRECT3DSURFACE9 renderTarget = NULL;
	m_refractionMap->GetSurfaceLevel( 0 , &renderTarget );
	PushRenderTarget( renderTarget );

	renderTarget->Release();

	HRESULT hr;
    hr = device->Clear(0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_ARGB(0,0,1,0), 1.0f, 0);
	assert(hr == S_OK);

    return camera.ViewMatrixD3D();
}

void WaterClass::RefractionEnd()
{
	D3DDevice* device = Global.GetDevice();

/* XXX
	// Todo: is resolve/clear faster?
    device->Resolve( D3DRESOLVE_RENDERTARGET0, // | D3DRESOLVE_CLEARRENDERTARGET,
        NULL,
        m_refractionMap,
        NULL,
        0, 0, 
        NULL, //&ClearColor, 
        1.0f, 0, NULL );
*/
	// Restore original render target
	PopRenderTarget();

	device->SetRenderState(D3DRS_CLIPPLANEENABLE, 0);

    //Testing?
//  m_refractionMap = TextureCache.Get("Textures/sky1.jpg"); //clouds2x.jpg");
    //m_refractionMap = TextureCache.Get("Textures/cloud.jpg");
}

//-----------------------------------------------------------------------------

D3DTexture* WaterClass::GetReflectionMap()
{
	return m_reflectionMap;
}

D3DTexture* WaterClass::GetRefractionMap()
{
	return m_refractionMap;
}

//-----------------------------------------------------------------------------

Matrix WaterClass::SetReflectionViewMatrix(const Camera3d& camera)
{
	Vector4 cam_pos = camera.GetPosition();
	float reflectionCamZCoord = -cam_pos.y + 2 * waterHeight;
    Vector4 reflectionCamPosition(cam_pos.x, reflectionCamZCoord, cam_pos.z);

	Vector4 targetPos = camera.GetTarget();
    float reflectionTargetZCoord = -targetPos.y + 2 * waterHeight;
    Vector4 reflectionCamTarget(targetPos.x, reflectionTargetZCoord, targetPos.z);

    Vector4 forwardVector = Vector4( reflectionCamTarget - reflectionCamPosition );
	Matrix cameraRotation = Matrix::Identity;
	Vector4 sideVector = Vector4::Transform( Vector4::UnitX, cameraRotation );
	Vector4 reflectionCamUp = Vector4::Cross(sideVector, forwardVector);

	m_reflectionViewMatrix = Matrix::CreateLookAt(reflectionCamPosition, reflectionCamTarget, reflectionCamUp);

    return m_reflectionViewMatrix;
}

//-----------------------------------------------------------------------------

float m_waveLength = 2; // amplitude of waves
float m_waveHeight = 0.2f;
float m_waveRate = 0.1f;

float OffsetU = 200;
float OffsetV = 200;
float ScaleU = 0.0003f;
float ScaleV = 0.0003f;

float Darken = 1.5f;

//-----------------------------------------------------------------------------

float GetWorldWidth()
{
	Map& map = World.Map;
	float width = (map.GetWidth()-1) * map.GetDX() + map.TileRadius;
	return width;
}
float GetWorldHeight()
{
	Map& map = World.Map;
	float height = map.GetHeight() * map.GetDY();
	return height;
}

//-----------------------------------------------------------------------------

void WaterClass::Render()
{
	Map& map = World.Map;

	float worldWidth = GetWorldWidth();
	float worldHeight = GetWorldHeight();

    float X0 = -Border - map.TileRadius;
    float X1 = worldWidth + Border;
    float Y0 = -Border - map.TileRadius;
    float Y1 = worldHeight + Border;

    VertexPositionTexture vlist[6];

    float rep = 16;
	float uv0 = m_waveRate * Global.GetElapsedGameTime();
    float uv1 = uv0 + rep;
    vlist[0].Position = Vector3( X0, waterHeight, Y0);
    vlist[1].Position = Vector3( X0, waterHeight, Y1);
    vlist[2].Position = Vector3( X1, waterHeight, Y1);
    vlist[3].Position = Vector3( X1, waterHeight, Y0);
    vlist[0].TexCoord = Vector2(uv0, uv0);
    vlist[1].TexCoord = Vector2(uv0, uv1);
    vlist[2].TexCoord = Vector2(uv1, uv1);
    vlist[3].TexCoord = Vector2(uv1, uv0);
    vlist[4] = vlist[0];
    vlist[5] = vlist[2];

	// Todo: D3DPT_QUADLIST?
	D3DDevice* device = Global.GetDevice();
	device->SetVertexDeclaration( GetWaterVertexDecl() );
	device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 2, vlist, sizeof(vlist[0]));
}

//-----------------------------------------------------------------------------

extern char SkyTexture[];

void WaterClass::Draw(const Camera3d& camera)
{
	D3DDevice* device = Global.GetDevice();

    // Create a PIX event that labels and encapsulates our draw calls.
    PIXBeginNamedEvent( 0xFF00FF00, "DrawWater");

	// PCI - adjust model vertices for Right-Handed coordinate system
	XMMATRIX bone = XMMatrixIdentity();
	bone.SetRow(0, XMVectorSet(1,0,0,0) );
	bone.SetRow(1, XMVectorSet(0,1,0,0) );
	bone.SetRow(2, XMVectorSet(0,0,-1,0) );
	bone.SetRow(3, XMVectorSet(0,0,0,1) );

	XMMATRIX view = camera.ViewMatrix();
	XMMATRIX proj = camera.ProjectionMatrix();
	// "World"
	// "View"
	// "Projection"
	m_effect.SetupView( bone, view, proj);

	m_effect.SetTexture(m_waterImage,"xPirateMap");
	m_effect.SetTexture(m_hexImage,"xHexMap");
	m_effect.SetTexture(m_hexEdgeImage,"xHexMapBK");
	m_effect.SetTexture(m_waterBumpMap,"xWaterBumpMap");

	if ( Global.RenderFlags.WaterReflection && !gApp->m_LowDetail )
	{
		m_effect.SetTexture(m_reflectionMap,"xReflectionMap");
	}
	else
	{
		//m_effect.SetTexture( Global.GetResources().GetTexture("White"), "xReflectionMap" );
		D3DTexture* txm = Global.GetResources().GetTexture( SkyTexture );
		m_effect.SetTexture( txm, "xReflectionMap" );

	}
	if ( Global.RenderFlags.WaterRefraction && !gApp->m_LowDetail )
	{
		m_effect.SetTexture(m_refractionMap,"xRefractionMap");
	}
	else
	{
		//m_effect.SetTexture( Global.GetResources().GetTexture("White"), "xRefractionMap" );
		D3DTexture* txm = Global.GetResources().GetTexture( SkyTexture );
		m_effect.SetTexture( txm, "xRefractionMap" );
	}

//XXX TEMP HACK - using old water shader for now
/*
	float hexLeft = 0;
	float hexTop = World.Map.GetDY();
	float hexWidth = World.Map.GetDX();
	float hexHeight = World.Map.GetDY();
	m_effect.SetFloatByName("HexWidth", hexWidth);
	m_effect.SetFloatByName("HexHeight", hexHeight);
	m_effect.SetFloatByName("HexLeft", hexLeft);
	m_effect.SetFloatByName("HexTop", hexTop);
	int hx = World.Map.GetWidth();
	int hy = World.Map.GetHeight();
	m_effect.SetIntByName("HexesX", hx);
	m_effect.SetIntByName("HexesY", hy);
*/
	if (true)
	{
		//fx.SetMatrix("xWorld", Matrix::Identity);
        //fx.Parameters["xView"].SetValue(camera.m_view);
        //fx.Parameters["xProjection"].SetValue(camera.m_projection);

		XMMATRIX view = m_reflectionViewMatrix;

		m_effect.SetVectorByName("xCamPos", camera.GetPosition());
		m_effect.SetMatrixByName("xReflectionView", &view);
        //float len = 3 + 0.2f * (float)Math.Abs(Math.Sin(Global.GetTime()));
        m_effect.SetFloatByName("xWaveLength", m_waveLength);
        //float high = 0.2f +0.1f * (float)Math.Sin(m_waveFlow * Global.GetTime());
        m_effect.SetFloatByName("xWaveHeight", m_waveHeight);

#if 0
        // fir pirate watermark to world grid
		float world_width = GetWorldWidth();
		float world_height = GetWorldHeight();
		OffsetU = (world_width >= world_height) ? 200 : 200 + (world_height - world_width) / 2;
		OffsetV = (world_height >= world_width) ? 200 : 200 + (world_width - world_height) / 2;
        m_effect.SetFloatByName("OffsetU", OffsetU);	// Todo: Vector2
        m_effect.SetFloatByName("OffsetV", OffsetV);
		float scale = 1.0f / (Math::Max(world_width,world_height) + 1.5f*200);
		ScaleU = ScaleV = scale;
#else
        m_effect.SetFloatByName("OffsetU", OffsetU);	// Todo: Vector2
        m_effect.SetFloatByName("OffsetV", OffsetV);
        ScaleU = 1.0f / (GetWorldWidth() + 1.5f*200);
        ScaleV = 1.0f / (GetWorldHeight() + 1.5f*200);
#endif
        m_effect.SetFloatByName("ScaleU", ScaleU);	// Todo: Vector2
        m_effect.SetFloatByName("ScaleV", ScaleV);

		m_effect.SetFloatByName("xMaxHexX",GetWorldWidth());
		m_effect.SetFloatByName("xMaxHexY",GetWorldHeight());

        m_effect.SetFloatByName("Darken", Darken);
	}

	m_effect.Render(this, 0);

	{
	// PC only - draw hexes just outside map with the border texture
		int w = World.Map.GetWidth();
		int h = World.Map.GetHeight();

		float dx = World.Map.GetDX();
		float dy = World.Map.GetDY();

		Matrix hex = XMMatrixIdentity();
		m_mapEdgeHex->GetEffect()->SetTexture( m_hexEdgeImage, "xTexture" );

		Vector4 hexPos( Vector4::Zero );
		hexPos.w = 1.0f;
		for ( int i = -1; i < w; i++ )
		{
		// top edge
			hexPos.x = i * dx;
			hexPos.z = -1 * dy + (i & 1) * (0.5f * dy);

			hex.SetTranslation( hexPos );
			m_mapEdgeHex->Draw( camera, &hex );

		// bottom edge
			hexPos.z = h * dy + (i & 1) * (0.5f * dy);

			hex.SetTranslation( hexPos );
			m_mapEdgeHex->Draw( camera, &hex );
		}

		for ( int i = -1; i <= h; i++ )
		{
		// left edge
			hexPos.x = -1 * dx;
			hexPos.z = i * dy + ( 0.5f * dy );
			hex.SetTranslation( hexPos );
			m_mapEdgeHex->Draw( camera, &hex );

		// right edge
			hexPos.x = w * dx;
			hexPos.z = i * dy + (w&1) * (0.5f * dy);
			hex.SetTranslation( hexPos );
			m_mapEdgeHex->Draw( camera, &hex );
		}
	}

    PIXEndNamedEvent();

#if 0
    if (Global.WaterEffect != NULL)
    {
        VertexPositionTexture vlist[6];
        if (vlist != NULL)
        {
            float rep = 16;
            float uv0 = m_waveRate * Global.GetTime();
            float uv1 = uv0 + rep;
            vlist[0].Position = Vector3( X0, waterHeight, Y0);
            vlist[1].Position = Vector3( X1, waterHeight, Y0);
            vlist[2].Position = Vector3( X1, waterHeight, Y1);
            vlist[3].Position = Vector3( X0, waterHeight, Y1);
            vlist[0].TextureCoordinate = Vector2(uv0, uv0);
            vlist[1].TextureCoordinate = Vector2(uv1, uv0);
            vlist[2].TextureCoordinate = Vector2(uv1, uv1);
            vlist[3].TextureCoordinate = Vector2(uv0, uv1);
            vlist[4] = vlist[0];
            vlist[5] = vlist[2];

            SetReflectionViewMatrix(camera);

            Effect fx = Global.WaterEffect;
            fx.CurrentTechnique = fx.Techniques["Water"];
            fx.Begin(SaveStateMode.SaveState); // (EffectStateOptions.Default);
            fx.Parameters["xCamPos"].SetValue(camera.m_position);
            fx.Parameters["xWorld"].SetValue(Matrix.Identity);
            fx.Parameters["xView"].SetValue(camera.m_view);
            fx.Parameters["xReflectionView"].SetValue(m_reflectionViewMatrix);
            fx.Parameters["xProjection"].SetValue(camera.m_projection);
            fx.Parameters["xReflectionMap"].SetValue( m_reflectionMap );
            fx.Parameters["xRefractionMap"].SetValue(m_refractionMap);
            fx.Parameters["xWaterBumpMap"].SetValue(m_waterBumpMap);
            //float len = 3 + 0.2f * (float)Math.Abs(Math.Sin(Global.GetTime()));
            fx.Parameters["xWaveLength"].SetValue(m_waveLength);
            //float high = 0.2f +0.1f * (float)Math.Sin(m_waveFlow * Global.GetTime());
            fx.Parameters["xWaveHeight"].SetValue(m_waveHeight);

            Texture2D picture = TextureCache.Get("textures/water_picture.tga");
            fx.Parameters["xPirateMap"].SetValue(picture);

            // fir pirate watermark to world grid
            fx.Parameters["OffsetU"].SetValue(OffsetU);
            fx.Parameters["OffsetV"].SetValue(OffsetV);
            ScaleU = 1.0f / (Global.Map.GetWorldWidth() + 1.5f*200);
            ScaleV = 1.0f / (Global.Map.GetWorldHeight() + 1.5f*200);
            fx.Parameters["ScaleU"].SetValue(ScaleU);
            fx.Parameters["ScaleV"].SetValue(ScaleV);

            fx.Parameters["Darken"].SetValue(Darken);

            foreach (EffectPass pass in fx.CurrentTechnique.Passes)
            {
                pass.Begin();
                device->VertexDeclaration = new VertexDeclaration(device, VertexPositionTexture.VertexElements);
                device->DrawUserPrimitives(PrimitiveType.TriangleList, vlist, 0, 2);
                pass.End();
            }
            fx.End();
        }
    }
#endif

}

//-----------------------------------------------------------------------------

void WaterClass::DrawDebug()
{
    Global.Batch.Begin(); //SpriteBlendMode.AlphaBlend, SpriteSortMode.Deferred, SaveStateMode.SaveState);

	D3DViewport vport;
	Global.GetDevice()->GetViewport( &vport );
	DWORD ScreenWidth = vport.Width;

	static int BoxSize = 160;
	const int edge_x = 48;


	struct Rectangle rect;
	rect.X = edge_x;
	rect.Y = 64;
	rect.Width = BoxSize;
	rect.Height = BoxSize;

	if (Global.RenderFlags.WaterReflection)
	{
		if (m_reflectionMap != NULL)
		{
			Global.Batch.Draw(m_reflectionMap, rect, White);
		}
	}

	rect.X = Math::Max(ScreenWidth/2, ScreenWidth - BoxSize - edge_x);

	if (Global.RenderFlags.WaterRefraction)
	{
		if (m_refractionMap != NULL)
		{
			Global.Batch.Draw(m_refractionMap, rect, White);
		}
	}
	Global.Batch.End();
}

//-----------------------------------------------------------------------------
// TexturePlane
//-----------------------------------------------------------------------------

void TexturePlane::Render()
{
	D3DDevice* device = Global.GetDevice();

	{
		D3DVIEWPORT9 vp;
		vp.X = 0;
		vp.Y = 0;
		vp.Width = Global.RenderFlags.WaterDetailWidth;
		vp.Height = Global.RenderFlags.WaterDetailHeight;
		vp.MinZ = 0.0f;
		vp.MaxZ = 1.0f;
		device->SetViewport( &vp );
	}

	VertexPositionTexture vlist[4];
	vlist[0].TexCoord = Vector2(   0, 0);
	vlist[1].TexCoord = Vector2(UV.x, 0);
	vlist[2].TexCoord = Vector2(UV.x, UV.y);
	vlist[3].TexCoord = Vector2(   0, UV.y);

	float x1 = 0.5f*Width;
	float x0 = -x1;
	float y1 = 0.5f*Height;
	float y0 = -y1;

	vlist[0].Position = Vector4(Position + Vector4(x0, 0, y0)).ToVector3();
	vlist[3].Position = Vector4(Position + Vector4(x1, 0, y0)).ToVector3();
	vlist[2].Position = Vector4(Position + Vector4(x1, 0, y1)).ToVector3();
	vlist[1].Position = Vector4(Position + Vector4(x0, 0, y1)).ToVector3();
    //vlist[4] = vlist[0];
    //vlist[5] = vlist[2];

	//BasicEffect effect = Global.BasicEffect;
	//effect.World = Matrix.Identity;
	//Matrix view = camera.m_view;
	//view.Translation = new Vector3(0, view.Translation.Y, view.Translation.Z);
	//effect.View = view;
	//effect.Projection = camera.m_projection;
	//effect.TextureEnabled = true;
	//effect.Texture = TextureCache.Get("Textures/sky1.jpg"); //clouds2x.jpg");
	//effect.Begin(SaveStateMode.SaveState);
	//foreach (EffectPass pass in effect.CurrentTechnique.Passes)
	//{
	//	pass.Begin();
		device->SetVertexDeclaration( GetWaterVertexDecl() );
		device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, 2, vlist, sizeof(vlist[0]));
	//	pass.End();
	//}
	//effect.End();
}

//-----------------------------------------------------------------------------

void WaterClass::DrawRefraction( Camera3d& camera, IDrawWorld* drawer )
{
	if (Global.RenderFlags.WaterRefraction && !gApp->m_LowDetail)
	{
		PERF_TIMING( "WaterRefraction" );
		PIXBeginNamedEvent( 0xFF000000, "Refraction");
		Matrix viewMatrix = Water.RefractionBegin(camera);

		// Camera needs a viewport the same size as the render target
		Viewport vport;
		Global.GetDevice()->GetViewport( &vport );

		FovCamera refcam( camera );
		refcam.SetViewport( vport );

		// custom view matrix
		refcam.SetViewMatrix( camera.ViewMatrix() );
		refcam.SetProjMatrix( camera.ProjectionMatrix() );

		refcam.SetPosition( camera.GetPosition() );

		drawer->DrawRefractedWorld( refcam, camera );

		Water.RefractionEnd();
		PIXEndNamedEvent();
	}
}

void WaterClass::DrawReflection( Camera3d& camera, IDrawWorld* drawer )
{
	if (Global.RenderFlags.WaterReflection && !gApp->m_LowDetail )
	{
		PERF_TIMING( "WaterReflection" );
		PIXBeginNamedEvent( 0xFF000000, "Reflection");
		Matrix viewMatrix = Water.ReflectionBegin(camera);

		// Camera needs a viewport the same size as the render target
		Viewport vport;
		Global.GetDevice()->GetViewport( &vport );

		FovCamera cam( camera );
		cam.SetViewport( vport );

		// custom view matrix
		cam.SetViewMatrix( viewMatrix );
		cam.SetProjMatrix( camera.ProjectionMatrix() );

		Matrix xform = Matrix::Invert( viewMatrix );
		Vector4 cam_pos = xform.GetTranslation();
		cam.SetPosition( cam_pos );

		drawer->DrawReflectedWorld( cam, camera );

		Water.ReflectionEnd();
		PIXEndNamedEvent();
	}
}

void WaterClass::PreDeviceReset(void)
{
	if ( m_effect.IsValid() )
	{
		if ( m_reflectionMap )
		{
			m_reflectionMap->Release();
			m_reflectionMap = NULL;
		}
		if ( m_refractionMap )
		{
			m_refractionMap->Release();
			m_refractionMap = NULL;
		}
		if ( m_depthBuffer )
		{
			m_depthBuffer->Release();
			m_depthBuffer = NULL;
		}
	}
}

//

void WaterClass::PostDeviceReset(void)
{
	if ( m_effect.IsValid() )
	{
		int w = Global.RenderFlags.WaterDetailWidth;
		int h = Global.RenderFlags.WaterDetailHeight;

		HRESULT hr = ATG::g_pd3dDevice->CreateTexture(w, h, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &m_reflectionMap, NULL);
		assert(hr == S_OK);
		hr = ATG::g_pd3dDevice->CreateTexture(w, h, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &m_refractionMap, NULL);
		assert(hr == S_OK);

		hr = ATG::g_pd3dDevice->CreateDepthStencilSurface(w, h, D3DFMT_D24S8, D3DMULTISAMPLE_NONE, 0, FALSE, &m_depthBuffer, NULL);
		assert(hr == S_OK);
	}
}

//
