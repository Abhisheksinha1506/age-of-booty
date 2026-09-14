#include "stdafx.h"
#include "Camera3d.h"

// Todo: calculate based on split-screen and resolution?
static float FOVY = 0.785f;

// Todo: why can't we lift the view without reflection UV's wrapping?
float ViewLift = 0;

//-----------------------------------------------------------------------------

Camera3d::Camera3d()
{
	m_fovy = FOVY;

	m_znear = 10;
	m_zfar = 10000;

	// Default value gets replaced when viewport is set
	m_minViewRange = 0;
	m_maxViewRange = 0;
	m_viewRange = 1.0f; // m_viewRange goes between 0.0 and 1.0

	ZeroMemory(&m_viewport, sizeof(m_viewport));
	m_viewport.MinZ = 0.0f;
	m_viewport.MaxZ = 1.0f;

	XMMATRIX iden = XMMatrixIdentity();
	m_world = iden; // Todo: this matrix never changes?
	m_view = iden;
	m_projection = iden;
	m_viewProjection = iden;

	XMVECTOR zero = XMVectorZero();

	m_target = zero;
	m_position = zero;
	m_velTarget = zero;
    m_velPosition = zero;
	m_goalTarget = zero;
    m_goalPosition = zero;

	m_customView = false;

	m_owner = NULL;

	// matrices have not been built yet
	m_rebuildMatrices = true;

	// set viewport and initialize view range
	SetViewport( Global.GetMainViewport() );
}

//-----------------------------------------------------------------------------

Matrix Camera3d::GetTransform() const
{
	return Matrix::Invert( ViewMatrix() );
}

//-----------------------------------------------------------------------------
SplitScreenType Camera3d::GetSplitScreenType() const
{
	SplitScreenType screen_type = SplitScreenType::Unknown;

	Viewport fullscreen = Global.GetMainViewport();
	const int epsilon = 4;

	// 'flags' uses 5 bits
	// [ widescreen | FullWidth | HalfWidth | FullHeight | HalfHeight ]
	int flags = Global.IsWideScreen() ? 1 : 0;
	flags = (flags << 1) | ((Math::Abs((int)m_viewport.Width-(int)fullscreen.Width) < epsilon) ? 1 : 0);
	flags = (flags << 1) | ((Math::Abs((int)m_viewport.Width-(int)(fullscreen.Width/2)) < epsilon) ? 1 : 0);
	flags = (flags << 1) | ((Math::Abs((int)m_viewport.Height-(int)fullscreen.Height) < epsilon) ? 1 : 0);
	flags = (flags << 1) | ((Math::Abs((int)m_viewport.Height-(int)(fullscreen.Height/2)) < epsilon) ? 1 : 0);

	switch( flags )
	{
	case 0x1A:	// 0001 1010
		screen_type = SplitScreenType::Full_16x9;
		break;
	case 0x16:	// 0001 0110
		screen_type = SplitScreenType::Half_16x9;
		break;
	case 0x15:	// 0001 0101
		screen_type = SplitScreenType::Quarter_16x9;
		break;
	case 0x0A:	// 0000 1010
		screen_type = SplitScreenType::Full_4x3;
		break;
	case 0x06:	// 0000 0110
		screen_type = SplitScreenType::Half_4x3;
		break;
	case 0x05:	// 0000 0101
		screen_type = SplitScreenType::Quarter_4x3;
		break;
	default:
		// This can happen when drawing to water textures?
		screen_type = SplitScreenType::Unknown;
		break;
	}

	return screen_type;
}

// return X/Y aspect ratio
float Camera3d::GetAspect() const
{
	/*
	float aspect;
	switch (GetSplitScreenType())
	{
		case SplitScreenType::Full_16x9:
		case SplitScreenType::Quarter_16x9:
			aspect = 16.0f / 9.0f;
			break;
		case SplitScreenType::Half_16x9:
			aspect = 8.0f / 9.0f;
			break;
		case SplitScreenType::Full_4x3:
		case SplitScreenType::Quarter_4x3:
			aspect = 4.0f / 3.0f;
			break;
		case SplitScreenType::Half_4x3:
			aspect = 2.0f / 3.0f;
			break;
		default:
			aspect = (float)m_viewport.Width / (float)m_viewport.Height;
			break;
	}
	return aspect;
	*/
	return ( (float)m_viewport.Width / (float)m_viewport.Height );
}

