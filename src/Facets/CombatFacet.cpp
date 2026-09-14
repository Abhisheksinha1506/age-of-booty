#include "stdafx.h"
#include "CombatFacet.h"
#include "Player\PlayerManager.h"
#include "UI\HudEvent.h"
#include "BuildingFacet.h"
#include "Audio.h"
#include "Network\Packets.h"
#include "Network\BasePacket.h"
#include "ParticleSystem\ParticleManager.h"
#include "World\World.h"
#include "Modes\PlayMode.h"

static SharpMap<Player*, float> s_lastAttackOnPlayer;
static float AttackLull = 4.0f; // time between attacks before it's considered a new event

const float ProjectileGravity = -250.0f;

#define DEBUG_COMBAT if(false)Debug::Print

//=============================================================================

CombatFacet::CombatFacet()
	:BaseFacet()
{
	m_data = NULL;
	m_health = 0;
	m_maxHealth = 0;
	m_cannons = 0;
	m_speed = 0.0f;
	m_nextAttack = 0;

    m_sendFullUpdatePacket = false;
    m_sendHealthUpdatePacket = false;

	m_invulnerable = false;

    m_timeDelayHealth = 0;
    m_nextHealthTick = 0.0f;

    m_lastAttackOnBuilding = 0;
}


CombatFacet::~CombatFacet()
{
	m_effectList.DestroyAll();
}

//-----------------------------------------------------------------------------

void CombatFacet::Reset()
{
	if (Network.IsServer())
	{
		RestoreHealth();
		m_nextAttack = 0.0f;
		m_unresolvedAttacks.Clear();
	}
}

//-----------------------------------------------------------------------------

void CombatFacet::SetHealth( int health )
{
	if (Network.IsServer() == false)
	{
		ERROR("Client trying to change server value?\n");
		return;
	}
	if( m_health != health )
	{
		m_health = health;
		m_sendHealthUpdatePacket = true;
	}
}


void CombatFacet::SetMaxHealth( int maxHealth )
{
	if (Network.IsServer() == false)
	{
		ERROR("Client trying to change server value?\n");
		return;
	}

	if (maxHealth != m_maxHealth)
	{
		m_maxHealth = maxHealth;
		m_sendFullUpdatePacket = true;
	}
}


void CombatFacet::SetCannons( int numCannons )
{
	if (Network.IsServer() == false)
	{
		ERROR("Client trying to change server value?\n");
		return;
	}

	if( m_cannons != numCannons )
	{
		m_cannons = numCannons;
		m_sendFullUpdatePacket = true;
	}
}


void CombatFacet::SetSpeed( float speed )
{
	if (Network.IsServer() == false)
	{
		ERROR("Client trying to change server value?\n");
		return;
	}
	if( m_speed != speed )
	{
		m_speed = speed;
		m_sendFullUpdatePacket = true;
	}
}

//-----------------------------------------------------------------------------

float CombatFacet::GetCombatRange()
{
	return Global.DistanceBetweenHexes * GetCannonRange();
}

//-----------------------------------------------------------------------------

const TargetList CombatFacet::GetCurrentTargets() const
{
	//copy the target list
	TargetList result;
	FOREACH_const(TargetList, m_targets, it)
	{
		result.push_back(*it);
	}
	return result;
}

//-----------------------------------------------------------------------------

#include "RenderableFacet.h"
#include "Player\Team.h"

void CombatFacet::SetTeam( TeamId team )
{
	if (team != m_team)
	{
		assert( team.IsValid() );

		m_team = team;

		// Todo: need sub-model color scheme?
		RenderableFacet* rf = GetParent()->GetFacet<RenderableFacet>();
		if (rf != NULL)
		{
			D3DCOLOR rgb = Team::GetColor( m_team );
			Vector4 color = Convert::ToColor(rgb);
			color.w = 1; // Alpha = 1
			rf->SetColor( color );
		}

		BuildingFacet * bf = GetParent()->GetFacet<BuildingFacet>();
		if( bf )
		{
			bf->SetTeamCaptor( team );//this sets the flag color.
		}
	}
}

//-----------------------------------------------------------------------------

void CombatFacet::AddTarget(CombatFacet* entity)
{
    if (entity != NULL)
    {
		EntityId entityId = entity->GetParent()->GetId();
		FOREACH(TargetList, m_targets, t)
		{
			if (*t == entityId)
			{
				return; // target already in list
			}
		}
		EntityId target = entity->GetParent()->GetId();
        m_targets.push_back( target );
    }
}

