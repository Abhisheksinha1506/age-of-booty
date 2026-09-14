#include "stdafx.h"
#include "PlayerFacet.h"
#include "BaseEntity.h"
#include "Audio.h"
#include "Facets\PathFindFacet.h"
#include "Facets\BuildingFacet.h"
#include "Facets\ResourceFacet.h"
#include "Facets\MovementFacet.h"
#include "Player\PlayerManager.h"
#include "World\World.h"
#include "World\PortFinder.h"
#include "Xui\XuiHud.h"

#ifndef RETAIL_BUILD
#include "Xui\XuiDebugOverlay.h"
#endif

//=============================================================================

PlayerFacet::PlayerFacet()
	:BaseFacet()
{
	m_playerId = PlayerId::Invalid;
	m_camera = NULL;
	m_controller = NULL;
	m_cursorPosition = VECTOR::Zero;

    m_lastView = Point(-1, -1);
	m_currentShop = NULL;

	m_hoverEntity = NULL;

	m_hasMoved = false;
	m_minimap = NULL;

	m_bCanScroll = false;
}


PlayerFacet::~PlayerFacet()
{
	if( m_camera != NULL )
	{
		delete m_camera;
	}
	if( m_minimap != NULL )
	{
		XuiDestroyObject( m_minimap );
	}
}

//-----------------------------------------------------------------------------

void PlayerFacet::ZoomIn()
{
	if( m_camera != NULL )
	{
		float z = m_camera->GetViewRange() - 1.0f * Global.GetDT();
		m_camera->SetViewRange( z );
	}
}

void PlayerFacet::ZoomOut()
{
	if( m_camera != NULL )
	{
		float old_z = m_camera->GetViewRange();

		float z = m_camera->GetViewRange() + 1.0f * Global.GetDT();
		m_camera->SetViewRange( z );
	}
}

//-----------------------------------------------------------------------------

Point PlayerFacet::GetCursorHexPosition()
{
	Point raw = World.Map.TilePosFromWorld( m_cursorPosition );
	return World.Map.Limit(raw);
}

void PlayerFacet::SetCursorPosition( Point pos )
{
	m_cursorPosition = World.Map.WorldPosFromTile( pos );
}

/// <summary>
/// Immediately move cursor and camera view to location
/// </summary>
void PlayerFacet::ResetView(Point pos)
{
    m_cursorPosition = World.Map.WorldPosFromTile(pos);
	m_mousePosition = m_cursorPosition;
    m_lastView = pos;

	m_bCanScroll = false;
}

//-----------------------------------------------------------------------------

#include "UI\Tutorial.h"

// PlayerInput.Event.Select: // AButton
void PlayerFacet::SelectButton()
{
    if (IsAlive())
    {
		bool valid = false;
		// Try and find a valid route to the waypoint
		Point destination = GetCursorHexPosition();
		PathFindFacet* path_facet = GetParent()->GetFacet<PathFindFacet>();
		if (path_facet)
		{
			if (path_facet->SetDestination( destination ))
			{
				GetPlayer()->ResetClick(); // flash cursor
				valid = true;
			}
		}
		if (valid)
		{
			Audio.Instance.PlayCue(AudioCue::WaypointSet);
		}
		else // there is no valid path to that location
		{
			Audio.Instance.PlayCue(AudioCue::BadWaypoint);
		}
	}
    else
    {
        // Todo: Tried to move, but player is dead sound?
		Audio.Instance.PlayCue(AudioCue::BadWaypoint);
    }
}

//-----------------------------------------------------------------------------

void PlayerFacet::XButton()
{
	int good_index = 0;
	ShopFacet *shop = GetCurrentShop();
	if ((shop != NULL) && (shop->GetGood(good_index).GetType() != Good::None))
	{
		TryToBuyItem(good_index);
	}
}

