#include "stdafx.h"
#include "WhirlpoolFacet.h"
#include "Network\Packets.h"
#include "World\World.h"
#include "ParticleSystem\ParticleManager.h"
#include "FloatingFacet.h"
#include "MovementFacet.h"

//-----------------------------------------------------------------------------

WhirlpoolFacet::WhirlpoolFacet()
{
	m_lifeTime = 0;
	m_effect = NULL;
	m_owner = PlayerId::Invalid;
}

WhirlpoolFacet::~WhirlpoolFacet()
{
	ClearEffects();
}

//-----------------------------------------------------------------------------

void WhirlpoolFacet::Reset()
{
	m_lifeTime = 0;
}

void WhirlpoolFacet::ClearEffects()
{
	m_effect.DestroyAndClear();
}

//-----------------------------------------------------------------------------

bool WhirlpoolFacet::IsTeleporting()
{
	const Tile* tile = GetParent()->GetTile();
	float startTime = tile->m_time1;
	float teleportTime = tile->m_time2;

	float t = m_lifeTime - startTime;
	if (t > 0 && t < teleportTime)
	{
		return true;
	}
	return false;
}

static float Solve(float tt, int turns, float Accel, float tStart, float tEnd)
{
	float result = turns * 2*XM_PI;
	assert(tStart >= 0);
	assert(tEnd > tStart);
	float tDiff = tEnd - tStart;
	float Vel = (result  - Accel*tDiff*tDiff) / tDiff;
	assert(tt >= tStart);
	assert(tt <= tEnd);
	float t = tt - tStart;
	float angle = Vel*t + Accel*t*t;
	return angle;
}

//-----------------------------------------------------------------------------

#include "World\World.h"
#include "Util\PointEvaluator.h"

Point WhirlpoolFacet::GetTeleportDestination(BaseEntity* entity)
{
	Point result;
	Point whirlPos = entity->GetHexPosition();
	if (PickDestination(whirlPos, result))
	{
		return result;
	}
	return whirlPos;
}

bool WhirlpoolFacet::PickDestination(Point whirlPos, Point& result)
{
	int pool = World.GetPoolIndex( whirlPos );
	PointEvaluator eval;
	const int tries = 5;
	for (int i=0; i<tries; ++i)
	{
		Point spot;
		if (World.PickFromPool(spot,pool)) // pick a spot from the same pool
		{
			if (World.IsSailable(spot))
			{
				if (World.IsVacant(spot))
				{
					if (eval.Find(spot) == -1) // not listed?
					{
						// weight spots by distance from source
						int dist = Hex::Distance(whirlPos, spot);
						eval.Add( spot, dist );
					}
				}
			}
		}
	}
	// pick the furthest spot from the whirlpool
	return eval.PickMax( result );
}

//-----------------------------------------------------------------------------

void WhirlpoolFacet::SetOwner( PlayerId whirlpoolCreator )
{
	m_owner = whirlpoolCreator;
}

//-----------------------------------------------------------------------------

void WhirlpoolFacet::ResetTimer()
{
	float startTime = GetParent()->GetTile()->m_time1;
	if (m_lifeTime > startTime)
	{
		m_lifeTime = startTime;
		if (m_effect != NULL)
		{
			m_effect->SetTime( m_lifeTime );
		}
	}
}

//-----------------------------------------------------------------------------

