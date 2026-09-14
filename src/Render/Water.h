#pragma once

class IDrawWorld
{
public:
	virtual void DrawReflectedWorld( Camera3d& camera, Camera3d& orig_camera ) = 0;
	virtual void DrawRefractedWorld( Camera3d& camera, Camera3d& orig_camera ) = 0;
};

// Singleton
extern class WaterClass Water;

//-----------------------------------------------------------------------------

class WaterClass : IRenderable
{
public:

	WaterClass()
	{
		assert(this == &Water); // Enforce single instance!
	}

public:

    void Initialize();
	void Release();

	D3DSurface* CreateRenderTarget();

    Matrix ReflectionBegin(const Camera3d& camera);
    void ReflectionEnd();

    Matrix RefractionBegin(const Camera3d& camera);
    void RefractionEnd();

	D3DTexture* GetReflectionMap();
	D3DTexture* GetRefractionMap();

    Matrix SetReflectionViewMatrix(const Camera3d& camera);

    void Draw(const Camera3d& camera);

    void DrawDebug();

	void DrawRefraction( Camera3d& camera, IDrawWorld* drawer );
	void DrawReflection( Camera3d& camera, IDrawWorld* drawer );

	void RenderTargets( Camera3d& camera, IDrawWorld* drawer )
	{
		DrawReflection( camera, drawer );
		DrawRefraction( camera, drawer );
	}

	void PreDeviceReset(void);
	void PostDeviceReset(void);

protected:

	// IRenderable
	virtual void Render();

	static GameEffect	s_mapEdgeEffect;
	CustomPrimitive*	m_mapEdgeHex;

};

//-----------------------------------------------------------------------------

class TexturePlane : public IRenderable
{
public:

	Vector4 Position;
	float Width;
	float Height;
	Vector2 UV; // (0,0) to (U,V)

protected:

	virtual void Render();
};

//-----------------------------------------------------------------------------
