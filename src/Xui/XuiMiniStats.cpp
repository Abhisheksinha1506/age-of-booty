//-----------------------------------------------------------------------------
// Draws the name/health/cannon panel next to towns and ships
//
// MiniStats.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiMiniStats.h"
#include "Facets\PlayerFacet.h"
#include "Facets\BuildingFacet.h"
#include "Facets\RenderableFacet.h"
#include "Facets\RepairYardFacet.h"
#include "Facets\ResourceFacet.h"
#include "Player\PlayerManager.h"
#include "Live\Voice.h"
#include "UI\StringTable.h"
#include "Util\Timing.h"

//-----------------------------------------------------------------------------

//Squircle Constants
const float WIDTH_OFFSET = 70.0f; //the offset size of the squircle UI
const float HEIGHT_OFFSET = 55.0f; //the offset size of the squircle UI
const float UI_OFFSET = 70.0f; //offset to compensate for the UI HUD screen
const float UI_OFFSET_LARGE = 110.0f; //percentage of space between the track and the edge of the screen
const float SQUIRCLE_RATIO = 0.5f; //ratio of ellipse to rectangle
static const float TitleSafePercent = 0.85f;

//constants used for positioning the friend arrow
const float XARROWOFFSET = 145.0f; //offset of the arrow in the x direction
const float YARROWOFFSET = 150.0f; //offset of the arrow in the y direction
const float XARROWDISTANCE = 60.0f; //the magnitude as in: (direction.x*magnitude)
const float YARROWDISTANCE = 40.0f; //the magnitude as in: (direction.y*magnitude)

const float YMINISTATOFFSET = -35.0f; // the Ministate panel is offset in the XUI file, we need to compensate for the data being off in XUI space

//-----------------------------------------------------------------------------

//Helper function for finding where the ray intersects one of the tracks
//Compliments Thomas Mauer.
//In: screenCenter - center of the screen
//    ellipsePoint - point on the ellipse
//    trackBounds[2] - the top left and bottom right corners of the track
//    scale - a float determining the amount of deformation to apply to the ellipse towards the track
//Out: out_intersect - the point on the squircle
static void FindSquirclePoint( Vector4 &screenCenter, Vector4 &ellipsePoint, Vector4 outerTrack[2], Vector2 &out_intersect )
{
	float dety = ellipsePoint.y - screenCenter.y;
	float detx = ellipsePoint.x - screenCenter.x;
	float t[4] = { -1.0f, -1.0f, -1.0f, -1.0f };
	if( dety != 0 )
	{
		t[0] = (outerTrack[0].y - screenCenter.y)/dety;
		t[1] = (outerTrack[1].y - screenCenter.y)/dety;
	}
	
	if( detx != 0 )
	{
		t[2] = (outerTrack[0].x - screenCenter.x)/detx;
		t[3] = (outerTrack[1].x - screenCenter.x)/detx;
	}

	float mint = -1.0f; //looking for the smallest positive t
	for( int i=0; i<4;i++ )
	{
		if( t[i] > 0 )
		{
			if( mint < 0 )
			{
				mint = t[i];
			}
			else
			{
				mint = Math::Min<float>(mint, t[i]);
			}
		}
	}

	ASSERT( mint >= 0 );
	Vector4 rectPoint = mint * (ellipsePoint - screenCenter) + screenCenter;
	Vector4 intersect = SQUIRCLE_RATIO * (ellipsePoint - rectPoint ) + rectPoint;
	out_intersect = Vector2(intersect.x, intersect.y);
}

//-----------------------------------------------------------------------------

struct MiniStatPanel
{
	Camera3d *m_camera;
	PlayerId m_playerId;
	EntityId m_entityId;
	Vector4 m_worldPosition;
	bool m_clampToScreen;
	bool m_shown;
	bool m_combat; //if we are playing the combat animation

	HXUIOBJ m_panel;
	XuiStateObject m_miniStats;
	XuiStateObject m_cannons;
	XuiStateObject m_cannon[4];
	XuiStateObject m_cannon_fg[4];
	XuiStateObject m_healthBackground;
	XuiStateObject m_healthForeground;
	XuiStateObject m_healthForegroundColor;
	XuiStateObject m_entityNameText;
	XuiStateObject m_friendArrow;
	XuiStateObject m_buildingResources;
	XuiStateObject m_buildingResourceContainer;
	XuiStateObject m_buildingResource[2];
	XuiStateObject m_buildingResourceActive[2];
	XuiStateObject m_voiceIcon;

