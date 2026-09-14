//-----------------------------------------------------------------------------
// Implements the user configurable PlayerViewport
//
// Used in Hud, InGameMenu and DebugOverlay
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiPlayerViewport.h"
#include "Player\Cargo.h"
#include "Facets\PlayerFacet.h"
#include "Player\PlayerManager.h"
#include "XuiTitleSafeArea.h" // XuiBounds

static void UpdateBounds( HXUIOBJ obj )
{
	XuiBounds bounds;
	bounds.pos = D3DXVECTOR3(0,0,0);

	// Bounds want to be in screen coordinates, not xui
	Vector2 vec = Xui.XuiToScreen( Vector2( (float)Xui.GetLogicalWidth(), (float)Xui.GetLogicalHeight() ) );
	bounds.width = vec.x;
	bounds.height = vec.y;

	bounds.UpdateElement( obj );
}

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------
XuiPlayerViewport::XuiPlayerViewport()
:CustomXuiClass(L"PlayerViewport", XUI_CLASS_SCENE)
{
	m_PlayerViewports.clear();
}


XuiPlayerViewport::~XuiPlayerViewport()
{
	// d'tor doesn't have anything to do
}


void XuiPlayerViewport::Signal( BaseSignal &sig )
{
	ClassId msg = sig.GetClassId();
	if( msg == Signal::TitleSafeAreaChanged::StaticClassId() )
	{
		if( !m_PlayerViewports.empty() )
		{
			FOREACH( XuiObjectMap, m_PlayerViewports, obj )
			{
				UpdateBounds( obj->first );
			}
		}
	}
}


HRESULT XuiPlayerViewport::CreateInstance( HXUIOBJ hObj )
{
	// Keep a record of all PlayerViewport objects
	m_PlayerViewports[hObj] = hObj;

	if( Xui.GetCreator() != PlayerId::Invalid )
	{
		Xui.m_uiOwnerMap[hObj] = Xui.GetCreator();
	}

	return S_OK;
}


HRESULT XuiPlayerViewport::DestroyInstance()
{
	// TODO: Handle DestoryInstance correctly
	
	std::list<XuiObjectMap::iterator> deleteList;

	FOREACH( XuiObjectMap, m_PlayerViewports, obj )
	{
		if ( !XuiHandleIsValid( obj->first ) )
		{
			deleteList.push_back( obj );
		}
	}

	FOREACH( std::list<XuiObjectMap::iterator>, deleteList, delObj )
	{
		m_PlayerViewports.erase( *delObj );
	}


	return S_OK;
}


bool XuiPlayerViewport::HandleInit( HXUIOBJ hObj )
{
	UpdateBounds( hObj );
	return false;	// keep passing Init event to anyone else who cares
}
