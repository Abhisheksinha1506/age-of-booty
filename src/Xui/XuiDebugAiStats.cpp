//-----------------------------------------------------------------------------
// Draws the name/health/cannon panel next to towns and ships
//
// MiniStats.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiDebugAiStats.h"
#include "Player\AICharacter.h"
#include "Player\PlayerManager.h"
#include "Facets\ShopGood.h"
#include "Facets\AIFacet.h"
#include "Facets\CargoFacet.h"
#include "Facets\FrigateFacet.h"
#include "UI\StringTable.h"
#include "World\World.h"

//-----------------------------------------------------------------------------

struct DebugAiStatPanel
{
	PlayerId m_playerId;
	EntityId m_entityId;
	Vector4 m_worldPosition;
	bool m_clampToScreen;
	bool m_shown;

	HXUIOBJ m_panel;
	XuiStateObject m_debugAiTactic;
	XuiStateObject m_debugAiTarget;
	XuiStateObject m_currentTacticText;
	XuiStateObject m_currentTacticTargetText;
	XuiStateObject m_currentTargetOwnerText;

	DebugAiStatPanel()
	{
		m_panel = NULL;
		m_shown = false;
	}
	~DebugAiStatPanel()
	{
		XuiDestroyObject( m_panel );
	}

	bool Create( PlayerId id, BaseEntity *entity, bool clampToScreen )
	{
		if( m_panel == NULL )
		{
			m_panel = Xui.SceneCreate( "DebugAiStats.xur", id );
		}
		else
		{
			ASSERT( id == m_playerId );
			XuiElementSetShow( m_panel, true );
		}
		
		m_shown = false;
		m_playerId = id;
		m_entityId = entity->GetId();
		m_clampToScreen = clampToScreen;
		FindItems();
		UpdateDisplay();
		return true;
	}

	void Destroy()
	{
		if( m_panel != NULL )
		{
			XuiElementSetShow( m_panel, false );
			m_shown = false;
		}
	}

	void Show()
	{
		if (!m_shown)
		{
			bool bStayVisible = true;
			XuiSceneNavigateForward( Xui.GetLayer(0), bStayVisible, m_panel, XUSER_INDEX_NONE );
			m_shown = true;
		}
	}

	void SetWorldPosition( Vector4 world_pos, Vector4 targetPos )
	{
		m_worldPosition = world_pos;

		Vector3 pivot;
		if( SUCCEEDED( XuiElementGetPivot( m_debugAiTactic, &pivot )))
		{
			Player *player = PlayerManager.FindPlayer( m_playerId );
			Camera3d *camera = (player != NULL) ? player->GetCamera() : NULL;
			if( camera != NULL )
			{
				Vector2 screenPos = camera->ProjectToViewport( m_worldPosition );
				Viewport viewport = camera->GetViewport();

				if( m_clampToScreen == true )
				{
					Vector2 alt_center;
					float w = (float)viewport.Width;
					float h = (float)viewport.Height;

					Vector4 vec = world_pos - player->GetCursorWorldPosition();
					vec.Normalize();
					vec *= w;
					alt_center = Vector2(w * 0.5f + vec.x, h * 0.5f + vec.z);

					// Move alt_center to a point on an ellipse near the edge of the screen
					float x_radius = w * 0.45f;
					float y_radius = h * 0.42f;

					// Find intersection between ellipse and line that passes through the center
					// x = a * b * xx / sqrt( (b*xx)^2 + (a*yy)^2 )
					// y = a * b * yy / sqrt( (b*xx)^2 + (a*yy)^2 )
					float xx = alt_center.x - w * 0.5f;
					float yy = alt_center.y - h * 0.5f;
					float v1 = y_radius * xx;
					float v2 = x_radius * yy;
					float scale = (x_radius * y_radius) / (float)Math::Sqrt(v1 * v1 + v2 * v2);
					alt_center.x = w * 0.5f + scale * xx;
					alt_center.y = h * 0.5f + scale * yy;

					float rot = (float)Math::Atan2(alt_center.y - h * 0.5f, alt_center.x - w * 0.5f);

					float d_alt = Vector2(alt_center - Vector2(w * 0.5f, h * 0.5f)).LengthSquared();
					float d_cen = Vector2(screenPos - Vector2(w * 0.5f, h * 0.5f)).LengthSquared();

					if (d_alt < d_cen)
					{
						screenPos = alt_center;
					}
				}

				Vector2 pos = Xui.ScreenToXui( Vector2( screenPos.x, screenPos.y ) );
				XuiElementSetPosition( m_debugAiTactic, &Vector3( pos.x - pivot.x, pos.y - pivot.y, 0 ) );

				if( SUCCEEDED( XuiElementGetPivot( m_debugAiTarget, &pivot )))
				{
					screenPos = camera->ProjectToViewport( targetPos );
					Vector2 pos = Xui.ScreenToXui( Vector2( screenPos.x, screenPos.y ) );
					XuiElementSetPosition( m_debugAiTarget, &Vector3( pos.x - pivot.x, pos.y - pivot.y, 0 ) );
				}
			}
		}
	}