void CombatFacet::RemoveTarget(CombatFacet* entity)
{
    if (entity != NULL)
    {
		RemoveTarget( entity->GetParent()->GetId() );
    }
}

void CombatFacet::RemoveTarget(EntityId target)
{
	FOREACH(TargetList, m_targets, it)
	{
		if (*it == target)
		{
			m_targets.erase(it);
			break;
		}
	}
}

//-----------------------------------------------------------------------------

extern bool IsPlayer(BaseEntity* entity);
extern bool IsBuilding(BaseEntity* entity);

//-----------------------------------------------------------------------------

void CombatFacet::CheckDistress(CombatFacet* enemy)
{
    // Only the server checks distress and sends hud events
    if( Network.IsServer() == false)
        return;

    // Announce new attacks on Cities by Players
	float time = Global.GetElapsedGameTime();
    float delta = time - m_lastAttackOnBuilding;
    if (delta > AttackLull)
    {
        if (IsPlayer(GetParent()) && IsBuilding(enemy->GetParent()) && enemy->GetTeam().IsPlayer())
        {
			HudEvent e( HudEvent::TownAttacked, GetParent(), enemy->GetParent() );
            Router.SendHudEvent(e);
        }
    }

    Player* opponent = ToPlayer(enemy->GetParent());
    if( opponent != NULL)
    {
        if (s_lastAttackOnPlayer.ContainsKey(opponent) == false)
        {
            s_lastAttackOnPlayer.Add(opponent, 0.0f);
        }
        delta = time - s_lastAttackOnPlayer[opponent];
        if (delta > AttackLull)
        {
            if (Network.IsServer())
            {
				HudEvent e( HudEvent::EventType::PlayerAttacked, GetParent(), opponent->GetShip() );
                Router.SendHudEvent(e);
            }
        }
        s_lastAttackOnPlayer[opponent] = time;
    }

    m_lastAttackOnBuilding = time;
}

//-----------------------------------------------------------------------------

CombatResult CombatFacet::GetCombatResult(CombatFacet* attacker, CombatFacet* defender)
{
	CombatResult result = CombatResult::Invalid;

    if (!Network.IsServer())
    {
        return result;
    }

    // If guy being attacked is dead, or they're on the same team, abort
	if (defender->GetHealth() <= 0 || (defender->GetTeam() == attacker->GetTeam()))
    {
        return result;
    }

    // See how much damage the attacker will do
	float r1 = Global.Random.NextFloat();
	float r2 = Global.Random.NextFloat();
	DEBUG_COMBAT("ROLL: %g, %g\n", r1,r2);
    if ((attacker->HitChance() > r1) &&
        (defender->EvadeChance() <= r2))   // Todo: is the concept of evasion gone?
    {
        // attacker was successful and defender didn't dodge
		result = CombatResult::Hit;
		DEBUG_COMBAT("CombatFacet:: Hit\n");
    }
    else
    {
        // attacker missed or defender dodged
		result = CombatResult::Miss;
		DEBUG_COMBAT("CombatFacet:: Miss\n");
    }

    return result;
}

//-----------------------------------------------------------------------------

