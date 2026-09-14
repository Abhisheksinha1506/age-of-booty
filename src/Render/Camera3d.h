#pragma once
#include "Util\Matrix.h"
#include "Viewport.h"
#include "ATG\AtgCollision.h"

//-----------------------------------------------------------------------------

class Frustum3d
{
public:

	bool IsVisible(const Vector4& worldPos, float radius) const;

protected:

	friend class Camera3d;

	Vector4 m_position;

	// normalized surface normals (facing out of volume)
	Vector4 m_leftPlane; 
	Vector4 m_rightPlane; 
	Vector4 m_topPlane;
	Vector4 m_botPlane;
	Vector4 m_zPlane;

	float m_znear;
	float m_zfar;

};

//-----------------------------------------------------------------------------

struct SplitScreenTypeEnum
{
	enum Enum
	{
		Full_16x9,
		Half_16x9,
		Quarter_16x9,
		Full_4x3,
		Half_4x3,
		Quarter_4x3,

		NUM_SCREEN_TYPES,
		Unknown
	};
};
typedef SplitScreenTypeEnum::Enum SplitScreenType;

//-----------------------------------------------------------------------------

class PlayerFacet;

class Camera3d
{
public: // Public member functions

	Camera3d();

	// return (true) if the camera has been position
	bool IsReady()
	{
		if (!m_customView)
		{
			if (m_position.LengthSquared() == 0)
			{
				if (m_target.LengthSquared() == 0)
				{
					return false;
				}
			}
		}
		return true;
	}

	void SetPosition( const Vector4& position );
	void SetTarget( const Vector4& target );

	Vector4 GetPosition() const;
	Vector4 GetTarget() const;

	float GetViewAngle();
	Vector4 GetViewVector();

	void SetupView() const; // aka RebuildMatrices
	void RebuildMatrices() const;

	SplitScreenType GetSplitScreenType() const;
	// return X/Y aspect ratio
	float GetAspect() const;

	// returns full angle from left-to-right plane
	virtual float GetFOVX() const
	{
		float hx = 0.5f*m_viewport.Width;
		float hy = 0.5f*m_viewport.Height;

		// relative distance to view plane
		float view_depth = hy / Math::Tan( m_fovy/2 );

		//float tany = hy / view_depth;
		//float fovy = 2 * atan( tany );
		float tanx = hx / view_depth;
		float fovx = 2 * atan( tanx );
		return fovx;
	}

	// returns full angle from top-to-bottom plane
	float GetFOVY() const
	{
		return m_fovy;
	}

	void GetFrustum(Frustum3d& frustum) const;

	void GetFrustum(ATG::Frustum& frustum) const
	{
		bool right_handed = true;
		ATG::ComputeFrustumFromProjection( &frustum, &m_projection, right_handed );

		Vector4 pos = GetPosition();
		frustum.Origin.x = pos.x;
		frustum.Origin.y = pos.y;
		frustum.Origin.z = pos.z;

		const D3DXMATRIX& viewMat = ViewMatrixD3D();
		D3DXQUATERNION quat;
		D3DXQuaternionRotationMatrix(&quat, &viewMat);

		frustum.Orientation.x = quat.x;
		frustum.Orientation.y = quat.y;
		frustum.Orientation.z = quat.z;
		frustum.Orientation.w = quat.w;
	}

	Matrix GetTransform() const;

	XMMATRIX WorldMatrix () const
	{
		if (m_rebuildMatrices)
			RebuildMatrices();
		return m_world;
	}

	const D3DMATRIX& ViewMatrixD3D() const
	{
		if (m_rebuildMatrices)
			RebuildMatrices();
		return (D3DMATRIX&)m_view;
	}
	XMMATRIX ViewMatrix () const
	{
		if (m_rebuildMatrices)
			RebuildMatrices();
		return m_view;
	}
	void SetViewMatrix( XMMATRIX mat )
	{
		m_view = mat;
		m_viewProjection = m_view * m_projection;
		m_customView = true;
	}
	void SetProjMatrix( XMMATRIX mat )
	{
		m_projection = mat;
		m_viewProjection = m_view * m_projection;
		m_customView = true;
	}

	XMMATRIX ProjectionMatrix () const
	{
		if (m_rebuildMatrices)
			RebuildMatrices();
		return m_projection;
	}

	XMMATRIX ViewProjectionMatrix() const
	{
		if (m_rebuildMatrices)
			RebuildMatrices();
		return m_viewProjection;
	}

	void SetViewport(const Viewport& vport);
	const Viewport& GetViewport()
	{
		return m_viewport;
	}

    void SetViewRange(float range);

    float GetViewRange()
	{
		return m_viewRange;
	}

