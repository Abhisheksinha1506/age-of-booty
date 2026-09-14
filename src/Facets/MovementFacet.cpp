#include "stdafx.h"
#include "MovementFacet.h"
#include "CombatFacet.h"
#include "Facets/FloatingFacet.h"
#include "Facets/RenderableFacet.h"
#include "World\World.h"

//-----------------------------------------------------------------------------
// Todo: ShipMoveRate?
//-----------------------------------------------------------------------------

//Todo: push current speed into facet or provide a general way for it to inquire?
float ShipMoveRate(BaseEntity* ship)
{
	CombatFacet* combat = GetFacet<CombatFacet>( ship );
	if (combat != NULL)
	{
		float speed = combat->GetSpeed();
		speed -= (Config.ShipSpeedDecreasePerCannon * combat->GetCannons());     // Slow player down based on number of cannons
#ifndef RETAIL_BUILD
		speed *= Global.DebugSpeedCheat;
#endif
		return speed;
	}
	return 0;
}

float MovementFacet::GetMoveRate()
{
	return ShipMoveRate( GetParent() );
}

float MovementFacet::GetTurnRate()
{
	float turn_rate = PI * GetMoveRate() / Config.ShipInitialMoveRate;
	return turn_rate;
}

//-----------------------------------------------------------------------------

MovementFacet::MovementFacet()
{
	Reset();
}

MovementFacet::~MovementFacet()
{
	ClearEffects();
}

//-----------------------------------------------------------------------------

void MovementFacet::Reset()
{
	m_moveProgress = 1.0f;
	m_direction = 0;
	m_targetAngle = 0;
	m_matrix = Matrix::Identity;
	m_blocker = EntityId::Invalid;

	ClearEffects();

	m_cachedWakeType = NoEffect;
	m_timeToNextCacheUpdate = 0.0f;
}

//-----------------------------------------------------------------------------

void MovementFacet::ClearEffects()
{
	m_wakeEffect.DestroyAndClear();
}

//-----------------------------------------------------------------------------

void MovementFacet::JumpTo( Point hex_pos )
{
	GetParent()->SetHexPosition( hex_pos );
	m_start = hex_pos;
	m_end = hex_pos;
	m_moveProgress = 1.0f;
}

//-----------------------------------------------------------------------------

#include "Network\BasePacket.h" // ShipData

void MovementFacet::HandlePacket( const ShipData& packet )
{
	bool changed = false;
	if (m_start != packet.m_position)
	{
		m_start = packet.m_position;
		changed = true;
	}
	if (packet.m_direction1 != Hex::DirectionEnum::Invalid)
	{
		Point newEnd = Hex::Add( packet.m_position, packet.m_direction1 );
		if (m_end != newEnd)
		{
			m_end = newEnd;
			changed = true;
		}

		// Make sure end point has been updated before updating blocker
		if (packet.m_blocked)
		{
			if (m_blocker == EntityId::Invalid)
			{
				RefreshBlocker();
			}
		}
		else
		{
			m_blocker = EntityId::Invalid;
		}

		const float slideTime = 0.1f;
		if (IsNotMoving() || changed)
		{
			// TODO: There can be some undesirable popping of ships when this case happens
			//       Ideally we should interpolate world position instead of move progress
			m_moveProgress.Set(packet.m_movement);
		}
		m_moveProgress.SetTarget( packet.m_movement, slideTime );
 		Vector4 a = World.Map.WorldPosFromTile( m_start );
		Vector4 b = World.Map.WorldPosFromTile( m_end );
		float t = m_moveProgress;
		Vector4 pos = Vector4::Lerp(a,b,t);
		GetParent()->SetWorldPosition(pos);
		SetTargetAngle();
#if 0
		Debug::Print("Packet %d,%d -> %d,%d -> %g\n", m_start.X,m_start.Y, m_end.X, m_end.Y, t);
#endif
	}
	else
	{
		m_end = m_start;
		m_moveProgress = packet.m_movement;
		GetParent()->SetHexPosition( m_start );
	}
}

//-----------------------------------------------------------------------------

