//-----------------------------------------------------------------------------
// Implements the user configurable TitleSafeArea
//
// Used in Hud, InGameMenu and DebugOverlay
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiTitleSafeArea.h"
#include "Player\Cargo.h"
#include "Facets\PlayerFacet.h"
#include "Player\PlayerManager.h"

static const float TitleSafePercent = 0.85f;

static Vector3 s_titleSafePos(0,0,0);
static float s_titleSafeWidth;
static float s_titleSafeHeight;

bool XuiTitleSafeArea::s_useCustomTitleSafeArea = false;

//-----------------------------------------------------------------------------

HRESULT XuiBounds::ReadFromElement( HXUIOBJ obj)
{
	HRESULT hr = XuiElementGetBounds(obj, &width, &height);
	if (hr == S_OK)
	{
		hr = XuiElementGetPosition(obj, &pos);
	}
	return hr;
}

void XuiBounds::UpdateElement( HXUIOBJ obj)
{
	float x = pos.x;
	float y = pos.y;
	float w = width;
	float h = height;

	PlayerId player_id = Xui.GetSceneOwner( obj );
	Player *player = PlayerManager.FindPlayer( player_id );
	Camera3d *camera = (player != NULL) ? player->GetCamera() : NULL;
	if( camera != NULL )
	{
		// Clamp Xui title safe area to player's viewport
		const Viewport& viewport = camera->GetViewport();

		float x1 = (float)viewport.X;
		float y1 = (float)viewport.Y;
		float x2 = x1 + (float)viewport.Width - 16.0f;
		float y2 = y1 + (float)viewport.Height;

#if defined(_NO_INTRINSICS_) // PC & PS3

		float safe_x2 = x + w;
		float safe_y2 = y + h;

		x = max( x1, pos.x );
		y = max( y1, pos.y );
		w = min( safe_x2, x2 ) - pos.x;
		h = min( safe_y2, y2 ) - pos.y;

#else // PCI - optimized block of min/max calls which are suprisingly?

		XMVECTOR a;
		a.x = x1;
		a.y = y1;
		a.z = x2;
		a.w = y2;
		XMVECTOR b;
		b.x = x;
		b.y = y;
		b.z = x + w;
		b.w = y + h;

		// Todo: any other way to build control vector?
		// UINT ctrl = XMVector2GreaterR(view,spot);
		XMVECTOR sel;
		int maxX1 = -int(pos.x > x1); // false => XM_SELECT_0, true => XM_SELECT_1
		int maxY1 = -int(pos.y > y1); // false => XM_SELECT_0, true => XM_SELECT_1
		int minX2 = -int(b.z < a.z);  // false => XM_SELECT_0, true => XM_SELECT_1
		int minY2 = -int(b.w < a.w);  // false => XM_SELECT_0, true => XM_SELECT_1
		sel.u[0] = maxX1;
		sel.u[1] = maxY1;
		sel.u[2] = minX2;
		sel.u[3] = minY2;

		XMVECTOR result = XMVectorSelect(a,b,sel);
		x = result.x;
		y = result.y;
		w = result.z - x;
		h = result.w - y;
#endif
	}

	Vector2 loc = Xui.ScreenToXui( Vector2(x, y) );
	Vector2 size = Xui.ScreenToXui( Vector2(w, h) );

	// Only update element (and children) when size/position changes
	XuiBounds cur;
	if (cur.ReadFromElement(obj) == S_OK)
	{
		if (loc.x != cur.pos.x || loc.y != cur.pos.y || size.x != cur.width || size.y != cur.height)
		{
			D3DXVECTOR3 newPos;
			newPos.x = loc.x;
			newPos.y = loc.y;
			newPos.z = 0;
			XuiElementSetBounds( obj, size.x, size.y );
			XuiElementSetPosition( obj, &newPos );
		}
	}
}

//-----------------------------------------------------------------------------