void CombatFacet::CreateAttackEffects(const UnresolvedAttack& attack)
{
	DEBUG_COMBAT("Time(%1.1f)  Attack with %d cannons\n", Global.GetElapsedGameTime(), m_cannons );

	Vector4 source = attack.Attacker.GetEntity()->GetWorldPosition();
	BaseEntity* targetEntity = attack.Defender.GetEntity();
	Vector4 target = targetEntity->GetWorldPosition();

	if (attack.Result == CombatResult::Miss)
    {
		// pick random point on circle around target
        Vector4 error(World.Map.TileRadius,0,0,0);
		Matrix rot = Matrix::CreateRotationY( Global.Random.NextFloat(0,2*PI) );
		error = Vector4::Transform(error, rot);
        target += error;
    }
	else
	{
		float accuracy = 45;  // in world units
		float angle = Global.Random.NextFloat(0,2*PI);
		float height = Global.Random.NextFloat(0,accuracy);
		Vector4 error( Math::Sin(angle)*accuracy, height, Math::Cos(angle)*accuracy, 0);
		target += error;
	}

	Audio.Instance.PlayCue3d(AudioCue::FireCannonBall, source, TeamId::Invalid);

    Player* player = ToPlayer( GetParent() );
    if (player != NULL)
    {
		player->ControllerVibration(VibrationEvent::ShipAttack);
    }

    if (Global.RenderFlags.ParticleEffects)
    {
		EffectArchetype* fx = NULL;
		if (attack.Result == CombatResult::Hit)
		{
			EFFECT_ARCHETYPE(hitShip,"ShipHit"); // Fiery explosion
			EFFECT_ARCHETYPE(hitTown,"TownHit"); // Chunky explosion
			EFFECT_ARCHETYPE(hitVillage,"VillageHit"); // Small chunks

			switch (targetEntity->GetTile()->GetType())
			{
			case Tile::VILLAGE:
				fx = hitVillage;
				break;
			case Tile::TOWN:
				fx = hitTown;
				break;
			case Tile::PLAYER:
			case Tile::FRIGATE:
				fx = hitShip;
				break;
			}
		}
		else if (attack.Result == CombatResult::Miss)
		{
			EFFECT_ARCHETYPE(missLand,"MissLand"); // Puff of dirt
			EFFECT_ARCHETYPE(missWater,"MissWater"); // Splash in water

			Point hexPos = World.Map.TilePosFromWorld( target );
			AudioCue::Id cue = AudioCue::Invalid;
			if (World.Map.IsWater( hexPos ))
			{
				fx = missWater;
				cue = AudioCue::MissWater;
			}
			else
			{
				fx = missLand;
				cue = AudioCue::MissLand;
			}

			Audio.Instance.PlayCue3d( cue, target, TeamId::Invalid );
		}
		ProjectileManager.CreateProjectile(source, target, fx);
    }
}

//-----------------------------------------------------------------------------

void CombatFacet::Attack(CombatFacet* enemy)
{
    // Don't attack if either me or my enemy is dead
    if (GetHealth() <= 0 || enemy->GetHealth() <= 0)
    {
        return;
    }

    if (Network.IsServer())
    {
		CheckDistress(enemy);

#if 0 // Todo: we're not doing anything with these stats so let's avoid a bunch of extra UpdateStats packets?
		BaseEntity *parent = GetParent();

		if( IsPlayer(parent) )
		{
			Player* player = ToPlayer( parent );
			player->IncrementStat( StatType::ShipShots );
		}
        else if (IsBuilding(parent))
        {
			TeamId team = parent->GetTeam();
			PlayerList players = PlayerManager.FindPlayers( team );
			FOREACH( PlayerList, players, it )
			{
				Player* player = (*it);
				player->IncrementStat( StatType::TownShots );
			}
        }
#endif

        CombatResult result = GetCombatResult(this, enemy);

		if (result != CombatResult::Invalid)
        {
            Vector4 source = GetParent()->GetWorldPosition();
			Vector4 target = enemy->GetParent()->GetWorldPosition() + Vector4(0,30,0,0);

			TrajectoryInfo fly;
            ProjectileManager.GetTrajectory(source, target, fly);
            Router.BroadcastUnresolvedAttack( UnresolvedAttack(this, enemy, fly.time, result) );

			m_nextAttack = Global.GetElapsedGameTime() + AttackRate();
        }
    }
}

//-----------------------------------------------------------------------------

void CombatFacet::FinishAttack(CombatFacet* attacker, CombatFacet* defender)
{
	ASSERT(defender != NULL);

	if (defender->GetHealth() <= 0)
	{
		HudEvent::EventType event_type = HudEvent::Invalid;
		BaseEntity* defender_entity = defender->GetParent();
		if (defender_entity != NULL)
		{
			Tile::TileType type = defender_entity->GetTile()->GetType();
			switch (type)
			{
			case Tile::PLAYER:
				event_type = HudEvent::PlayerDefeated;
				break;
			case Tile::FRIGATE:
				event_type = HudEvent::FrigateDefeated;
				break;
			case Tile::VILLAGE:
				event_type = HudEvent::VillageDefeated;
				break;
			case Tile::TOWN:
				event_type = HudEvent::TownDefeated;
				break;
			}
		}
		if (event_type != HudEvent::Invalid)
		{
			BaseEntity* attacker_entity = (attacker != NULL) ? attacker->GetParent() : NULL;
			HudEvent hev(event_type, attacker_entity, defender_entity);
			Router.SendHudEvent( hev );
		}
		if (attacker != NULL)
		{
			attacker->WonCombat(defender);
		}
		defender->LostCombat(attacker);
	}
}