void MovementFacet::SetTargetAngle()
{
	// update target direction
    const float Epsilon = 0.001f;
	Map& map = World.Map;
	Point curPos = GetParent()->GetHexPosition();
	Vector4 hex_world_pos = map.WorldPosFromTile(m_end);
	Vector4 cur_world_pos = map.WorldPosFromTile( curPos );
    Vector4 heading = hex_world_pos - cur_world_pos;
    if (heading.LengthSquared() > Epsilon)
    {
		m_targetAngle = (float)Math::Atan2(heading.x, heading.z) + PI;     // angle of 0 is north
    }
}

//-----------------------------------------------------------------------------

void MovementFacet::RefreshBlocker()
{
	Vector4 hex_world_pos = World.Map.WorldPosFromTile(m_end);

	// See if someone who blocks me is moving out of the hex I'm trying to move into
	m_blocker = EntityId::Invalid;
	EntityVector entities;
	EntityManager.FindAllEntitiesInRange( entities, hex_world_pos, Map::TileRadius * 1.25f, GetParent() );
	for( unsigned i = 0; i < entities.size(); i++ )
	{
		BaseEntity* entity = entities[i];
		const Tile *tile = entity->GetTile();
		if( tile != NULL && tile->IsBlocker() )
		{
			MovementFacet *movement = entity->GetFacet<MovementFacet>();
			if( movement != NULL && movement->IsMoving() && (movement->GetStart() == m_end) )
			{
				m_blocker = entity->GetId();
			}
		}
	}
}

void MovementFacet::MoveTo( Point hex_pos )
{
	ASSERT_MESSAGE( IsNotMoving(), "already moving?");
	m_moveProgress = 0;
	m_start = GetParent()->GetHexPosition();
	m_end = hex_pos;

	// Update target direction
	SetTargetAngle();

	RefreshBlocker();
}

//-----------------------------------------------------------------------------

    // return angle in range (A >= 0) and (A < 2*PI)
    static float FixAngle(float angle)
    {
        float twoPi = (2 * (float)PI) - 0.000001f;     // approximation to keep return value strictly less then 2pi
		float ret = (float)Math::IEEERemainder(angle, twoPi);
        if (ret < 0)
        {
            ret += twoPi;
        }
		ASSERT(ret >= 0 && Math::Abs(ret) < (float)(2 * PI));
        return ret;
    }

    static float SignToward(float src, float target)
    {
        // Note: assume angles are in range ( 0, 2*PI )
        if (src != target)
        {
            float delta = target - src;
			float sign = Math::Sign(delta);
			return (Math::Abs(delta) > PI) ? -sign : +sign;
        }
        return 0;
    }

//-----------------------------------------------------------------------------

void MovementFacet::UpdateTurn()
{
	if (CanMove())
	{
		float dt = Global.GetDT();
		float da = dt * GetTurnRate();
		float delta = FixAngle(m_targetAngle - m_direction);
		if (da >= Math::Abs(delta))
		{
			m_direction = m_targetAngle;
		}
		else
		{
			float sign = SignToward(m_direction, m_targetAngle);
			m_direction += da * sign;
			m_direction = FixAngle(m_direction);
		}
	}

	// clean
	Vector4 pos = m_matrix.GetTranslation();
	m_matrix = Matrix::CreateFromAxisAngle( Vector4::UnitY, m_direction );
	m_matrix.SetTranslation( pos );
}

//-----------------------------------------------------------------------------

