#include "stdafx.h"
#include "BombFacet.h"
#include "Network\Packets.h"
#include "World\World.h"
#include "RenderableFacet.h"

int BombRange = 2;	// tiles

//-----------------------------------------------------------------------------

BombFacet::BombFacet()
{
	m_lifeTime = 0;
	m_effect = NULL;
	m_owner = PlayerId::Invalid;
}

BombFacet::~BombFacet()
{
	ClearEffects();
}

//-----------------------------------------------------------------------------

void BombFacet::ClearEffects()
{
	m_effect.DestroyAndClear();
}

void BombFacet::Reset()
{
	ResetTimer();
}

//-----------------------------------------------------------------------------

void BombFacet::ResetTimer()
{
	if (m_lifeTime > 0)
	{
		m_lifeTime = 0;
	}
}

void BombFacet::Detonate()
{
	float startTime = GetParent()->GetTile()->m_time1;
	if (m_lifeTime < startTime)
	{
		m_lifeTime = startTime; // advance to end phase
	}
}

//-----------------------------------------------------------------------------

void BombFacet::SetOwner( PlayerId bomberMan )
{
	m_owner = bomberMan;
}

//-----------------------------------------------------------------------------

void BombFacet::Update()
{
	BaseEntity* parent = GetParent();

	if (parent->IsDead())
	{
		return;
	}

	if (m_effect == NULL)
	{
		EFFECT_ARCHETYPE(arch,"BombFuse");
		m_effect = ParticleManager.CreateEffect(arch);
	}
	if (m_effect != NULL) // update the transform since bomb is floating
	{
		Matrix mat;
		GetParent()->GetTransform(mat);
		m_effect->SetTransform(mat);
	}

	m_lifeTime += Global.GetDT();

	float startTime = parent->GetTile()->m_time1;
	float flashTime = parent->GetTile()->m_time2;

	if (m_lifeTime >= startTime)
	{
		RenderableFacet* rend = parent->GetFacet<RenderableFacet>();
		if (rend != NULL)
		{
			rend->SetFlash(1);
		}
	}
	if (Network.IsServer())
	{
		if (m_lifeTime >= startTime+flashTime)
		{
			// don't destroy self in update
			// removed by map update
			parent->SetDead();

			ClearEffects();

			Router.TriggerVisualFX( parent, FxType::BombExplosion );

			TeamId bombTeam = TeamId::Invalid;
			Player* player = PlayerManager.FindPlayer( m_owner );
			if (player != NULL)
			{
				bombTeam = player->GetTeam();
			}

			int enemySunk = 0;
			EntityVector elist;
			EntityManager.FindEntitiesInRange(elist, parent->GetHexPosition(), BombRange, parent );
			for (unsigned i=0; i<elist.size(); ++i)
			{
				BaseEntity* entity = elist[i];
				Tile::TileType type = entity->GetTile()->GetType();
				switch (type)
				{
				case Tile::CRATE:
					if (Hex::Distance(parent->GetHexPosition(),entity->GetHexPosition()) < 2)
					{
						entity->SetDead();
					}
					break;
				case Tile::BOMB:
					if (Hex::Distance(parent->GetHexPosition(),entity->GetHexPosition()) < 2)
					{
						BombFacet* bomb = entity->GetFacet<BombFacet>();
						if (bomb != NULL)
						{
							bomb->Detonate();
						}
					}
					break;
				default: // player, frigate, town, village
					{
						CombatFacet* combat = entity->GetFacet<CombatFacet>();
						if (combat != NULL)
						{
							int health = combat->GetHealth();
							int maxHealth = combat->GetMaxHealth();
							if (health > 0)
							{
								int dist = Hex::Distance(parent->GetHexPosition(),entity->GetHexPosition());
								int dmg = 0;
								switch(dist)
								{
								case 0:
									dmg = Math::Max(9, maxHealth / 2);
									break;
								case 1:
									dmg = Math::Max(5, maxHealth / 3);
									break;
								}
								if (dmg > 0)
								{
									Router.ApplyDamage( parent, entity, dmg );

									// If a player killed something with this bomb, check achievement status
									if ((player != NULL) && (dmg >= health))
									{
										//If we destroy an emeny or neutral Town with a bomb we get an achievement
										if (entity->GetTile()->GetType() == Tile::TOWN)
										{
											BuildingFacet* building = entity->GetFacet<BuildingFacet>();
											if (building != NULL)
											{
												if (building->GetTeamOwner() != bombTeam)
												{
													Router.AwardAchievement( player, Achievement::Assault );
												}
											}
										}

										//If we sink two enemy ships we get an achievment.
										PlayerFacet * playerFacet = entity->GetFacet< PlayerFacet >();
										if( playerFacet && entity->GetTeam() != bombTeam)
										{
											++enemySunk;
										}
									}
								}
							}
						}
						break;
					}
				}
			}
			if( enemySunk >= 2)
			{
				if (player != NULL)
				{
					Router.AwardAchievement( player, Achievement::ShiverYeTimbers );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