void PlayerFacet::YButton()
{
	int good_index = 1;
	ShopFacet *shop = GetCurrentShop();
	if ((shop != NULL) && (shop->GetGood(good_index).GetType() != Good::None))
	{
		TryToBuyItem(good_index);
	}
	else
	{
		Player *player = GetPlayer();
		if( player->GetCard().Type != CardType::None )
		{
			Router.RequestUseCard( player );
		}
	}
}

void PlayerFacet::BButton()
{
	int good_index = 2;
	ShopFacet *shop = GetCurrentShop();
	if ((shop != NULL) && (shop->GetGood(good_index).GetType() != Good::None))
	{
		TryToBuyItem(good_index);
	}
}

//-----------------------------------------------------------------------------

/// <summary>
/// Immediately move ship, cursor and camera to a new location
/// </summary>
void PlayerFacet::JumpTo( Point pos )
{
	MovementFacet *mover = GetParent()->GetFacet<MovementFacet>();
	if( mover != NULL )
	{
		mover->JumpTo( pos );
	}
	else
	{
		GetParent()->MoveTo(pos);
	}
	PathFindFacet *path = GetParent()->GetFacet<PathFindFacet>();
	path->ClearDestination();
	m_cursorPosition = World.Map.WorldPosFromTile(pos);
	m_lastView = pos;
}

//-----------------------------------------------------------------------------

#include "Modes\MapEditorMode.h"

HXUIOBJ ShowMiniMap(PlayerId playerId)
{
	HXUIOBJ minimap = Xui.SceneCreate( "InGameMiniMap.xur", playerId, NULL );
	XuiStateObject mapNameText;
	mapNameText = Xui.FindChild( minimap, L"MapNameText" );
	ASSERT( mapNameText != NULL );
	if( mapNameText )
	{
		const WCHAR* name = L"";
		if (Game.EditorMode)
		{
			// Make sure to display correct name in map editor
			// there are a few cases where World.Map is not correct
			// - when you first enter editor there is no MapId
			// - after renaming maps?
			name = MapEditorMode::Instance->GetMapName();
		}
		else
		{
			const MapInfo *mapInfo = MapManager.Find( World.Map.GetMapId() );
			if( mapInfo ) // map editor has no name for un-saved maps
			{
				name = mapInfo->GetName();
			}
		}
		mapNameText.SetText( name );
	}
	XuiSceneNavigateFirst( Xui.GetLayer(2), minimap, XUSER_INDEX_NONE );
	return minimap;
}

//-----------------------------------------------------------------------------

bool IsMiniMapButton(ATG::GAMEPAD* pad)
{
	if (pad != NULL)
	{
		return	((pad->wLastButtons & XINPUT_GAMEPAD_LEFT_SHOULDER) == XINPUT_GAMEPAD_LEFT_SHOULDER) ||
				((pad->wLastButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER) == XINPUT_GAMEPAD_RIGHT_SHOULDER);
	}
	return false;
}

//-----------------------------------------------------------------------------

void PlayerFacet::HandleInput()
{
	if (m_controller == NULL)
	{
		return;
	}

	BYTE userIndex = m_controller->GetIndex();
	if (!Xui.IsLocked( userIndex ))
	{
		const short thresh = 9000;
		ATG::GAMEPAD* pad = GetGamePad();
		if (pad != NULL)
		{
//			HandleInputPad( pad );
		}

		// XXX
		HandleInputOther();
	}
}

//-----------------------------------------------------------------------------