//-----------------------------------------------------------------------------

bool IsTown(BaseEntity* entity)
{
	return (entity != NULL) && (entity->GetTile()->GetType() == Tile::TOWN);
}

//-----------------------------------------------------------------------------

void CombatFacet::HandlePacket(const DamagePacket& attack)
{
	BaseEntity* attacker_entity = EntityManager.FindEntityById( attack.m_attacker );
	BaseEntity* defender_entity = EntityManager.FindEntityById( attack.m_defender );

	CombatFacet* attacker = (attacker_entity != NULL) ? attacker_entity->GetFacet<CombatFacet>() : NULL;
	CombatFacet* defender = (defender_entity != NULL) ? defender_entity->GetFacet<CombatFacet>() : NULL;

	if (defender == NULL || defender->GetHealth() <= 0)
	{
		return; // target is already dead
	}

	// Client and Server handle vibration
	Player* player = ToPlayer( defender_entity );
    if (player != NULL)
    {	
		player->ControllerVibration( VibrationEvent::ShipHit );
    }

	// the server applies damage
	// and handles the results of combat
	if (Network.IsServer())
	{
		// Extension: low-frequency message the first time a town is attacked.
		// don't spam extra messages for other entities if we're not going to display them
		if (IsTown(defender_entity))
		{
			if (defender->GetHealthPercent() == 1.0f) // 100% health
			{
				if (attack.m_damage > 0)
				{
					// Only displayed for player owned towns.
					if (defender->GetTeam() != TeamId::Neutral)
					{
						HudEvent e( HudEvent::FirstBlood, attacker_entity, defender_entity );
						Router.SendHudEvent(e);
					}
				}
			}
		}

		defender->DoDamage( attack.m_damage );

		FinishAttack(attacker, defender);
	}
}

//-----------------------------------------------------------------------------

void CombatFacet::ResolveAttack(const UnresolvedAttack& attack)
{
	// If the game is over, don't resolve any more attacks to prevent
	// town ownership and therefore the scoreboard from changing
	if (!Network.IsServer() || Game.IsOver())
    {
        return; // the server handles the results of combat
    }

    CombatFacet* attacker = attack.Attacker.GetFacet<CombatFacet>();
    CombatFacet* defender = attack.Defender.GetFacet<CombatFacet>();
    CombatResult result = attack.Result;

	ASSERT(result != CombatResult::Invalid);
	if (result == CombatResult::Invalid)
    {
        return;
    }

    // If guy being attacked is dead, or they're on the same team, abort
	if (defender->GetHealth() <= 0 || defender->GetTeam() == attacker->GetTeam())
    {
        return;
    }

	BaseEntity* attacker_entity = attacker->GetParent();
	BaseEntity* defender_entity = defender->GetParent();

	if (result == CombatResult::Hit)
    {
		Router.ApplyDamage( attacker_entity, defender_entity, attacker->DamagePerShot() );

#if 0 // Todo?
        PlayerStats.HandleHit(attacker_entity,defender_entity);
#endif
    }
}

//-----------------------------------------------------------------------------

void CombatFacet::DoDamage(int damage)
{
	if (damage > 0)
	{
		if (m_invulnerable == false)
		{
			// Don't let health drop below 0
			int target_health = Math::Max(m_health - damage, 0);
			SetHealth(target_health);
			DEBUG_COMBAT("Damage: health = %d\n", m_health);

			if (GetParent()->OnDamage.IsValid())
			{
				GetParent()->OnDamage.Call();
			}
		}
	}
}