void MovementFacet::UpdateWakeEffects()
{
	// What wake effect should we be playing?
	EFFECT_ARCHETYPE(slowWakeFX,"ShipWake");
	EFFECT_ARCHETYPE(fastWakeFX,"ShipFullSpeed");

	EffectArchetype* arch = NULL;
	if( IsMoving() )
	{
		// Don't get the player's speed every frame since that's expensive
		m_timeToNextCacheUpdate -= Global.GetDT();
		if( m_timeToNextCacheUpdate < 0.0f )
		{
			// Default is slow wake for everything that's not a player (ie. frigates)
			m_cachedWakeType = SlowWake;

			extern bool IsPlayer(BaseEntity* entity);
			if( IsPlayer(GetParent()) )
			{
				PlayerFacet *pf = GetParent()->GetFacet<PlayerFacet>();
				if( pf != NULL )
				{
					Player *player = pf->GetPlayer();
					if( player != NULL )
					{
						RenderableFacet *render = GetParent()->GetFacet<RenderableFacet>();
						if( render->IsInvisible() )
						{
							m_cachedWakeType = NoEffect;
						}
						else
						{
							if( player->GetNumUpgrades( Good::Type::ShipSpeed ) < Config.ShipMaxUpgradePerArea )
							{
								m_cachedWakeType = SlowWake;
							}
							else
							{
								m_cachedWakeType = FastWake;
							}
						}
					}
				}
			}
			// Check the player's speed again in about half a second
			m_timeToNextCacheUpdate += Global.Random.NextFloat( 0.45f, 0.55f );
		}
		switch(m_cachedWakeType)
		{
			case NoEffect: arch = NULL; break;
			case SlowWake: arch = slowWakeFX; break;
			case FastWake: arch = fastWakeFX; break;
		}
	}
	else
	{
		m_timeToNextCacheUpdate = 0.0f;
	}


	EffectArchetype* current = (m_wakeEffect != NULL) ? m_wakeEffect->GetArchetype() : NULL;
	if( arch != current )
	{
		ClearEffects();
		m_wakeEffect = ParticleManager.CreateEffect( arch );
	}

	if( m_wakeEffect != NULL )
	{
		Matrix mat;
		GetParent()->GetTransform(mat);
		m_wakeEffect->SetTransform(mat);
	}
}

//-----------------------------------------------------------------------------

void MovementFacet::Update()
{
	PERF_TIMING("Move");

	// stores results in m_matrix
	UpdateTurn(); 

	// update before movement to prevent fx hiccup because IsMoving will be false for half a frame until the PathFindFacet feeds us the next point.
	UpdateWakeEffects();

	// use m_moveProgress to interpolate position
	if ( IsMoving() )
	{
		if (CanMove())
		{
			float dt = Global.GetDT();

			m_moveProgress.Update(dt); // support interpolation for network values

			float speed = GetMoveRate();
			m_moveProgress = Math::Min(1.0f, m_moveProgress + dt * speed);

			// If someone is moving out of the hex we're moving into,
			// clamp our movement progress to theirs.
			BaseEntity *blocker = EntityManager.FindEntity( m_blocker );
			if( blocker != NULL )
			{
				MovementFacet *movement = blocker->GetFacet<MovementFacet>();
				if( (movement != NULL) && (movement->GetStart() == this->GetEnd()) )
				{
					float max_progress = movement->GetProgress();
					FloatingFacet *floating = blocker->GetFacet<FloatingFacet>();
					if( (floating != NULL) && floating->IsSinking() )
					{
						// If blocker is sinking, allow us to move into hex
						max_progress += floating->GetPassableProgress();
						Math::Clamp( max_progress, 0.0f, 1.0f );
					}
					m_moveProgress = Math::Min<float>( m_moveProgress, max_progress );
				}
				else
				{
					m_blocker = EntityId::Invalid;
				}
			}
		}

		ASSERT( m_moveProgress >= 0.0f );

		Map& map = World.Map;
		Vector4 src = map.WorldPosFromTile( m_start );
		Vector4 dst = map.WorldPosFromTile( m_end );

		Vector4 pos = dst;
		if( m_moveProgress < 1.0f )
		{
			pos = Vector4::Lerp( src, dst, m_moveProgress );
		}
		else
		{
			m_start = m_end;
		}

		GetParent()->SetWorldPosition( pos );
	}

	GetParent()->SetOrientation( m_matrix );
}

//-----------------------------------------------------------------------------

bool MovementFacet::CanMove()
{
	bool can_move = true;

	// Todo: any other reasons to stop moving and turning?
	FloatingFacet *floating = m_parent->GetFacet<FloatingFacet>();
	if( floating != NULL )
	{
		can_move &= !floating->IsSinking();
	}

	return can_move;
}