    void PanToTarget(VECTOR pos)
    {
        m_goalTarget = pos;
        m_goalPosition = m_goalTarget + GetViewVector();
    }
    void SnapToTarget(VECTOR pos)
    {
        m_goalTarget = pos;
        m_goalPosition = m_goalTarget + GetViewVector();
		m_target = m_goalTarget;	// Setting target directly snaps view rather then interpolating
        SetPosition( m_goalPosition );
    }

	// move position/target toward goals
	void Update();

    /// <summary>
    /// project a 3D world position to a 2D screen position (relative to viewport)
    /// </summary>
	Vector2 ProjectToViewport(VECTOR worldPosition) const
    {
		VECTOR screenPos = m_viewport.Project( worldPosition, ProjectionMatrix(), ViewMatrix(), WorldMatrix() );
		float x = screenPos.x - m_viewport.X;
        float y = screenPos.y - m_viewport.Y;
        return Vector2(x,y);
    }

	// Note: this returns Screen coordinates
	// which are different than Viewport coordinates in split-screen mode
	Vector2 ProjectToScreen(VECTOR worldPosition) const
    {
        VECTOR screenPos = m_viewport.Project(worldPosition, ProjectionMatrix(), ViewMatrix(), WorldMatrix());
        return Vector2(screenPos.x,screenPos.y);
    }

    /// <summary>
    /// return (true) if rectangle overlaps the viewport
    /// </summary>
    /// <param name="screenPos">the center of the rectange</param>
	bool OnScreen(Vector2 screenPos, float width, float height) const
    {
        Vector2 center = screenPos;
        float x0 = center.x - width / 2;
        float x1 = x0 + width;
        int right = m_viewport.X + m_viewport.Width;
        if (x0 < right && x1 > m_viewport.X)
        {
            float y0 = center.y - height / 2;
            float y1 = y0 + height;
            int bottom = m_viewport.Y + m_viewport.Height;
            if (y0 < bottom && y1 > m_viewport.Y)
            {
                return true;
            }
        }
        return false;
    }

    /// <summary>
    /// return (true) if rectangle is within the Viewport coordinates
    /// </summary>
	bool InViewport(Vector2 viewPos, float width, float height) const
    {
        float screenX = viewPos.x + m_viewport.X;
        float screenY = viewPos.y + m_viewport.Y;
        Vector2 screenPos(screenX, screenY);
        return OnScreen(screenPos, width, height);
    }

	bool IsVisible(const Vector4& worldPos, float radius) const;

	void SetPlayerFacet(PlayerFacet * owner)
	{
		m_owner = owner;
	}

	PlayerFacet* GetPlayerFacet() const
	{
		return m_owner;
	}

	void SetFOVY(float fovy)
	{
		m_fovy = fovy;
	}

public: // Static functions

	static Viewport MakeViewport( int index, int max );

private:

    void SmoothTrack(VECTOR* cur, VECTOR_PARM dst);

private: // Private member variables

	// these values are mutable because they have to be rebuilt when
	// anyone tries to access them and the camera position has changed
	mutable XMMATRIX m_world;
	mutable XMMATRIX m_view;
	mutable XMMATRIX m_projection;
	mutable XMMATRIX m_viewProjection;

	Vector4 m_position;
	Vector4 m_target;

    Vector4 m_velTarget;
    Vector4 m_velPosition;
	Vector4 m_goalTarget;
	Vector4 m_goalPosition;

	Viewport m_viewport;

	float m_fovy;
	float m_znear;
	float m_zfar;

	float m_minViewRange;
	float m_maxViewRange;
	float m_viewRange;

	// (true) when position etc. has changed and
	// view/projection matrices need to be rebuilt
	mutable bool m_rebuildMatrices;

	// (true) for cameras that don't want the games SetupView behavior
	bool m_customView;

	PlayerFacet* m_owner; //this is the owner of this view if it is owned;
};


//=============================================================================
// Inline implementation
//=============================================================================

inline void Camera3d::SetPosition( const Vector4& position )
{
	m_position = position;
	m_rebuildMatrices = true;
}

inline void Camera3d::SetTarget( const Vector4& target )
{
	m_goalTarget = target;
	m_rebuildMatrices = true;
}

inline Vector4 Camera3d::GetPosition() const
{
	return m_position;
}

inline Vector4 Camera3d::GetTarget() const
{
	return m_target;
}

inline void Camera3d::RebuildMatrices() const
{
	SetupView();
}

//-----------------------------------------------------------------------------

// Used for drawing to render target with fixed field-of-view angles
class FovCamera : public Camera3d
{
public:

	FovCamera(const Camera3d& cam)
	{
		m_fovx = cam.GetFOVX();
		float fy = cam.GetFOVY();
		SetFOVY( fy );
	}

	// Ignore the viewport dimensions and return a fixed angle
	virtual float GetFOVX() const
	{
		return m_fovx;
	}

private:

	float m_fovx;
};