//-----------------------------------------------------------------------------

void Camera3d::SetViewport(const Viewport& vport)
{
	// Note: only update when viewport actually changes
	// this causes ViewRange to change and GetViewVector() will also change
	// which means the m_goalPosition will need to be updated
	if (memcmp(&vport, &m_viewport, sizeof(m_viewport)) != 0)
	{
		m_viewport = vport;

		switch(GetSplitScreenType())
		{
			case SplitScreenType::Full_16x9:
			case SplitScreenType::Quarter_16x9:
				m_minViewRange = Config.MinViewRange;
				m_maxViewRange = Config.ViewRange_16x9;
				break;

			case SplitScreenType::Full_4x3:
			case SplitScreenType::Quarter_4x3:
				m_minViewRange = Config.MinViewRange;
				m_maxViewRange = Config.ViewRange_4x3;
				break;

			case SplitScreenType::Half_16x9:
				m_minViewRange = Config.MinViewRange;
				m_maxViewRange = Config.ViewRange_8x9;
				break;
			case SplitScreenType::Half_4x3:
				m_minViewRange = Config.MinViewRange;
				m_maxViewRange = Config.ViewRange_2x3;
				break;
			default:
				// If we get an invalid split screen type, which happens when
				// drawing the water, zero out the view ranges
				m_minViewRange = 0;
				m_maxViewRange = 0;
				break;
		}

		SnapToTarget( m_goalTarget );

		m_rebuildMatrices = true;
	}
}

//-----------------------------------------------------------------------------

void Camera3d::SetViewRange(float range)
{
	m_viewRange = Math::Clamp( range, 0.0f, 1.0f );
	m_rebuildMatrices = true;
}

//-----------------------------------------------------------------------------

float Camera3d::GetViewAngle()
{
	float min = Config.MinViewAngle;
	float max = Config.MaxViewAngle;
	float degrees = min + m_viewRange * (max - min);
	return Math::ToRadians( degrees );
}

Vector4 Camera3d::GetViewVector()
{
	float angle = GetViewAngle();
	float range = (m_minViewRange + m_viewRange * (m_maxViewRange - m_minViewRange));
	float x = sin( angle ) * range;
	float y = cos( angle ) * range;
	return Vector4(0, x, y, 0);
}

//-----------------------------------------------------------------------------

// Todo: custom camera class for game camera to build view matrix?
void Camera3d::SetupView() const
{
	Global.GetDevice()->SetViewport( &m_viewport );

	if (m_rebuildMatrices)
	{
		// Are camera matrices custom set?
		if (!m_customView)
		{
			// Normal game view
			Vector4 pos = m_position;
			if (pos.Equals(m_target))
			{
				pos = m_target + (500*Vector4::UnitZ);
			}

			Vector4 target = m_target;
			target.y += ViewLift;
			Matrix::CreateLookAt( (Matrix*)&m_view, pos, target, Vector4::Up );

			Matrix::CreatePerspectiveFieldOfView( (Matrix*)&m_projection, m_fovy, GetAspect(), m_znear, m_zfar );
		}

		m_viewProjection = m_view * m_projection;

		m_rebuildMatrices = false;
	}
}

//-----------------------------------------------------------------------------

void Camera3d::SmoothTrack(VECTOR* cur, VECTOR_PARM target)
{
    float dt = Global.GetDT();
    float max_dist = Config.MaxCameraSpeed * dt;

	Vector4 diff = target - *cur;
    float dist = diff.LengthSquared();
    if (dist < max_dist * max_dist)
    {
        *cur = target;
    }
    else
    {
        diff.Normalize();
        *cur += (diff * max_dist);
    }
	m_rebuildMatrices = true;
}

//-----------------------------------------------------------------------------