	// cached values for optimization
	EntityId m_cached_entity_id;
	D3DCOLOR m_cached_team_color;
	int m_cached_num_cannons;
	int m_cached_num_building_resources;
	TeamId m_cached_owner;
	float m_cached_health_fg_width;
	float m_cached_health_fg_height;
	float m_cached_health_bg_width;
	float m_cached_health_bg_height;
	bool m_cached_isTalking;

	MiniStatPanel()
	{
		m_panel = NULL;
		m_camera = NULL;
		m_shown = false;
		m_combat = false;

		m_cached_entity_id = EntityId::Invalid;
		m_cached_team_color = -1;
		m_cached_num_cannons = -1;
		m_cached_num_building_resources = -1;
		m_cached_owner = TeamId::Invalid;
		m_cached_health_fg_width = -1.0f;
		m_cached_health_fg_height = -1.0f;
		m_cached_health_bg_width = -1.0f;
		m_cached_health_bg_height = -1.0f;
	}
	~MiniStatPanel()
	{
		XuiDestroyObject( m_panel );
	}

	bool Create( PlayerId id, BaseEntity *entity, bool clampToScreen )
	{
		if( m_panel == NULL )
		{
			const char* mini_stats_file = "MiniStats.xur"; // normal full-screen stats
			Player *player = PlayerManager.FindPlayer(id);
			if( player != NULL )
			{
				// optional version for split-screen
				mini_stats_file = player->GetMiniStatsXuiFile();
			}
			m_panel = Xui.SceneCreate( mini_stats_file, id );
			FindItems();
		}
		else
		{
			ASSERT( id == m_playerId );
			XuiElementSetShow( m_panel, true );
		}
		
		m_playerId = id;
		m_entityId = entity->GetId();
		m_clampToScreen = clampToScreen;
		UpdateDisplay();
		return true;
	}