	void FindItems()
	{
		XuiClass::ItemRef itemList[] =
		{
			{ &m_debugAiTactic,				"DebugAiTactic" },
			{ &m_debugAiTarget,				"DebugAiTarget" },
			{ &m_currentTacticText,			"CurrentTacticText" },
			{ &m_currentTacticTargetText,	"CurrentTacticTargetText" },
			{ &m_currentTargetOwnerText,	"CurrentTargetOwnerText" },
		};
		Xui.FindChildren( m_panel, itemList, countof(itemList) );
	}

	const WCHAR* GetEntityName( BaseEntity *ent )
	{
		PlayerFacet *player = ent->GetFacet<PlayerFacet>();
		if( player != NULL )
		{
			return player->GetName();
		}
		BuildingFacet *bldg = ent->GetFacet<BuildingFacet>();
		if( bldg != NULL )
		{
			return bldg->GetName();
		}
		const Tile* tile = ent->GetTile();
		if (tile != NULL)
		{
			if (tile->m_nameId != CRC::Invalid)
			{
				const char* tag = CRC::Lookup( tile->m_nameId );
				return StringTable::LookupId( tag );
			}
		}
		ERROR( "Don't know what to call this entity" );
		return L"<Unknown>";
	}

	void UpdateDisplay()
	{
		BaseEntity *ent = EntityManager.FindEntity( m_entityId );
		if( ent == NULL )
		{
			return;
		}
		else
		{
			m_currentTargetOwnerText.SetText( GetEntityName(ent) );
		}

		AIFacet *ai = ent->GetFacet<AIFacet>();
		if( ai != NULL )
		{
			const TacticsStack& tactics = ai->GetTacticsStack();
			const TacticalInfo* currentTactic = tactics.Front();

			const WCHAR* tacticText = L"";

			m_currentTacticText.SetText(tacticText);
			m_currentTacticTargetText.SetText(tacticText);

			if(currentTactic != NULL)
			{
				switch(tactics.Front()->GetTactic())
				{
				case AI_NONE:
					tacticText = L"AI_NONE";
					break;

				case AI_REPAIR:
					tacticText = L"AI_REPAIR";
					break;

				case AI_DEFEND_TOWN:
					tacticText = L"AI_DEFEND_TOWN";
					break;

				case AI_UPGRADE_SHIP:
					tacticText = L"AI_UPGRADE_SHIP";
					break;

				case AI_HIRE_WORKER:
					tacticText = L"AI_HIRE_WORKER";
					break;

				case AI_UPGRADE_TOWN:
					tacticText = L"AI_UPGRADE_TOWN";
					break;

				case AI_FETCH_CRATE:
					tacticText = L"AI_FETCH_CRATE";
					break;

				case AI_CAPTURE_TOWN:
					tacticText = L"AI_CAPTURE_TOWN";
					break;

				case AI_PLUNDER_VILLAGE:
					tacticText = L"AI_PLUNDER_VILLAGE";
					break;

				case AI_PLUNDER_FRIGATE:
					tacticText = L"AI_PLUNDER_FRIGATE";
					break;

				case AI_ASSIST:
					tacticText = L"AI_ASSIST";
					break;

				case AI_STEAL_INVENTORY:
					tacticText = L"AI_STEAL_INVENTORY";
					break;

				case AI_USE_GHOST_SHIP:
					tacticText = L"AI_USE_GHOST_SHIP";
					break;

				case AI_USE_POWDER_KEG:
					tacticText = L"AI_USE_POWDER_KEG";
					break;

				case AI_USE_WHIRLPOOL:
					tacticText = L"AI_USE_WHIRLPOOL";
					break;

				case AI_VISIT:
					tacticText = L"AI_VISIT";
					break;

				case MAX:
					tacticText = L"MAX";
					break;
				}

				m_currentTacticText.SetText(tacticText);

				Point targetPos = tactics.Front()->GetTargetPosition();
				EntityVector targetEntities = EntityManager.FindEntities( targetPos );
				if( 0 < targetEntities.size()
					&& targetEntities[0] )
				{
					BuildingFacet *bldg = targetEntities[0]->GetFacet<BuildingFacet>();
					if( bldg != NULL )
					{
						m_currentTacticTargetText.SetText( bldg->GetName() );
					}

					CargoFacet *cargo = targetEntities[0]->GetFacet<CargoFacet>();
					if( cargo != NULL )
					{
						m_currentTacticTargetText.SetText( L"Cargo" );
					}

					PlayerFacet *player = targetEntities[0]->GetFacet<PlayerFacet>();
					if( player != NULL )
					{
						m_currentTacticTargetText.SetText( player->GetName() );
					}

					FrigateFacet *frigate = targetEntities[0]->GetFacet<FrigateFacet>();
					if( frigate != NULL )
					{
						m_currentTacticTargetText.SetText( L"Frigate" );
					}
				}
				else
				{
					m_currentTacticTargetText.SetText( L"Unknown Target" );
				}
			}
		}
		else
		{
			m_currentTacticText.SetText( L"" );
			m_currentTacticTargetText.SetText( L"" );
		}
	}
};