void WhirlpoolFacet::Update()
{
	m_lifeTime += Global.GetDT();

	if (m_effect == NULL)
	{
		EFFECT_ARCHETYPE(arch,"Whirlpool");
		ParticleEffect* fx = ParticleManager.CreateEffect(arch);
		if (fx != NULL)
		{
			Matrix mat;
			GetParent()->GetTransform(mat);
			fx->SetTransform(mat);
			m_effect = fx;
		}
	}

#if FALSE // Not needed if we keep Effect instead of mesh?
	if (true)
	{
		const Tile* tile = GetParent()->GetTile();
		float startTime = tile->m_time1;
		float teleportTime = tile->m_time2;
		float endTime = tile->m_time3;

		BaseEntity* parent = GetParent();
		float t = m_lifeTime;
		float t1 =      startTime;
		float t2 = t1 + teleportTime;
		float t3 = t2 + endTime;
		float angle = 0;
		if (t < t1)
		{
			angle = Solve(m_lifeTime, 1, 0.15f, 0, t1);
		}
		else if (t < t2)
		{
			angle = Solve(m_lifeTime, 36, 0, t1, t2);
		}
		else if (t < t3)
		{
			angle = Solve(m_lifeTime, 1, -0.15f, t2, t3);
		}
		else
		{
		}
		Matrix mat = Matrix::CreateRotationY( angle );
		parent->SetDistortion( mat );
	}
#else
	if (Network.IsServer())
	{
		const Tile* tile = GetParent()->GetTile();
		float startTime = tile->m_time1;
		float teleportTime = tile->m_time2;
		float totalTime = startTime + teleportTime;
		float age = m_lifeTime;
		if (age >= totalTime)
		{
			// removed by map update
			GetParent()->SetDead();
		}
	}
#endif

	if (Network.IsServer())
	{
		if (IsTeleporting())
		{
			EntityVector elist;
			Point whirlPos = GetParent()->GetHexPosition();
			EntityManager.FindEntities( whirlPos, elist );
			for (unsigned i=0; i<elist.size(); ++i)
			{
				BaseEntity* entity = elist[i];
				if (entity == GetParent())
				{
					continue; // ignore self
				}
				Point dest;
				bool ok = PickDestination(whirlPos, dest);
				if (ok)
				{
					FloatingFacet* flow = entity->GetFacet<FloatingFacet>();
					if (flow != NULL)
					{
						bool sink = true;
						if (flow->IsSinking())
						{
							sink = false;
						}
						MovementFacet* move = entity->GetFacet<MovementFacet>();
						if (move != NULL)
						{
							if (move->GetProgress() < 0.75f)
							{
								sink = false; // don't sink until closer to middle
							}
						}
						if (sink)
						{
							// Award achievement if we teleport an enemy away who is next to our town
							Player *owner = PlayerManager.FindPlayer( m_owner );
							if (owner != NULL && owner->IsHuman())
							{
								// Check if sinking entity is a non-neutral enemy
								TeamId sinking_team = entity->GetTeam();
								if ( sinking_team.IsValid() &&
									(sinking_team != TeamId::Neutral) &&
									(sinking_team != owner->GetTeam()) )
								{
									// Check if sinking enemy is adjacent to one of our towns
									BuildingList owned_buildings = EntityManager.FindBuildings( owner );
									FOREACH( BuildingList, owned_buildings, it )
									{
										BuildingFacet *building = *it;
										if ((building->GetShape() == BuildingFacet::ShapeEnum::Town) &&
											(Hex::Distance(whirlPos,building->GetParent()->GetHexPosition()) == 1))
										{
											Router.AwardAchievement( owner, Achievement::FarewellMeBucko );
											break;
										}
									}
								}
							}

							Router.SinkShip(entity, SinkType::Whirl);
						}
					}
					else
					{
						// bombs explode too fast to worry about sucking
						WARNING("object ignored by whirlpool?\n");
						//Router.Teleport( entity, dest );
					}
				}
			}
		}
		else // add vibration to warn players about whirlpools
		{
			EntityVector elist;
			EntityManager.FindEntities( GetParent()->GetHexPosition(), elist );
			for (unsigned i=0; i<elist.size(); ++i)
			{
				BaseEntity* entity = elist[i];
				if (entity->GetTile()->GetType() == Tile::PLAYER)
				{
					Player* player = entity->GetFacet<PlayerFacet>()->GetPlayer();
					if (player != NULL)
					{
						if (!player->IsVibrating(VibrationEvent::ShipWhirl))
						{
							player->ControllerVibration(VibrationEvent::ShipWhirl);
						}
					}
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