void XuiTitleSafeArea::RecomputeTitleSafeValues()
{
	float width_percent = 0.0f;
	float height_percent = 0.0f;
	if (s_useCustomTitleSafeArea)
	{
		//width_percent = (float)Config.TitleSafeWidthPercent;
		width_percent = 12.0f;
		height_percent = (float)Config.TitleSafeHeightPercent;
	}
	s_titleSafePos.x = (Xui.GetPhysicalWidth() * (1.0f - TitleSafePercent)) * 0.5f * ((100.0f - width_percent) * 0.01f);
	s_titleSafePos.y = (Xui.GetPhysicalHeight() * (1.0f - TitleSafePercent)) * 0.5f * ((100.0f - height_percent) * 0.01f);
	s_titleSafePos.z = 0;
	s_titleSafeWidth = Xui.GetPhysicalWidth() - (s_titleSafePos.x * 2.0f);
	s_titleSafeHeight = Xui.GetPhysicalHeight() - (s_titleSafePos.y * 2.0f);
}

static void UpdateBounds( HXUIOBJ obj )
{
	static HXUICLASS title_safe_class = XuiFindClass( L"TitleSafeArea" );

	HXUIOBJ top_titlesafe = NULL;
	HXUIOBJ parent = NULL;
	do
	{
		HXUIOBJ node = (parent == NULL) ? obj : parent;
		XuiElementGetParent(node, &parent);
		if (parent != NULL)
		{
			HXUICLASS parent_class = XuiGetObjectClass(parent);
			if (parent_class == title_safe_class)
			{
				top_titlesafe = parent;
			}
		}
	} while (parent != NULL);

	XuiBounds bounds;
	if (top_titlesafe == NULL)
	{
		bounds.pos = D3DXVECTOR3(s_titleSafePos.x,s_titleSafePos.y,0);
		bounds.width = s_titleSafeWidth;
		bounds.height = s_titleSafeHeight;
	}
	else
	{
		bounds.pos = D3DXVECTOR3(0,0,0);
		XuiElementGetBounds(top_titlesafe, &bounds.width, &bounds.height);
		bounds.width *= Xui.GetXuiToScreenScalerX();
		bounds.height *= Xui.GetXuiToScreenScalerY();
	}
	bounds.UpdateElement(obj);
}

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------
XuiTitleSafeArea::XuiTitleSafeArea()
:CustomXuiClass(kTitleSafeSceneClassName, XUI_CLASS_SCENE)
{
	m_titleSafeAreas.clear();
}


XuiTitleSafeArea::~XuiTitleSafeArea()
{
	// d'tor doesn't have anything to do
}


void XuiTitleSafeArea::Signal( BaseSignal &sig )
{
	ClassId msg = sig.GetClassId();
	if( msg == Signal::TitleSafeAreaChanged::StaticClassId() )
	{
		if( !m_titleSafeAreas.empty() )
		{
			RecomputeTitleSafeValues();
			FOREACH( List, m_titleSafeAreas, it )
			{
				UpdateBounds( *it );
			}
		}
	}
}

void XuiTitleSafeArea::UseCustomTitleSafeArea( bool use_custom )
{
	s_useCustomTitleSafeArea = use_custom;
}


bool XuiTitleSafeArea::HandleInit( HXUIOBJ hObj )
{
	// Keep a record of all TitleSafeArea objects
	m_titleSafeAreas.push_back(hObj);

	if( Xui.GetCreator() != PlayerId::Invalid )
	{
		Xui.m_uiOwnerMap[hObj] = Xui.GetCreator();
	}

	RecomputeTitleSafeValues();
	UpdateBounds( hObj );
	return false;	// keep passing Init event to anyone else who cares
}

void XuiTitleSafeArea::HandleDestroy( HXUIOBJ hObj )
{
	FOREACH( List, m_titleSafeAreas, it )
	{
		if (*it == hObj)
		{
			m_titleSafeAreas.erase(it);
			return;
		}
	}
	WARNING("TitleSafeArea not found?\n");
}