struct DebugAiStatDisplay
{
	PlayerId m_playerId;
	std::vector<DebugAiStatPanel*> m_panels;
	int m_nextIndex;

	DebugAiStatDisplay( PlayerId id )
	{
		m_playerId = id;
		m_nextIndex = 0;
	}

	~DebugAiStatDisplay()
	{
		for( int i = 0; i < (int)m_panels.size(); i++ )
		{
			delete m_panels[i];
		}
	}

	void DestroyAll()
	{
		for( int i = 0; i < (int)m_panels.size(); i++ )
		{
			m_panels[i]->Destroy();
		}
		m_nextIndex = 0;
	}

	DebugAiStatPanel* Show( BaseEntity *ent, AIFacet *ai, bool clampToScreen )
	{
		DebugAiStatPanel *panel = NULL;
		if( ent != NULL )
		{
			while( m_nextIndex >= (int)m_panels.size() )
			{
				DebugAiStatPanel *new_panel = new DebugAiStatPanel();
				m_panels.push_back( new_panel );
			}
			panel = m_panels[m_nextIndex++];
			if( panel->Create( m_playerId, ent, clampToScreen ) )
			{
				if(ai->GetTacticsStack().Front() != NULL)
				{
					Point targetTile = ai->GetTacticsStack().Front()->GetTargetPosition();
					Vector4 targetWorldPos = World.Map.WorldPosFromTile( targetTile );

					Vector4 xyz = ent->GetWorldPosition();
					panel->SetWorldPosition( xyz, targetWorldPos );
					panel->Show();
				}
			}
		}
		return panel;
	}
};

//-----------------------------------------------------------------------------

typedef std::map< PlayerId, DebugAiStatDisplay* > DebugAiStatMap;
static DebugAiStatMap ToPlayerAI;