	void Hide() // formerly Destroy()
	{
		if( m_panel != NULL )
		{
			XuiElementSetShow( m_panel, false );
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

	bool IsSinglePlayerView( Viewport & viewport )
	{
		return true;
	/*
		//kind of a hacky way to check for no split screen
		D3DDISPLAYMODE displayMode;
		Global.GetDevice()->GetDisplayMode( 0, & displayMode );

		return displayMode.Width == viewport.Width && displayMode.Height == viewport.Height;
	*/
	}

	void SetWorldPosition( Vector4 world_pos )
	{
		m_worldPosition = world_pos;

		Vector3 pivot;
		if( SUCCEEDED( XuiElementGetPivot( m_miniStats, &pivot )))
		{
			Player *player = PlayerManager.FindPlayer( m_playerId );
			Camera3d *camera = (player != NULL) ? player->GetCamera() : m_camera;
			if( camera != NULL )
			{
#ifndef NDEBUG
DisableFPUExceptions();
#endif
				Vector2 screenPos = camera->ProjectToViewport( m_worldPosition );
#ifndef NDEBUG
EnableFPUExceptions();
#endif

				Vector2 arrowPos;
				Viewport viewport = camera->GetViewport();
				XuiElementSetShow( m_friendArrow, false );

				bool do_combat_flash = false;
				float xuiPanelOffsetFix = 0; //this is a XUI space fix for an offset that was added to the XUI file.
				                             //  The minstats are used for two purposes, labeling items and pointing to them.
				                             //  The XUI file contains an offset to make the lable sit nicer, howerev the offset breaks the pointing case.

				if( m_clampToScreen == true )
				{
					D3DDISPLAYMODE displayMode;
					displayMode.Width = ATG::g_BackBufferWidth;
					displayMode.Height = ATG::g_BackBufferHeight;

					//Global.GetDevice()->GetDisplayMode( 0, & displayMode );

					float width_percent = (float)Config.TitleSafeWidthPercent;
					float height_percent = (float)Config.TitleSafeHeightPercent;
					float titleSaftyDistWidth = (displayMode.Width * (1.0f - TitleSafePercent)) * 0.5f * ((100.0f - width_percent) * 0.01f);
					float titleSaftyDistHeight = (displayMode.Height * (1.0f - TitleSafePercent)) * 0.5f * ((100.0f - height_percent) * 0.01f);

					Vector2 offsets = Xui.XuiToScreen( Vector2( WIDTH_OFFSET, HEIGHT_OFFSET ) );
					Vector2 uiOffset;
					if( IsSinglePlayerView( viewport ) ) 
					{
						uiOffset = Xui.XuiToScreen( Vector2( 0, UI_OFFSET_LARGE ) );
					}
					else
					{
						uiOffset = Xui.XuiToScreen( Vector2( 0, UI_OFFSET ) );
					}

					float viewX = offsets.x;
					if( viewport.X == 0 )
					{
						viewX += titleSaftyDistWidth;
					}
					float viewY = offsets.y;
					if( viewport.Y == 0 )
					{
						viewY += titleSaftyDistHeight;
					}

					float viewWidth = (float) viewport.Width - ( viewX + offsets.x );
					if( viewport.X + viewport.Width + 10 >= displayMode.Width )
					{
						viewWidth -= titleSaftyDistWidth;
					};
					float viewHeight = (float) viewport.Height - ( viewY + offsets.y + uiOffset.y ) ;
					if( viewport.Y + viewport.Height + 10 >= displayMode.Height )
					{
						viewHeight -= titleSaftyDistHeight;
					};

					//Track constants
					Vector4 outerTrack[2] = //dimensions of the track (HEIGHT offset not included)
					{
						Vector4( viewX, viewY, 0.0f ),
						Vector4( viewX + viewWidth, viewY + viewHeight, 0.0f ),
					};

					Vector2 centerPoint( viewX + ( viewWidth * 0.5f ), viewY + ( viewHeight * 0.5f ) );
					Vector2 alt_center;

				// on the 360, the cursor is always in the center of the screen. on PC, not true.
				// so instead of cursorPos here, we need the world position of the center of the screen...

					//Vector4 cursorPos = player->GetCursorWorldPosition();
					Vector4 cursorPos = camera->GetTarget();
					Vector4 vec = world_pos - cursorPos;

					vec.Normalize();
					vec *= viewWidth;
					alt_center = Vector2(centerPoint.x + vec.x, centerPoint.y + vec.z);

					// Move alt_center to a point on an ellipse near the edge of the screen
					float x_radius = viewWidth * 0.5f;// * 0.45f;
					float y_radius = viewHeight * 0.5f;// * 0.42f;

					// Find intersection between ellipse and line that passes through the center
					// x = a * b * xx / sqrt( (b*xx)^2 + (a*yy)^2 )
					// y = a * b * yy / sqrt( (b*xx)^2 + (a*yy)^2 )
					float xx = alt_center.x - centerPoint.x;
					float yy = alt_center.y - centerPoint.y;
					float v1 = y_radius * xx;
					float v2 = x_radius * yy;

					float denom = (float)Math::Sqrt( v1 * v1 + v2 * v2 );
					float scale;
					if ( denom > 0.0f )
					{
						scale = ( x_radius * y_radius ) / denom;
					}
					else
					{
						scale = 1.0f;
					}
					//float scale = (x_radius * y_radius) / (float)Math::Sqrt(v1 * v1 + v2 * v2);
					alt_center.x = centerPoint.x + scale * xx;
					alt_center.y = centerPoint.y + scale * yy;

					float rot = (float)Math::Atan2( alt_center.y - centerPoint.y, alt_center.x - centerPoint.x );

					float d_alt = Vector2( alt_center - centerPoint ).LengthSquared();
					float d_cen = Vector2( screenPos - centerPoint ).LengthSquared();

					if ( d_alt == 0.0f )
					{
						int dummy = 1;
					}

					if ( (d_alt < d_cen) && ( d_alt != 0.0f ) )
					{
						xuiPanelOffsetFix = YMINISTATOFFSET;

						D3DXQUATERNION rotation;
						D3DXQuaternionRotationYawPitchRoll( &rotation, 0, 0, rot );
						XuiElementSetRotation( m_friendArrow, &rotation );
						XuiElementSetShow( m_friendArrow, true );
						screenPos = alt_center;

						//Combat flash!
						BaseEntity *ent = EntityManager.FindEntity( m_entityId );
						if( ent != NULL )
						{
							CombatFacet *combatFacet = ent->GetFacet<CombatFacet>();
							do_combat_flash = (combatFacet != NULL) && (combatFacet->IsFighting());
						}

						Vector2 out_intersect;
						FindSquirclePoint( Vector4( centerPoint.x, centerPoint.y, 0.0f ),
										   Vector4( screenPos.x, screenPos.y, 0.0f ),
										   outerTrack,
										   out_intersect );

//						Debug::Print( "cp (%5d, %5d) sp (%5d, %5d) oi (%5d, %5d)\n", (int) centerPoint.x, (int) centerPoint.y, (int) screenPos.x, (int) screenPos.y, (int) out_intersect.x, (int) out_intersect.y );

						screenPos = out_intersect;
						Vector2 dir = screenPos - centerPoint;
						float dirLen = dir.Length();

						Vector2 arrowDist = Xui.XuiToScreen( Vector2( XARROWDISTANCE, YARROWDISTANCE ) );
						Vector2 arrowOffset = Xui.XuiToScreen( Vector2( XARROWOFFSET, YARROWOFFSET ) );

						if ( dirLen > 0.0f )
						{
							arrowPos = Vector2( ( dir.x / dirLen ) * arrowDist.x + arrowOffset.x, ( dir.y / dirLen ) * arrowDist.y + arrowOffset.y );
						}
						else
						{
							arrowPos = arrowOffset;
						}
					}
				}

				// Play or stop the combat flash animation if needed
				if (do_combat_flash != m_combat)
				{
					Xui.PlayAnimation( m_miniStats, do_combat_flash ? L"CombatFlash" : L"Off" );
					m_combat = do_combat_flash;
				}

				Vector2 pos = Xui.ScreenToXui( Vector2( screenPos.x, screenPos.y ) );
				pos.y += xuiPanelOffsetFix;
				Vector2 apos = Xui.ScreenToXui( Vector2( arrowPos.x, arrowPos.y ) );
				XuiElementSetPosition( m_miniStats, &Vector3( pos.x - pivot.x, pos.y - pivot.y, 0 ) );				
		
				if ( !do_combat_flash )
				{
					XuiElementSetPosition( m_friendArrow, &Vector3( apos.x, apos.y, 0 ) );
				}

			}
		}
	}

	void FindItems()
	{
		XuiClass::ItemRef itemList[] =
		{
			{ &m_miniStats,					"MiniStats" },
			{ &m_voiceIcon,					"VoiceIcon" },
			{ &m_cannons,					"Cannons" },
			{ &m_cannon[0],					"cannon_1" },
			{ &m_cannon[1],					"cannon_2" },
			{ &m_cannon[2],					"cannon_3" },
			{ &m_cannon[3],					"cannon_4" },
			{ &m_cannon_fg[0],				"cannon_fg_1" },
			{ &m_cannon_fg[1],				"cannon_fg_2" },
			{ &m_cannon_fg[2],				"cannon_fg_3" },
			{ &m_cannon_fg[3],				"cannon_fg_4" },
			{ &m_healthBackground,			"HealthBackground" },
			{ &m_healthForeground,			"HealthForeground" },
			{ &m_healthForegroundColor,		"HealthForegroundColor" },
			{ &m_entityNameText,			"EntityNameText" },
			{ &m_friendArrow,				"FriendArrow" },
			{ &m_buildingResources,			"BuildingResources" },
			{ &m_buildingResourceContainer,	"BuildingResourceContainer" },
			{ &m_buildingResource[0],		"Resource1" },
			{ &m_buildingResource[1],		"Resource2" },
			{ &m_buildingResourceActive[0],	"Resource1active" },
			{ &m_buildingResourceActive[1],	"Resource2active" },
		};
		Xui.FindChildren( m_panel, itemList, countof(itemList), NULL );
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
			if( bldg->GetShape() == BuildingFacet::ShapeEnum::Town )
			{
				return bldg->GetName();
			}
			else if( bldg->GetShape() == BuildingFacet::ShapeEnum::PirateBase )
			{
				CombatFacet *cf = ent->GetFacet<CombatFacet>();
				if( cf )
				{
					TeamId team = cf->GetTeam();
					return Team::GetName( team );
				}
			}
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
		return StringTable::Lookup(IDS_UNKNOWN);
	}

	void UpdateDisplay()
	{
		bool entity_changed = (m_entityId != m_cached_entity_id);
		m_cached_entity_id = m_entityId;

		BaseEntity *ent = EntityManager.FindEntity( m_entityId );
		if( ent == NULL )
		{
			return;
		}

		CombatFacet *combat = ent->GetFacet<CombatFacet>();
		if( combat != NULL )
		{
			Player *viewingPlayer = PlayerManager.FindPlayer( m_playerId );
			float scale = Xui.GetScreenScale();
			BuildingFacet *bf = ent->GetFacet<BuildingFacet>();
			TeamId buildingTeam = combat->GetTeam();
			// Get the team's color (force neutral to grey)
			{	// forcing scope of team_color to make sure cached value is good
				Team::TeamInfo *info = Team::GetTeamInfo( combat->GetTeam() );
				// Neutral teams are gray, plundered towns are white, everything else uses team color
				D3DCOLOR team_color = (info == NULL) ? (((bf != NULL) && bf->IsPlundered())?(0xFFFFFFFF):(0xFF808080)) : (info->m_color);
				if( team_color != m_cached_team_color )
				{
					// Set cannon colors
					for( int i = 0; i < countof(m_cannon_fg); i++ )
					{
						XuiFigureSetFill( m_cannon_fg[i], XUI_FILL_SOLID, team_color, NULL, 0, 0, &Vector2(1,1), &Vector2(0,0) );
					}

					// Set health bar color
					XuiFigureSetFill( m_healthForegroundColor, XUI_FILL_SOLID, team_color, NULL, 0, 0, &Vector2(1,1), &Vector2(0,0) );

					m_cached_team_color = team_color;
				}
			}

			{	// forcing scope of num_cannons to make sure cached value is good
				int num_cannons = Math::Min( (int)combat->GetCannons(), (int)countof(m_cannon_fg) );
				if( num_cannons != m_cached_num_cannons )
				{
					WCHAR named_frame[16];
					swprintf_s( named_frame, L"%dcannon", num_cannons );
					Xui.PlayAnimation( m_cannons, named_frame );
					m_cached_num_cannons = num_cannons;
				}
			}

			{
				// Assume number of resources hasn't changed...
				int num_resources = Math::Max(m_cached_num_building_resources, 0);
				if (bf == NULL)
				{
					// ... unless there is no building facet
					num_resources = 0;
				}
				else if (entity_changed)
				{
					// ... or the entity changed
					num_resources = 0;
					std::vector<ResourceFacet*> resources;
					bf->GetResources(resources);	// TODO: This is bad to do every frame
					for (unsigned i = 0; i < resources.size(); i++)
					{
						ResourceFacet *facet = resources[i];
						if ((num_resources <= 1) && (facet->GetNumWorkers() > 0))
						{
							ResourceType resource_type = resources[i]->GetResourceType();
							WCHAR *named_frame = NULL;
							switch(resource_type)
							{
								case ResourceType::Wood: named_frame = L"Wood"; break;
								case ResourceType::Gold: named_frame = L"Gold"; break;
								case ResourceType::Rum: named_frame = L"Rum"; break;
								default: ERROR( "Unknown resource type" );
							}
							if( named_frame != NULL )
							{
								Xui.PlayAnimation( m_buildingResource[num_resources], named_frame );
								Xui.PlayAnimation( m_buildingResourceActive[num_resources], named_frame );
							}
							num_resources++;
						}
					}
				}

				// Update capture town xui animation
				bool team_changed = (m_cached_owner != buildingTeam);
				m_cached_owner = buildingTeam;
				if (entity_changed || team_changed || Game.IsPaused())
				{
					// If the entity hasn't changed but the team did, play the
					// capture animation if town is on the viewing players's team
					if ((bf != NULL) && viewingPlayer && (buildingTeam == viewingPlayer->GetTeam() || Game.IsPaused()))
					{
						float elapsed = (bf == NULL) ? 0.0f : (Global.GetElapsedGameTime() - bf->GetCapturedTime());
						Xui.PlayAnimation( m_buildingResourceContainer, L"CaptureTown", elapsed );
					}
					else
					{
						// if it's not a building don't animate
						Xui.PlayAnimation( m_buildingResourceContainer, L"Normal" );
					}
				}

				if( num_resources != m_cached_num_building_resources  ||
					team_changed )
				{
					WCHAR named_frame[32];
					swprintf_s( named_frame, L"%dResource", num_resources );
					if( viewingPlayer && num_resources > 0 )
					{
						if( buildingTeam == viewingPlayer->GetTeam() )
						{
							swprintf_s( named_frame, L"%dResourceActive", num_resources );
						}
					}

					Xui.PlayAnimation( m_buildingResources, named_frame );
					m_cached_num_building_resources = num_resources;
				}

				m_cached_entity_id = m_entityId;
			}


			float pixels_per_health = 4.0f * scale;
			float health_bar_height = 10.0f * scale;

			float health_width = combat->GetHealth() * pixels_per_health;
			float max_width = combat->GetMaxHealth() * pixels_per_health;

			m_healthForeground.SetVisible(true);
			m_healthBackground.SetVisible(true);

			//only ships get the repairing animation
			bool isRepairing = false;
			bool isTalking = false;
			if( bf )
			{
				if( bf->GetShape() == BuildingFacet::ShapeEnum::Town )
				{
					if( bf->GetUpgradeLevel() == TownUpgrade::Enum::Plundered )
					{
						max_width = 20.0f * pixels_per_health;
						health_width = bf->GetCapturePercent() * max_width;
					}
				}
				if( bf->GetShape() == BuildingFacet::ShapeEnum::PirateBase )
				{
					m_healthForeground.SetVisible(false);
					m_healthBackground.SetVisible(false);
				}
			}
			else
			{
				//if we are a ship with health less than full health
				if( combat->GetHealth() < combat->GetMaxHealth() )
				{
					EntityVector result;
					float repairRange = Global.DistanceBetweenHexes * 2;
					EntityManager.FindAllEntitiesInRange( result, combat->GetParent()->GetWorldPosition(), repairRange, combat->GetParent() );
					for( unsigned i=0 ; i<result.size(); ++i )
					{
						BaseEntity *ent = result[i];
						// Quick test to ignore non-buildings since buildings are the only things with repair yards
						if (ent->GetTile()->IsBuilding())
						{
							RepairYardFacet *repYard = result[i]->GetFacet<RepairYardFacet>();
							if( repYard )
							{
								isRepairing = repYard->IsRepairing( combat->GetParent()->GetId() );
								if( isRepairing )
								{
									break;
								}
							}
						}
					}
				}
				PlayerFacet *pf = ent->GetFacet<PlayerFacet>();
				if( pf )
				{
					Player *player = pf->GetPlayer();
					if( player )
					{
						if( viewingPlayer )
						{
							//only display the voice icon if you are on the same team.
							if( viewingPlayer->GetTeam() == player->GetTeam() )
							{
								VoiceStatus status = Voice.GetVoiceStatus( player );
								isTalking = status == VoiceStatusEnum::Talking;
							}
						}
					}
				}
			}

			m_voiceIcon.SetVisible( isTalking );

			// If health_width is less than 2, the display starts looking strange
			health_width = Math::Max( health_width, 2.0f );

			Xui.UpdateAnimation( m_healthBackground, L"Flash", isRepairing );

			if( (health_width != m_cached_health_fg_width) || (health_bar_height != m_cached_health_fg_height) )
			{
				XuiElementSetBounds( m_healthForeground, health_width, health_bar_height );
				m_cached_health_fg_width = health_width;
				m_cached_health_fg_height = health_bar_height;
			}

			if( (max_width != m_cached_health_bg_width) || (health_bar_height != m_cached_health_bg_height) )
			{
				XuiElementSetBounds( m_healthBackground, max_width, health_bar_height );
				m_cached_health_bg_width = max_width;
				m_cached_health_bg_height = health_bar_height;
			}
			Vector3 pos( -max_width * 0.5f, 0, 0 ); 
			XuiElementSetPosition( m_healthBackground, &pos );
			XuiElementSetPosition( m_healthForeground, &pos );

			m_entityNameText.SetText( GetEntityName(ent) );

			PlayerFacet *target_player = combat->GetParent()->GetFacet<PlayerFacet>();
			m_clampToScreen = (viewingPlayer != NULL) && (target_player != NULL )&&
				(viewingPlayer->GetTeam() == combat->GetTeam());
		}
	}
};

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

MiniStatsManager::~MiniStatsManager()
{
	DestroyAll();
}

void MiniStatsManager::DestroyAll()
{
	for( unsigned i = 0; i < m_panels.size(); i++ )
	{
		delete m_panels[i];
	}
	m_panels.clear();
	m_nextIndex = 0;
}

void MiniStatsManager::HideAll() // formerly DestroyAll()
{
	for( unsigned i = 0; i < m_panels.size(); i++ )
	{
		m_panels[i]->Hide();
	}
	m_nextIndex = 0;
}

MiniStatPanel* MiniStatsManager::Show( Player* player, BaseEntity *ent, bool clampToScreen, Camera3d *camera )
{
	MiniStatPanel *panel = NULL;
	if( ent != NULL )
	{
		while( m_nextIndex >= (int)m_panels.size() )
		{
			MiniStatPanel *new_panel = new MiniStatPanel();
			m_panels.push_back( new_panel );
		}
		panel = m_panels[m_nextIndex++];
		PlayerId pid = (player != NULL) ? player->GetPlayerId() : PlayerId::Invalid;
		if( panel->Create( pid, ent, clampToScreen ) )
		{
			Vector4 xyz = ent->GetWorldPosition();
			panel->m_camera = camera;
			panel->SetWorldPosition( xyz );
			panel->Show();
		}
	}
	return panel;
}

void MiniStatsManager::RefreshDisplay( Player* player, Camera3d* setCamera )
{
	Camera3d *camera = (player != NULL) ? player->GetCamera() : setCamera;

	if (camera != NULL)
	{
		TeamId viewerTeam = TeamId::Invalid;
		if( player )
		{
			viewerTeam = player->GetTeam();
		}

		this->HideAll();

		EntityMap& entityList = EntityManager.GetEntities();
		FOREACH( EntityMap, entityList, e )
		{
			BaseEntity *entity = e->second;
			
			Tile::TileType tile_type = entity->GetTile()->GetType();
			switch (tile_type)
			{
			case Tile::BASE:
				{
					if( entity->GetTeam() == TeamId::Neutral )
					{
						//don't draw neutral bases
						break;
					}
					//else fall through
				}
			case Tile::PLAYER:
			case Tile::FRIGATE:
			case Tile::VILLAGE:
			case Tile::TOWN:
				{
					if (tile_type == Tile::PLAYER || tile_type == Tile::FRIGATE)
					{
						// For players and frigates, don't show ministats if their health is zero
						CombatFacet *combat = entity->GetFacet<CombatFacet>();
						if ((combat != NULL) && (combat->GetHealth() == 0))
						{
							// Early out if player or frigate has zero health
							// so they won't draw the ministats
							break;
						}
					}

					bool should_draw = false;
					bool clamp_to_screen = false;
#ifndef NDEBUG
DisableFPUExceptions();
#endif
					Vector2 center = camera->ProjectToViewport(entity->GetWorldPosition());
					should_draw = camera->InViewport( center, 128, 100 );
#ifndef NDEBUG
EnableFPUExceptions();
#endif
					PlayerFacet *pf = entity->GetFacet<PlayerFacet>();
					if( pf != NULL )
					{
						TeamId entityTeam = entity->GetTeam();
						bool enemy = (viewerTeam != entityTeam);
						if (enemy)
						{
							if (should_draw)
							{
								RenderableFacet* rend = entity->GetFacet<RenderableFacet>();
								if (rend != NULL)
								{
									bool ghost = rend->IsInvisible();
									if (ghost)
									{
										should_draw = false;
									}
								}
							}
						}
						else // always draw arrows to players on your team
						{
							clamp_to_screen = true;
						}
					}

					if( should_draw || clamp_to_screen )
					{
						this->Show( player, entity, clamp_to_screen, camera );
					}
				}
				break;
			}
		}
	}
}
