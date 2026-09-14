#include "stdafx.h"
#include "CameraController.h"
#include "World\World.h"

//value used by constrain cursor to make up for floating point differences between release and debug build.
static const float EPSILON = 0.8f;

void CameraController::ConstrainCursor()
{
	float maxWorldX = World.Map.GetWorldWidth() - World.Map.TileRadius*EPSILON;//clip off the outer edge
	float maxWorldZ = World.Map.GetWorldHeight() - World.Map.GetDY()*EPSILON;//clip off the outer edge

	if(m_cursorPos.x < 0)
	{
		m_cursorPos.x = 0;
	}
	else if (m_cursorPos.x > maxWorldX)
	{
		m_cursorPos.x = maxWorldX;
	}
	if(m_cursorPos.z < 0)
	{
		m_cursorPos.z = 0;
	}
	else if (m_cursorPos.z > maxWorldZ)
	{
		m_cursorPos.z = maxWorldZ;
	}	
}

Point CameraController::GetCursorHexPos()
{
	ConstrainCursor(); //assure the cursor hasn't left the bounds due to resizing the map
	return World.Map.TilePosFromWorld( m_cursorPos );
}

void CameraController::HandleInput (ATG::GAMEPAD* pad)
{
	HandleInputOther();
	return;

	const short thresh = 9000;
	// Normal gameplay cursor movement
	if (pad->sThumbRY < -thresh)
	{
		ZoomOut();
	}
	else if (pad->sThumbRY > thresh)
	{
		ZoomIn();
	}

	Vector4 oldCursorPos = m_cursorPos;
	short lx = pad->sThumbLX;
	short ly = pad->sThumbLY;
	if (abs(lx) > thresh)
	{
		float t = (float)lx / 32768.0f;
		m_cursorPos.x += t * Config.CursorMoveRate * Global.GetDT();
	}
	if (abs(ly) > thresh)
	{
		float t = (float)ly / 32768.0f;
		m_cursorPos.z -= t * Config.CursorMoveRate * Global.GetDT();
	}

	ConstrainCursor();
}

void CameraController::HandleInputOther()
{
	const short thresh = 9000;

	// Normal gameplay cursor movement
	if ( g_KeyRY < -thresh)
	{
		ZoomOut();
	}
	else if ( g_KeyRY > thresh)
	{
		ZoomIn();
	}
	g_KeyRY = 0;

	short lx = g_KeyLX;
	short ly = g_KeyLY;

	if (abs(lx) > thresh)
	{
		float t = (float)lx / 32768.0f;
		m_cursorPos.x += t * Config.CursorMoveRate * Global.GetDT();
		m_mousePos = m_cursorPos;
	}
	
	if (abs(ly) > thresh)
	{
		float t = (float)ly / 32768.0f;
		m_cursorPos.z -= t * Config.CursorMoveRate * Global.GetDT();
		m_mousePos = m_cursorPos;
	}

	// if the mouse is at the edges of the window, the window should scroll
	// currently, when this is the case g_MouseLX and g_MouseLY are changed
	// from 0 
	if (abs(g_MouseLX) > 0 || abs(g_MouseLY) > 0 )
	{
		float t = (float)g_MouseLX / 32768.0f;
		m_cursorPos.x += t * Config.CursorMoveRate * Global.GetDT();
		m_mousePos.x += t * Config.CursorMoveRate * Global.GetDT();

		t = (float)g_MouseLY / 32768.0f;
		m_cursorPos.z -= t * Config.CursorMoveRate * Global.GetDT();
		m_mousePos.z -= t * Config.CursorMoveRate * Global.GetDT();
	}
	//

	bool bMouseMove = false;
	if ( g_MouseLX != 0 && g_MouseLY != 0 && g_curMouseX != g_prevMouseX || g_curMouseY != g_prevMouseY )
	{
		bMouseMove = true;
	}

	if ( (abs(lx) < thresh || abs(ly) < thresh) && bMouseMove )
	{
		// figure out mouse cursor position based on current mouse
		// x/y position

		if ( 1 ) //m_camera != NULL )
		{
			Vector3 spNear( (float)g_curMouseX, (float)g_curMouseY, 0.0f );
			Vector3 spFar( (float)g_curMouseX, (float)g_curMouseY, 1.0f );
			Vector3 spNearWorld;
			Vector3 spFarWorld;

			D3DXVec3Unproject( &spNearWorld, &spNear, &GetViewport(), 
				&ProjectionMatrix(), &ViewMatrix(), &WorldMatrix() );
			
			D3DXVec3Unproject( &spFarWorld, &spFar, &GetViewport(), 
				&ProjectionMatrix(), &ViewMatrix(), &WorldMatrix() );
		

			int xdiff = abs( g_curMouseX - g_prevMouseX );
			int ydiff = abs( g_curMouseY - g_prevMouseY );


			Vector3 intersect;
			D3DXPLANE plane( 0.0f, 1.0f, 0.0f, 0.0f );
			D3DXPlaneIntersectLine( &intersect, &plane, &spNearWorld, &spFarWorld );

			m_cursorPos.x = intersect.x;
			m_cursorPos.z = intersect.z;
		}

		//set previous = current here because we don't get a 
		//WM_MOUSENOTMOVING message and we are using the delta between
		// prevMouse and curMouse position to decide whether to execute
		// above code block
		g_prevMouseX = g_curMouseX;
		g_prevMouseY = g_curMouseY;
	}

	//constrain cursor to map
	float maxWorldX = World.Map.GetWorldWidth() - World.Map.TileRadius;//clip off the outer edge
	float maxWorldZ = World.Map.GetWorldHeight() - World.Map.GetDY()*0.5f;//clip off the outer edge

	if(m_cursorPos.x < 0)
	{
		m_cursorPos.x = 0;
	}
	else if (m_cursorPos.x > maxWorldX)
	{
		m_cursorPos.x = maxWorldX;
	}
	if(m_cursorPos.z < 0)
	{
		m_cursorPos.z = 0;
	}
	else if (m_cursorPos.z > maxWorldZ)
	{
		m_cursorPos.z = maxWorldZ;
	}		
/*
	if( g_bPressedRightTrigger)
	{
		ResetView( m_parent->GetHexPosition() );
	}
*/
	//Debug::Print( "c %d %d m %d %d\n", (int) m_cursorPos.x, (int) m_cursorPos.z, (int) m_mousePos.x, (int) m_mousePos.y );
}

void CameraController::SetPositionAndPanTo( Vector4 target )
{
	m_cursorPos = target;
	PanToTarget( target );
}

void CameraController::ZoomIn()
{
	float z = Camera3d::GetViewRange() - 1.0f * Global.GetDT();
	Camera3d::SetViewRange( z );
}
void CameraController::ZoomOut()
{
	float z = Camera3d::GetViewRange() + 1.0f * Global.GetDT();
	Camera3d::SetViewRange( z );
}