void Camera3d::Update()
{
    SmoothTrack(&m_target, m_goalTarget); // , &m_velTarget);
    SmoothTrack(&m_position, m_goalPosition); // , &m_velPosition);
}

//-----------------------------------------------------------------------------

Viewport Camera3d::MakeViewport(int index, int max)
{
	Viewport main = Global.GetMainViewport();

    int gapX = 2;
    int gapY = 2;
    int halfWidth = (main.Width - gapX) / 2;
    int X0 = main.X;
    int Y0 = main.Y;
    int X1 = X0 + halfWidth + gapX;
    int halfHeight = (main.Height - gapY) / 2;
    int Y1 = Y0 + halfHeight + gapY;

    switch (max)
    {
        case 1:
            if (index == 0)
            {
                return main;
            }
            break;
        case 2:
            main.Width = halfWidth;
            switch (index)
            {
                case 0:
                    return main;
                case 1:
                    main.X = X1;
                    return main;
            }
            break;
        case 3:
			main.Width = halfWidth;
            switch (index)
            {
                case 0:
                    return main;
                case 1:
                    main.X = X1;
					main.Height = halfHeight;
                    return main;
                case 2:
                    main.X = X1;
                    main.Y = Y1;
                    main.Height = halfHeight;
                    return main;
            }
            break;
        case 4:
            main.Width = halfWidth;
            main.Height = halfHeight;
            switch (index)
            {
                case 0:
                    return main;
                case 1:
                    main.X = X1;
                    return main;
                case 2:
                    main.Y = Y1;
                    return main;
                case 3:
                    main.X = X1;
                    main.Y = Y1;
                    return main;
            }
            break;
    }
	ERROR( "Invalid viewport!" );
	return main;
}

//-----------------------------------------------------------------------------

void Camera3d::GetFrustum(Frustum3d& frustum) const
{
	frustum.m_position = GetPosition();

	Matrix xform = GetTransform();
	Vector4 i = xform.GetI();
	Vector4 j = xform.GetJ();
	Vector4 k = xform.GetK();

	// reflect to get surface normal
	float xangle = PI/2 - GetFOVX()/2;

	Vector4 Ix = Math::Sin(xangle)*i;
	Vector4 Kx = Math::Cos(xangle)*k;

	VECTOR left =  -Ix + Kx;
	//left.Normalize(); // already normalized?
	frustum.m_leftPlane = left;

	VECTOR right =  Ix + Kx;
	//right.Normalize(); // already normalized?
	frustum.m_rightPlane = right;

	// reflect to get surface normal
	float yangle = PI/2 - GetFOVY()/2;

	Vector4 Jy = Math::Sin(yangle)*j;
	Vector4 Ky = Math::Cos(yangle)*k;

	VECTOR top =  Jy + Ky;
	top.Normalize();
	frustum.m_topPlane = top;

	VECTOR bot =  -Jy + Ky;
	bot.Normalize();
	frustum.m_botPlane = bot;

	frustum.m_zPlane = k;
	frustum.m_znear = m_znear;
	frustum.m_zfar = m_zfar;
}

//-----------------------------------------------------------------------------

bool Frustum3d::IsVisible(const Vector4& worldPos, float radius) const
{
	VECTOR rel = worldPos - m_position;

	float xdist = Vector4::Dot(m_leftPlane,rel);
	if (xdist > radius)
	{
		return false;
	}

	xdist = Vector4::Dot(m_rightPlane,rel);
	if (xdist > radius)
	{
		return false;
	}

	float ydist = Vector4::Dot(m_topPlane,rel);
	if (ydist > radius)
	{
		return false;
	}

	ydist = Vector4::Dot(m_botPlane,rel);
	if (ydist > radius)
	{
		return false;
	}

	float zdist = -Vector4::Dot(m_zPlane,rel);
	if (zdist < m_znear-radius)
	{
		return false;
	}
	if (zdist > m_zfar+radius)
	{
		return false;
	}

	return true;
}

//-----------------------------------------------------------------------------

bool Camera3d::IsVisible(const Vector4& worldPos, float radius) const
{
	Frustum3d frustum;
	GetFrustum(frustum);
	return frustum.IsVisible(worldPos,radius);
}