void PlayerFacet::HandleInputPad( ATG::GAMEPAD* pad )
{
	const short thresh = 9000;
	if (pad != NULL)
	{
		// Normal gameplay cursor movement
		if (pad->sThumbRY < -thresh)
		{
			ZoomOut();
		}
		//else if( m_minimap != NULL )
		//{	// If we're not holding down the right thumbstick, hide the minimap
		//	XuiElementSetShow( m_minimap, false );
		//}

		if (pad->sThumbRY > thresh)
		{
			ZoomIn();
		}

		short lx = pad->sThumbLX;
		short ly = pad->sThumbLY;
		if (abs(lx) > thresh)
		{
			float t = (float)lx / 32768.0f;
			m_cursorPosition.x += t * Config.CursorMoveRate * Global.GetDT();
		}
		
		if (abs(ly) > thresh)
		{
			float t = (float)ly / 32768.0f;
			m_cursorPosition.z -= t * Config.CursorMoveRate * Global.GetDT();
		}
			
		//constrain cursor to map
		float maxWorldX = World.Map.GetWorldWidth() - World.Map.TileRadius;//clip off the outer edge
		float maxWorldZ = World.Map.GetWorldHeight() - World.Map.GetDY()*0.5f;//clip off the outer edge

		if(m_cursorPosition.x < 0)
		{
			m_cursorPosition.x = 0;
		}
		else if (m_cursorPosition.x > maxWorldX)
		{
			m_cursorPosition.x = maxWorldX;
		}
		if(m_cursorPosition.z < 0)
		{
			m_cursorPosition.z = 0;
		}
		else if (m_cursorPosition.z > maxWorldZ)
		{
			m_cursorPosition.z = maxWorldZ;
		}		

		m_mousePosition = m_cursorPosition;

		// Only look at player input if no winner has been set
		if( (!Game.IsOver()) )
		{
			if (pad->wPressedButtons & XINPUT_GAMEPAD_A)
			{
				SelectButton();
			}
			if (pad->wPressedButtons & XINPUT_GAMEPAD_X)
			{
				XButton();
			}
			if (pad->wPressedButtons & XINPUT_GAMEPAD_Y)
			{
				YButton();
			}
			if (pad->wPressedButtons & XINPUT_GAMEPAD_B)
			{
				BButton();
			}
		}

			//pressing start button will bring up the in-game menu
			if ( (pad->wPressedButtons & XINPUT_GAMEPAD_START) )
			{
				if( !Game.IsOver() ) 
				{
					Xui.Signal( Signal::SetMenu( GetPlayer(), "InGameMenu.xur" ) );
				}
			}

			// don't show when game is already over
			if (!Game.IsOver())
			{
				// If the player is holding down either shoulder button, show the in game minimap
				bool shoulder_button_down = IsMiniMapButton( pad );
				if (shoulder_button_down && (m_minimap == NULL))
				{
					// Make sure the player has a hud before creating their minimap
					Player *player = GetPlayer();
					if ((player != NULL) && (player->GetHudInstance() != NULL))
					{
						m_minimap = ShowMiniMap( GetPlayerId() );
					}
				}
				m_minimap.SetVisible( shoulder_button_down );
			}

#ifndef RETAIL_BUILD
			// Clicking in the right thumbstick toggles the debug overlay
			if (pad->wPressedButtons & XINPUT_GAMEPAD_RIGHT_THUMB)
			{
				XuiDebugOverlay *overlay = XuiDebugOverlay::GetInstance();
				if (overlay != NULL )
				{
					bool visible = overlay->GetVisible();
					overlay->SetVisible( !visible );
				}
			}
#endif
		if (pad->bPressedLeftTrigger)
		{
				BaseEntity *target_entity = NULL;
				Player *player = GetPlayer();
				EntityId bldg_id = player->GetHudInstance()->GetActiveHudMessageBuilding();
				if( bldg_id != EntityId::Invalid )
				{
					BaseEntity *entity = EntityManager.FindBuildingById( bldg_id );
					target_entity = entity;
				}

				if( target_entity == NULL )
				{
			BuildingFacet *bldg = NextBuilding();
			if( bldg != NULL )
			{
						target_entity = bldg->GetParent();
					}
				}

				if( target_entity != NULL )
				{
					ResetView( target_entity->GetHexPosition() );
			}
		}

		if( pad->bPressedRightTrigger)
		{
			ResetView( m_parent->GetHexPosition() );
		}
	}
}

//-----------------------------------------------------------------------------