void CombatFacet::UpdateAttacks()
{
    float dt = Global.GetDT();

	//SharpVector<UnresolvedAttack>::reverse_iterator it;
    for (int i=m_unresolvedAttacks.size()-1; i>=0; i--)
    {
        UnresolvedAttack& attack = m_unresolvedAttacks[i];
        attack.Time -= dt;
        if (attack.Time < 0)
        {
			BaseEntity* defender = attack.Defender.GetEntity();
			BaseEntity *attacker = attack.Attacker.GetEntity();
			AudioCue::Id snd = AudioCue::Invalid;
			Vector4 spot;
			if( defender != NULL && attacker != NULL )
			{
				// defender may already be destroyed (ex. delayed attack on village)
				spot = defender->GetWorldPosition();
				
				//we only play HIT sounds here, miss sounds will be played later
				if( attack.Result == CombatResult::Hit )
				{
					// Todo: maybe there should be a general system to map object events to sounds?
					if( attacker->GetTile()->GetType() == Tile::PLAYER )
					{
						switch( defender->GetTile()->GetType() )
						{
						case Tile::PLAYER:
							snd = AudioCue::PlayerAttackPlayer;
							break;
						case Tile::TOWN:
							snd = AudioCue::PlayerAttackTown;
							break;
						case Tile::VILLAGE:
							snd = AudioCue::PlayerAttackVillage;
							break;
						case Tile::FRIGATE:
							snd = AudioCue::PlayerAttackFrigate;
							break;
						}
					}
					else if( defender->GetTile()->GetType() == Tile::PLAYER )
					{
						switch( attacker->GetTile()->GetType() )
						{
							case Tile::TOWN:
								snd = AudioCue::TownAttackPlayer;
								break;
							case Tile::VILLAGE:
								snd = AudioCue::VillageAttackPlayer;
								break;
							case Tile::FRIGATE:
								snd = AudioCue::FrigateAttackPlayer;
								break;
						}
					}
					else if( defender->GetTile()->GetType() == Tile::TOWN )
					{
						snd = AudioCue::FrigateAttackTown;
					}
					else if( defender->GetTile()->GetType() == Tile::FRIGATE )
					{
						snd = AudioCue::TownAttackFrigate;
					}
				}

				if (snd != AudioCue::Invalid)
				{
					Router.SoundCue( snd, TeamId::Invalid, defender->GetHexPosition() );
				}

				if (Network.IsServer())
				{
					ResolveAttack( attack );
				}
			}

            m_unresolvedAttacks.RemoveAt(i);
        }
    }
}

//-----------------------------------------------------------------------------

void CombatFacet::GetFiringData(__out Vector4& dir, __out float& coneAngle)
{
    // default Full sphere
	dir = Vector4::UnitZ;
    coneAngle = FiringAngle();

	// currently the Pirate Base is the only entity with a restricted firing angle
	if (coneAngle < 2*PI)
	{
		float lookAngle = GetParent()->GetHexAngleRadians();
		dir.y = 0;
		XMScalarSinCos(&dir.x, &dir.z, lookAngle);
	}
}

//-----------------------------------------------------------------------------

void CombatFacet::RefreshTargets()
{
#ifndef RETAIL_BUILD
	if (Global.DisableAI)
	{
		if (GetParent()->GetTile()->GetType() == Tile::PLAYER)
		{
			PlayerFacet* pf = GetParent()->GetFacet<PlayerFacet>();
			if (pf != NULL)
			{
				if (pf->GetPlayer()->IsAi())
				{
					// clear the target list
					while (!m_targets.empty())
					{
						EntityId id = m_targets.front();
						RemoveTarget( id ); // modified m_targets list
					}
					return; // no combat
				}
			}
		}
	}
#endif

	Vector4 world_pos = GetParent()->GetWorldPosition();

    // Remove old targets that are out of range, changed Team or ghosted
	if (!m_targets.empty())
	{
		std::vector<EntityId> kill_list;
		FOREACH(TargetList,m_targets,tt)
		{
			EntityHandle ent = *tt;
			CombatFacet* target = ent.GetFacet<CombatFacet>();
			if (target == NULL)
			{
				kill_list.push_back( *tt );
			}
			else
			{
				BaseEntity* target_parent = target->GetParent();
				if (!InFiringRange(target_parent->GetWorldPosition()) ||
					(target->GetTeam() == GetTeam()) ||
					target_parent->IsDead() ||
					target->HasAmnesty())
				{
					kill_list.push_back( *tt );
				}
			}
		}
		FOREACH(std::vector<EntityId>,kill_list,it)
		{
			RemoveTarget( *it );
		}
	}

    float combat_range = GetCombatRange();

    // Add any new targets that just came into range
	EntityVector entities;
	EntityManager.FindAllEntitiesInRange(entities, world_pos, combat_range, GetParent());
	FOREACH(EntityVector, entities, eit)
    {
		BaseEntity* entity = *eit;
        CombatFacet* target = entity->GetFacet<CombatFacet>();

		// Only add target if doesn't have amnesty and its Team is different then mine
		if ((target != NULL) && (target->HasAmnesty() == false) && (target->GetTeam() != GetTeam()))
        {
			bool valid_target = true;
			switch (entity->GetTile()->GetType())
			{
			// Don't allow anything to shoot at pirate bases (or bombs)
			case Tile::BOMB:
			case Tile::BASE:
				break;

			default:
				// some entities like Pirate Base have limited firing angle
				if (InFiringRange(entity->GetWorldPosition()))
				{
					AddTarget(target);
				}
				break;
			}
        }
    }
}

