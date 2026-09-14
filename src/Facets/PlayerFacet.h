#pragma once
#include "BaseFacet.h"
#include "Render\Camera3d.h"
#include "Player\Team.h"
#include "Player\Player.h"
#include "UI\StringTable.h"

//=============================================================================
// PlayerFacet encapsulates player specific behaviour.  This class should make
// no assumptions about input.  This facet shouldn't care if it represents a
// human controlled player or an AI controlled player.
//=============================================================================
class PlayerFacet : public BaseFacet
{
	DEFINE_CLASS_ID( PlayerFacet );

public:

	PlayerFacet();
	virtual ~PlayerFacet();

	Camera3d* GetCamera();

	virtual void Reset(); // called by BaseEntity::ResetFacets()

public: // Public member functions --------------------------------------------
	virtual void Update();

	void HandleInput();
	ATG::GAMEPAD* GetGamePad();
	bool IsAlive();

	const WCHAR* GetName();
	void ZoomIn();
	void ZoomOut();
	void SelectButton();
	void BButton();
	void XButton();
	void YButton();

	Point GetCursorHexPosition();
	VECTOR GetCursorWorldPosition();
	void SetCursorPosition( Point pos );

    // Immediately move ship, cursor and camera to a new location
    void JumpTo(Point pos);
    // Immediately move cursor and camera view to location
    void ResetView(Point pos);

	void SetPlayer(Player* player);
	Player* GetPlayer();
	PlayerId GetPlayerId()
	{
		return m_playerId;
	}
	void SetController(PlayerController* pad);
	ShopFacet* GetCurrentShop() { return m_currentShop; }
	ShopState GetCurrentShopState() { return m_shopState; }

	// Destroys the player's xui minimap instance.  Needed when splitscreen
	// clients quit and which hud file is used changes
	void ResetMinimap();

	// return (false) if the player is still in their initial spawn position
	bool HasMoved() { return m_hasMoved; }

	void HandleInputPad( ATG::GAMEPAD* pad );
	void HandleInputOther( );

private: // Private member functions ------------------------------------------
	BuildingFacet* NextBuilding();
	void CameraUpdate();
	void UpdateShoppingInterface();
	bool TryToBuyItem( int index );

private: // Private variables -------------------------------------------------
	// TODO: Should camera be a part of player or should there be a CameraFacet?
	Camera3d *m_camera;

	PlayerController* m_controller;

	VECTOR m_cursorPosition;
	VECTOR m_mousePosition;

    // what tile is camera centered on?
    Point m_lastView;

    Point m_oldPosition;

	PlayerId m_playerId;
	// TODO: Is this okay?  What if the shop is destroyed?
	ShopFacet *m_currentShop;
	ShopState m_shopState;

	BaseEntity* m_hoverEntity;

	// this starts off (false) and gets set (true) the first time the player moves
	// it is used to allow shopping from the player's initial position
	bool m_hasMoved;
	float m_lastZoomOutTime;
	XuiStateObject m_minimap;

	bool m_mouseScrolling;
	bool m_bCanScroll;
};


//=============================================================================
// Inline implementation
//=============================================================================

inline ATG::GAMEPAD* PlayerFacet::GetGamePad()
{
	Player *player = GetPlayer();
	if( player != NULL )
	{
		return player->GetGamePad();
	}
	return NULL;
}


inline bool PlayerFacet::IsAlive()
{
	return true; // Todo?
}

inline const WCHAR* PlayerFacet::GetName()
{
	Player *player = GetPlayer();
	return (player != NULL) ? player->GetGamerTag() : StringTable::Lookup(IDS_PLAYER_NAME_NONE);
}

inline Camera3d* PlayerFacet::GetCamera()
{
	return m_camera;
}

inline void PlayerFacet::Reset()
{
	m_mousePosition = VECTOR::Zero;
	m_cursorPosition = VECTOR::Zero;
	m_lastView = Point(0,0);
	m_hasMoved = false;

	if( m_minimap != NULL )
	{
		XuiDestroyObject( m_minimap );
		m_minimap = NULL;
	}
}

inline VECTOR PlayerFacet::GetCursorWorldPosition()
{
	return m_cursorPosition;
}

inline void PlayerFacet::SetPlayer(Player* player)
{
	m_playerId = player->GetPlayerId();
	if( player->IsAi() )
	{
		if( m_camera != NULL )
		{
			delete m_camera;
		}
		m_camera = NULL;
	}
	else
	{
		if( m_camera == NULL )
		{
			m_camera = new Camera3d();
			m_camera->SetPlayerFacet(this);
		}
	}
}

inline void PlayerFacet::SetController(PlayerController* pad)
{
	m_controller = pad;
}

inline void PlayerFacet::CameraUpdate()
{
	// some players don't have cameras.
	if (m_camera != NULL)
	{
		m_camera->PanToTarget(m_mousePosition);
		m_camera->Update();
	}
}