static DebugAiStatDisplay* GetDebugAiStatDisplay(PlayerId pid)
{
	DebugAiStatDisplay* play = NULL;
	if (pid != PlayerId::Invalid)
	{
		if (ToPlayerAI.find(pid) == ToPlayerAI.end())
		{
			ToPlayerAI[pid] = new DebugAiStatDisplay(pid);
		}
		play = ToPlayerAI[pid];
	}
	return play;
}

//-----------------------------------------------------------------------------
XuiDebugAiStats* XuiDebugAiStats::m_Instance = 0;

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

XuiDebugAiStats::XuiDebugAiStats()
: CustomXuiClass(L"DebugAiStats", XUI_CLASS_SCENE)
{
	ASSERT(m_Instance == NULL);
	m_Instance = this;

	InitializeMembers();
	Xui.UpdateSource.Request( UpdateFunctor() );

	m_DisplayAiDebug = false;
}

XuiDebugAiStats::~XuiDebugAiStats()
{
	ASSERT(m_Instance == this);

	Xui.UpdateSource.Cancel( UpdateFunctor() );
}

XuiDebugAiStats* XuiDebugAiStats::GetSingletonPtr()
{
	return m_Instance;
}

bool XuiDebugAiStats::ToggleDisplayAiDebug()
{
	m_DisplayAiDebug = !m_DisplayAiDebug;
	return m_DisplayAiDebug;
}

HRESULT XuiDebugAiStats::CreateInstance( HXUIOBJ hObj )
{
	return S_OK;
}

HRESULT XuiDebugAiStats::DestroyInstance()
{
	InitializeMembers();
	return S_OK;
}

bool XuiDebugAiStats::HandleInit( HXUIOBJ hObj )
{
	return false;	// keep passing Init event to anyone else who cares
}

void XuiDebugAiStats::OnUpdate()
{
	PlayerList plist;
	PlayerManager.GetPlayers<MatchNonQuitLocalHumanPlayers>( plist );
	FOREACH( PlayerList, plist, it )
	{
		Player *player = (*it);
		RefreshDisplay( player->GetPlayerId() );
	}
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void XuiDebugAiStats::InitializeMembers()
{
}

void XuiDebugAiStats::RefreshDisplay( PlayerId player_id )
{
	DebugAiStatDisplay* play = GetDebugAiStatDisplay( player_id );
	Player *player = PlayerManager.FindPlayer( player_id );
	Camera3d *camera = (play != NULL && player != NULL) ? player->GetCamera() : NULL;
	if (camera != NULL)
	{
		// Todo: why are we creating/destroying these panels every frame?
		play->DestroyAll();

		if(m_DisplayAiDebug)
		{
			EntityMap &entityList = EntityManager.GetEntities();
			FOREACH( EntityMap, entityList, e )
			{
				BaseEntity *entity = e->second;
				
				AIFacet *ai = entity->GetFacet<AIFacet>();
				CombatFacet *combat = entity->GetFacet<CombatFacet>();
				if( ai != NULL && combat != NULL )
				{
					BuildingFacet *bldg = entity->GetFacet<BuildingFacet>();
					if( (bldg == NULL) || bldg->GetShape() != BuildingFacet::ShapeEnum::PirateBase )
					{
						Vector2 center = camera->ProjectToViewport(entity->GetWorldPosition());
						bool should_draw = camera->InViewport( center, 128, 20 );

						bool clamp_to_screen = false;
						PlayerFacet *pf = entity->GetFacet<PlayerFacet>();
						if( pf != NULL )
						{	// always draw arrows to players on your team
							clamp_to_screen = (player->GetTeam() == combat->GetTeam());
						}

						if( should_draw || clamp_to_screen )
						{
							play->Show( entity, ai, clamp_to_screen );
						}
					}
				}
			}
		}
	}
}


#ifndef RETAIL_BUILD

#include "Util\DebugChannel.h"

VOID ToggleHudAI(int argc, char* argv[])
{
	bool state = XuiDebugAiStats::GetSingletonPtr()->ToggleDisplayAiDebug();
	DebugChannel.Printf("Hud AI Stats = %s", state ? "ON" : "OFF");
}

CONSOLE("ShowAI",ToggleHudAI,"Toggle hud AI display.");

#endif