//-----------------------------------------------------------------------------

void CombatFacet::UpdateDamageFX(EffectArchetype* arch)
{
	// Are we already playing that effect?
	ParticleEffect* eff = m_effectList.GetSingleEffect();
	EffectArchetype* current = (eff != NULL) ? eff->GetArchetype() : NULL;
	if (arch != current)
	{
		// ASSUME: one effect and it belongs to damage
		m_effectList.DestroyAll();

		ParticleEffect* fx = ParticleManager.CreateEffect(arch);
		if (fx != NULL)
		{
			m_effectList.Add(fx);
		}
	}

	// Always update transform for moving objects.
	Matrix mat;
	GetParent()->GetTransform(mat);
	m_effectList.SetTransform(mat);
}

//-----------------------------------------------------------------------------

#define TOWN_MAJOR_DAMAGE	3	// health <= value
#define TOWN_MINOR_DAMAGE	7	// health <= value

#define SHIP_MAJOR_PERCENT	33	// (0..100) <= value
#define SHIP_MINOR_PERCENT	66	// (0..100) <= value

//-----------------------------------------------------------------------------

void CombatFacet::UpdateEffects()
{
	Tile::TileType type = GetParent()->GetTile()->GetType();
	switch (type)
	{
	case Tile::TOWN:
		{
			EFFECT_ARCHETYPE(minorFX, "TownDamageMinor");
			EFFECT_ARCHETYPE(majorFX, "TownDamageMajor");
			EFFECT_ARCHETYPE(plunderedFX, "TownPlundered");

			// What effect should we be playing?
			EffectArchetype* arch = NULL;
			int max_health = GetMaxHealth();
			if (max_health > 0)
			{
				int abs = GetHealth();
				if (abs <= TOWN_MAJOR_DAMAGE)
				{
					arch = majorFX;
				}
				else if (abs <= TOWN_MINOR_DAMAGE)
				{
					arch = minorFX;
				}
			}
			else if (max_health == 0)
			{
				// If max health of a town is 0, assume it's plundered
				arch = plunderedFX;
			}
			UpdateDamageFX(arch);
		}
		break;

	case Tile::FRIGATE:
	case Tile::PLAYER:
		{
			EFFECT_ARCHETYPE(minorFX,"ShipDamageMinor");
			EFFECT_ARCHETYPE(majorFX,"ShipDamageMajor");

			// What effect should we be playing?
			EffectArchetype* arch = NULL;
			if (GetMaxHealth() > 0)
			{
				int pct = 100 * GetHealth() / GetMaxHealth();
				if (pct < SHIP_MAJOR_PERCENT)
				{
					arch = majorFX;
				}
				else if (pct < SHIP_MINOR_PERCENT)
				{
					arch = minorFX;
				}
			}
			UpdateDamageFX(arch);
		}
		break;
	}
}

//-----------------------------------------------------------------------------