void PlayerFacet::HandleInputOther()
{
	const short thresh = 9000;

	// Normal gameplay cursor movement
	if ( g_KeyRY < -thresh)
	{
		ZoomOut();
	}

	if ( g_KeyRY > thresh)
	{
		ZoomIn();
	}
	g_KeyRY = 0;

	short lx = g_KeyLX;
	short ly = g_KeyLY;

	if (abs(lx) > thresh)
	{
		float t = (float)lx / 32768.0f;
		m_cursorPosition.x += t * Config.CursorMoveRate * Global.GetDT();
		m_mousePosition = m_cursorPosition;
	}
	
	if (abs(ly) > thresh)
	{
		float t = (float)ly / 32768.0f;
		m_cursorPosition.z -= t * Config.CursorMoveRate * Global.GetDT();
		m_mousePosition = m_cursorPosition;
	}

	// if the mouse is at the edges of the window, the window should scroll
	// currently, when this is the case g_MouseLX and g_MouseLY are changed
	// from 0 
	if ((abs(g_MouseLX) > 0 || abs(g_MouseLY) > 0) && m_bCanScroll )
	{
		float t = (float)g_MouseLX / 32768.0f;
		m_cursorPosition.x += t * Config.CursorMoveRate * Global.GetDT();
		m_mousePosition.x += t * Config.CursorMoveRate * Global.GetDT();

		t = (float)g_MouseLY / 32768.0f;
		m_cursorPosition.z -= t * Config.CursorMoveRate * Global.GetDT();
		m_mousePosition.z -= t * Config.CursorMoveRate * Global.GetDT();
	}
	//

	bool bMouseMove = false;
	if ( g_MouseLX != 0 && g_MouseLY != 0 && g_curMouseX != g_prevMouseX || g_curMouseY != g_prevMouseY )
	{
		bMouseMove = true;

		// switch m_bCanScroll from false to true when g_curMouse != g_prevMouse position
		// we are not using the bMouseMove value because it's possible that m_bCanScroll is true
		// when bMouseMove would be false
		m_bCanScroll = true;
	}

	if ( (abs(lx) < thresh || abs(ly) < thresh) && bMouseMove )
	{
		// figure out mouse cursor position based on current mouse
		// x/y position
		if ( m_camera != NULL )
		{
			Vector3 spNear( (float)g_curMouseX, (float)g_curMouseY, 0.0f );
			Vector3 spFar( (float)g_curMouseX, (float)g_curMouseY, 1.0f );
			Vector3 spNearWorld;
			Vector3 spFarWorld;

			D3DXVec3Unproject( &spNearWorld, &spNear, &m_camera->GetViewport(), 
				&m_camera->ProjectionMatrix(), &m_camera->ViewMatrix(), &m_camera->WorldMatrix() );
			
			D3DXVec3Unproject( &spFarWorld, &spFar, &m_camera->GetViewport(), 
				&m_camera->ProjectionMatrix(), &m_camera->ViewMatrix(), &m_camera->WorldMatrix() );
		

			int xdiff = abs( g_curMouseX - g_prevMouseX );
			int ydiff = abs( g_curMouseY - g_prevMouseY );


			Vector3 intersect;
			D3DXPLANE plane( 0.0f, 1.0f, 0.0f, 0.0f );
			D3DXPlaneIntersectLine( &intersect, &plane, &spNearWorld, &spFarWorld );

			m_cursorPosition.x = intersect.x;
			m_cursorPosition.z = intersect.z;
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

	if(m_mousePosition.x < 0)
	{
		m_cursorPosition.x = 0;
		m_mousePosition.x = 0;
	}
	else if (m_mousePosition.x > maxWorldX)
	{
		m_cursorPosition.x = maxWorldX;
		m_mousePosition.x = maxWorldX;
	}
	if(m_mousePosition.z < 0)
	{
		m_cursorPosition.z = 0;
		m_mousePosition.z = 0;
	}
	else if (m_mousePosition.z > maxWorldZ)
	{
		m_cursorPosition.z = maxWorldZ;
		m_mousePosition.z = maxWorldZ;
	}		

	// Only look at player input if no winner has been set
	if( (!Game.IsOver()) )
	{
		if (g_wPressedButtons & XINPUT_GAMEPAD_A)
		{
			SelectButton();
		}
		if (g_wPressedButtons & XINPUT_GAMEPAD_X)
		{
			XButton();
		}
		if (g_wPressedButtons & XINPUT_GAMEPAD_Y)
		{
			YButton();
		}
		if (g_wPressedButtons & XINPUT_GAMEPAD_B)
		{
			BButton();
		}

		if ( g_wPressedButtons & XINPUT_GAMEPAD_RIGHT_THUMB )
		{
			if( m_minimap == NULL )
			{
				// Make sure the player has a hud before creating their minimap
				Player *player = GetPlayer();
				if ((player != NULL) && (player->GetHudInstance() != NULL))
				{
					m_minimap = ShowMiniMap( GetPlayerId() );
				}
				//m_minimap.SetVisible( shoulder_button_down );
				//m_minimap = Xui.SceneCreate( "InGameMiniMap.xur", GetPlayerId(), NULL );
				//XuiSceneNavigateFirst( Xui.GetCanvas(), m_minimap, XUSER_INDEX_NONE );
			}
			else
			{
				m_minimap.SetVisible( true );
				//XuiElementSetShow( m_minimap, true );
			}
		}
		else
		{
			if( m_minimap != NULL )
			{	// If we're not holding down the right thumbstick, hide the minimap
				m_minimap.SetVisible( false );
				//XuiElementSetShow( m_minimap, false );
			}
		}
	}

	//pressing start or the back button will bring up the in-game menu
	//ToDo: David Bowman mentioned he had "plans" for the back button.
	if ( (g_wPressedButtons & XINPUT_GAMEPAD_BACK ) )
	{
		if( Game.IsOver() ) 
		{
			GetPlayer()->SetQuit();				
		}
	}
	else if ( (g_wPressedButtons & XINPUT_GAMEPAD_START) )
	{
		if( !Game.IsOver() ) 
		{
			Xui.Signal( Signal::SetMenu( GetPlayer(), "InGameMenu.xur" ) );
		}
	}

	if (g_bPressedLeftTrigger)
	{
		BuildingFacet *bldg = NextBuilding();
		if( bldg != NULL )
		{
			ResetView( bldg->GetParent()->GetHexPosition() );
		}
	}

	if( g_bPressedRightTrigger)
	{
		ResetView( m_parent->GetHexPosition() );
	}

	//Debug::Print( "c %d %d m %d %d\n", (int) m_cursorPosition.x, (int) m_cursorPosition.z, (int) m_mousePosition.x, (int) m_mousePosition.y );
}

//-----------------------------------------------------------------------------

void PlayerFacet::Update()
{
		// Todo: (if m_controller == NULL) return;
		HandleInput();

		// move the arrow pointer
#if 0
		GetParent()->SetWorldPosition( m_cursorPosition ); 
#else
		//GetPlayer()->GetCursor()->SetWorldPosition( m_cursorPosition ); 
#endif
			if( m_camera != NULL )
			{
				CameraUpdate();
				UpdateShoppingInterface();
			}

			//once we've moved we no longer have to check if we are moving
			if( (!HasMoved()) && (GetParent()->GetFacet<MovementFacet>()->IsMoving()) )
				m_hasMoved = true;
}

Player* PlayerFacet::GetPlayer()
{
	return PlayerManager.FindPlayer( m_playerId );
}

void PlayerFacet::ResetMinimap()
{
	XuiDestroyObject( m_minimap );
	m_minimap = NULL;
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

BuildingFacet* PlayerFacet::NextBuilding()
{
	Point pos = GetCursorHexPosition();
	TeamId team = GetPlayer()->GetTeam();
	BuildingList &list = EntityManager.GetBuildings();
	BuildingList sorted_list;
	BuildingFacet *pirate_base = NULL;
	int selected_index = -1;
	for( int i = 0; i < (int)list.size(); i++ )
	{
		BuildingFacet *bldg = list[i];
		if( bldg->GetParent()->GetTeam() == team )
		{
			if( bldg->GetShape() == BuildingFacet::ShapeEnum::PirateBase )
			{
				ASSERT_MESSAGE( pirate_base == NULL, "We assume the player only has one pirate base" );
				pirate_base = bldg;
			}
			else
			{
				if( bldg->GetParent()->GetHexPosition() == pos )
				{
					selected_index = sorted_list.size();
				}
				sorted_list.push_back( bldg );
			}
		}
	}

	// move to the next building (goes to first building in list if still -1)
	selected_index++;

	if( selected_index >= (int)sorted_list.size() )
	{
		// Note: returns NULL if no pirate base -> user created maps!
		return pirate_base;
	}
	return sorted_list[ selected_index ];
}

//-----------------------------------------------------------------------------

// Todo: make a general CursorMoved event?
EventSourceSignal HoverChange;

void PlayerFacet::UpdateShoppingInterface()
{
	ASSERT_MESSAGE( m_camera != NULL, "We should only be showing the shopping interface if the player has a camera" );
	if( m_camera == NULL )
	{
		return;
	}

	Point cursor = GetCursorHexPosition();
	std::vector<ShopFacet*> shops = EntityManager.FindFacets<ShopFacet>( cursor );
	BaseEntity* hover = NULL;
	BuildingFacet* build = EntityManager.FindBuilding( cursor );
	BaseEntity* ent = (build != NULL) ? build->GetParent() : World.Map.GetEntity( cursor );
	if (ent != NULL)
	{
		ShopFacet* facet = ent->GetFacet<ShopFacet>();
		if (facet != NULL)
		{
			shops.push_back( facet );
		}
		hover = ent;
	}

	if (hover != m_hoverEntity)
	{
		m_hoverEntity = hover;
		Signal::ResourceHover data(this,hover);
		HoverChange.Send( &data );
	}

	// TODO: Should we support multiple shop facets in the same hex?
	ShopFacet *shop = NULL;
	if( shops.size() > 0 )
	{
		shop = shops[0];
	}
	else if( cursor == GetParent()->GetHexPosition() )
	{
		// Special case if cursor is on ship while next to pirate base
		BuildingFacet *base = EntityManager.FindBase( GetParent()->GetTeam() );
		if( base != NULL )
		{
			ShopFacet* seller = base->GetParent()->GetFacet<ShopFacet>();
			if (seller)
			{
				//if the player is within range of the shop or if he hasn't moved yet, display the shop.
				if (seller->InShoppingLocation( GetPlayer() ))
				{
					shop = seller;
				}
			}
		}
	}

	if( shop != NULL && shop->WillSellTo(GetParent()) == false )
	{
		shop = NULL;
	}

	// If both m_currentShop and shop are NULL, no need to update
	if( m_currentShop != NULL || shop != NULL )
	{
		m_currentShop = shop;
		if( shop != NULL )
		{
			m_shopState = shop->GetShopState( GetPlayer() );
		}
	}
}

//-----------------------------------------------------------------------------

bool PlayerFacet::TryToBuyItem( int index )
{
	Player* player = GetPlayer();
	if (player == NULL)
	{
		ERROR( "Shouldn't happen" );
		return false;
	}

	// If client just bought something and hasn't heard back
	// from the server, don't allow purchasing of anything else
	if (player->IsWaitingForShoppingResponse())
		return false;

	// If no shop entity, early out
	ShopFacet *shop = GetCurrentShop();

	if (shop == NULL || shop->WillSellTo( GetParent() ) == false)
		return false;

	Good shopGood = shop->GetGood( index );

	if (shop->WillSellGood(shopGood, player))
	{
		// Don't allow any more shopping until we get a response from the server
		player->WaitForShoppingResponse();

		// Server/Client request to buy the item from the server
		Router.RequestShopPurchase(player, shop, index);

		// Note: the server immediately acts and clears Waiting for response.

		return true;
	}
	else
	{
		Audio.Instance.PlayCue(AudioCue::ShopPurchaseUnsuccessful);
	}
	return false;
}