void CombatFacet::Update()
{
	PERF_TIMING( "Combat" );

	// Update effects on the server and on clients
	UpdateEffects();

	if (!Network.IsServer())
	{
		// Only do the rest of the update on the server
		return;
	}

    float time = Global.GetElapsedGameTime();

    // Flush connections to dead players
	if (m_team != TeamId::Neutral)
    {
		int count = PlayerManager.NumPlayersOnTeam(m_team);
        if (count == 0) // no active players?
        {
			SetTeam(TeamId::Neutral);
        }
    }

	// Only try to attack if we have cannons
	if( GetCannons() > 0 )
	{
		RefreshTargets();
		UpdateAttacks();        // Resolve any previous attacks that just hit

		// If we can attack, attack the next target
		if (!m_targets.empty() && time >= m_nextAttack)
		{
			EntityHandle ent = m_targets.front();
			CombatFacet* target = ent.GetFacet<CombatFacet>();
			if (target != NULL) // is target still valid?
			{
				Attack(target);

				// Move the target we just shot at to the back of the list
				RemoveTarget(target);
				AddTarget(target);
			}
		}

		// If we're not visible, update amnesty timer
		if (m_visible == false)
		{
			// Reset amnesty if we don't have any targets.  It's okay to set this
			// when we're visible since it will just be ignored and it avoids
			// always searching for an attached player facet to check ghost state
			if (m_targets.empty())
			{
				m_amnestyTimer = Config.GhostCombatAmnesty;
			}
			else
			{
				// Update our amnesty timer if we're invisible (clamped to 0)
				m_amnestyTimer = Math::Max(0.0f, m_amnestyTimer - Global.GetDT());
			}
		}
	}

    // Check if health should be ticked up over time
    if (m_timeDelayHealth > 0)
    {
        m_nextHealthTick += Global.GetDT();
        if (m_nextHealthTick >= GetBuildHealthTime())
        {
            m_nextHealthTick -= GetBuildHealthTime();
            AddHealth(1);
            m_timeDelayHealth--;
        }
    }

    // If anything changed in the facet, send updates to clients
    if (m_sendFullUpdatePacket || m_sendHealthUpdatePacket)
    {
        if (m_sendFullUpdatePacket)
        {
            Router.UpdateCombatFacet(this);
        }
        else if (m_sendHealthUpdatePacket)
        {
			Router.SetHealth(this);
        }
        m_sendFullUpdatePacket = false;
        m_sendHealthUpdatePacket = false;
    }
}

//-----------------------------------------------------------------------------

void CombatFacet::HandlePacket(const class UnresolvedAttackPacket& packet)
{
	// Early out if we're in play mode but no time has elapsed yet.
	// Because these packets are VDP, they can arrive before we get the
	// Game Started message, which is sent over TCP.  When this happens
	// we want to avoid playing combat sounds.
	if (Global.GetActiveMode()->GetClassId() == PlayMode::StaticClassId())
	{
		PlayMode *play_mode = (PlayMode*)Global.GetActiveMode();
		if (play_mode->GetElapsedGameTime() == 0.0f)
		{
			return;
		}
	}

	ASSERT(GetParent()->GetId() == packet.m_attacker);

    BaseEntity* ent;
	ent = EntityManager.FindEntityById( packet.m_attacker );
	if (ent == NULL)
	{
		WARNING("Unable to find entity Id: %d\n",packet.m_attacker);
		return;
	}
    CombatFacet* attacker = ent->GetFacet<CombatFacet>();
	ent = EntityManager.FindEntityById( packet.m_defender );
	if (ent == NULL)
	{
		WARNING("Unable to find entity Id: %d\n",packet.m_defender);
		return;
	}
    CombatFacet* defender = ent->GetFacet<CombatFacet>();
	CombatResult result = (CombatResult)packet.m_result.ToByte();

    // Shows visual effects of attack on both server and clients
	UnresolvedAttack attack(attacker, defender, packet.m_time, result);
    CreateAttackEffects(attack);

    m_unresolvedAttacks.Add(attack);
}

//-----------------------------------------------------------------------------

void CombatFacet::SetVisible(bool visible)
{
	m_visible = visible;

	// reset the amnesty timer if we're invisible
	m_amnestyTimer = visible ? 0.0f : Config.GhostCombatAmnesty;
}

//-----------------------------------------------------------------------------

void CombatFacet::Initialize(const CombatData& data)
{
	m_data = &data;
    m_health = data.InitialHealth;
    m_maxHealth = data.MaxHealth;
    m_cannons = data.InitialCannons;
    m_speed = data.InitialMoveRate;
	m_invulnerable = data.Invulnerable;
	m_visible = true;
	m_amnestyTimer = 0.0f;
}

void CombatFacet::HandlePacket(const UpdateCombatFacetPacket& packet)
{
	ASSERT(m_parent->GetId() == packet.m_entityId);

	SetTeam( packet.m_teamId );
    m_health = packet.m_health;
    m_maxHealth = packet.m_maxHealth;
    m_cannons = packet.m_cannons;
    m_speed = packet.m_speed;
}

void CombatFacet::HandlePacket(const SetHealthPacket& packet)
{
	m_health = packet.m_health;
}
