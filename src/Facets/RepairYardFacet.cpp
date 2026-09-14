#include "stdafx.h"
#include "RepairYardFacet.h"
#include "CombatFacet.h"
#include "PlayerFacet.h"

typedef std::vector<CombatFacet*> CombatList;

//-----------------------------------------------------------------------------

void RepairYardFacet::Clear()
{
	if (Network.IsServer())
	{
		std::vector<EntityId> deadList;
		for (RepairList::iterator it=m_repairList.begin(); it!=m_repairList.end(); ++it)
		{
			RepairItem& item = *it;
			deadList.push_back( item.GetEntityId() );
		}
		for (unsigned i=0; i<deadList.size(); ++i)
		{
			Router.StopRepair(this, deadList[i]);
		}
	}
	else // client deconstructor
	{
		for (RepairList::iterator it=m_repairList.begin(); it!=m_repairList.end(); ++it)
		{
			RepairItem& item = *it;
			item.KillEffect();
		}
	}
	m_repairList.clear();
}

//-----------------------------------------------------------------------------

RepairItem* RepairYardFacet::FindItem(EntityId entityId)
{
	RepairList::iterator it;
	for (it=m_repairList.begin(); it!=m_repairList.end(); ++it)
	{
		RepairItem& item = *it;
		if (item.GetEntityId() == entityId)
		{
			return &item;
		}
	}
	return NULL;
}
//-----------------------------------------------------------------------------

bool RepairYardFacet::IsRepairing(EntityId entityId)
{
	bool isRep = false;
	RepairItem *item = FindItem( entityId );
	if( item )
	{
		isRep = true;
	}
	return isRep;
}

//-----------------------------------------------------------------------------

#include "Network\Packets.h"

void RepairYardFacet::Handle(const RepairFxPacket& packet)
{
	EntityId entityId = packet.m_entityId;
	if (packet.m_state) // start effect?
	{
		RepairItem* item = FindItem(entityId);
		if (item == NULL)
		{
			RepairItem newItem(entityId);
			m_repairList.push_back(newItem);
			item = &m_repairList.back();
		}
		BaseEntity* fighter = EntityManager.FindEntity(entityId);
		if (fighter == NULL)
		{
			ERROR("Repair entity not found?\n");
			return;
		}

		const char* teamFX = "ShipRepair";
		TeamId teamId = this->GetParent()->GetTeam();
		if( teamId != TeamId::Invalid || teamId != TeamId::Neutral )
		{
			Team::TeamInfo *info = Team::GetTeamInfo( teamId );
			if( info )
			{
				teamFX = info->m_repairEffect.c_str();
			}
		}
		EffectArchetype* arch = ParticleManager.FindEffectByName( teamFX );
		if (arch != NULL)
		{
			ParticleEffect* fx = ParticleManager.CreateEffect(arch);
			Matrix xform;
			fighter->GetTransform(xform);
			fx->SetTransform( xform );
			item->SetEffect(fx);
		}
		else
		{
			WARNING("Unknown EffectArchetype = %s", teamFX);
		}
	}
	else // stop effect
	{
		RepairList::iterator it;
		for (it=m_repairList.begin(); it!=m_repairList.end(); ++it)
		{
			RepairItem& item = *it;
			if (item.GetEntityId() == entityId)
			{
				item.KillEffect();
				m_repairList.erase(it);
				break;
			}
		}
	}
}

//-----------------------------------------------------------------------------

#include "World\MapMarker.h"
#include "World\PortFinder.h"

void RepairYardFacet::Update()
{
	// effect locations need to be updated on client/server
	for (RepairList::iterator it=m_repairList.begin(); it!=m_repairList.end(); ++it)
    {
		RepairItem& item = *it;
		item.UpdateEffect();
	}

	if (!Network.IsServer())
	{
		return;
	}

	BaseEntity* my_entity = GetParent();
    CombatFacet* my_fighter = my_entity->GetFacet<CombatFacet>();

	TeamId my_team = (my_fighter != NULL) ? my_fighter->GetTeam() : TeamId::Neutral;

	Vector4 pos = GetParent()->GetWorldPosition();
	SharpVector<CombatFacet*> in_range;

	// Get list of ports for town or pirate lair
	PortFinder ports;
	ports.Find( my_entity );

	// Make a quick list of marked positions
	MapMarker spots;
	for (unsigned i=0; i<ports.NumPorts(); ++i)
	{
		spots.Set( ports.Get(i), true );
	}

	// We're only healing player ships nowadays.
	PlayerList playerList;
	PlayerManager.GetPlayerList(playerList);
	for (unsigned i=0; i<playerList.size(); ++i)
	{
		Player* player = playerList[i];
		if (spots.Get( player->GetHexPosition() )) // repair ships in port
		{
			CombatFacet* fighter = player->GetShip()->GetFacet<CombatFacet>();
			if (fighter->GetTeam() == my_team) // only repair friendly ships
			{
				if (fighter->GetHealth() != 0) // cannot repair dead ships
				{
					in_range.Add( fighter );
				}
			}
		}
	}

	// Shortcut for no repair work
	if (in_range.empty())
	{
		Clear();
		return;
	}

	// Find and remove fighters no longer in repair range
	// ones that are no longer allies and those that are dead
	std::vector<EntityId> stopList;
	for (RepairList::iterator it=m_repairList.begin(); it!=m_repairList.end(); ++it )
    {
		RepairItem& item = *it;
		EntityId entityId = item.GetEntityId();
		BaseEntity* entity = EntityManager.FindEntity(entityId);
		if (entity != NULL)
		{
			CombatFacet* fighter = entity->GetFacet<CombatFacet>();
			if (!in_range.Contains(fighter))
			{
				stopList.push_back( entityId );
				// note: StopRepair is responsible for removing items from the m_repairList
				// and it cannot be called in this loop because it would break the traverse
			}
		}
    }
	for (unsigned k=0; k<stopList.size(); ++k)
	{
		// Router.StopRepair can change m_repairList, so it
		// can't be called in the previous loop
		EntityId old = stopList[k];
		Router.StopRepair( this, old );
	}

	// Todo: ignore debug session pauses? (lower than 10fps)
	float dt = Math::Min(1.0f/10, Global.GetDT());

    // Update or add all fighters that are now in range of repair yard
    FOREACH(CombatList, in_range, f)
    {
		CombatFacet* fighter = *f;
		int health = fighter->GetHealth();
		int maxHealth = fighter->GetMaxHealth();
		EntityId entityId = fighter->GetParent()->GetId();
		RepairItem* item = FindItem(entityId);
		if (health < maxHealth) // any damage to repair?
        {
			float yardTime = 0;
            if (item != NULL)
            {
                yardTime = item->GetTime() + dt;
            }
			else // first time
			{
				RepairItem newItem(entityId);
				m_repairList.push_back(newItem);
				item = &m_repairList.back();

				Router.StartRepair( this, entityId );
			}

			// time in seconds to repair 100% damage
			float repairTime = my_entity->GetTile()->m_repairTime;

            // If time in range exceeds repair time, perform repair
            float pct = yardTime / repairTime;
			int points = (int)Math::Floor(pct * maxHealth);
            if (points > 0)
            {
                float actualPct = (float)points / maxHealth;
                float time = actualPct * repairTime;
                yardTime -= time; // yardTime is remainder of time after integer-based repair work
#if 0 // Todo: we're not doing anything with these so avoid extra UpdateStats packets?
				PlayerFacet *player_facet = fighter->GetParent()->GetFacet<PlayerFacet>();
				if( player_facet != NULL )
				{
					Player* player = player_facet->GetPlayer();
					player->AdjustStat( StatType::ShipRepairs, points );
				}
#endif
                fighter->AddHealth(points);
            }

			item->SetTime( yardTime );
        }
		else // full health
		{
			if (item != NULL)
			{
				Router.StopRepair(this, entityId);
			}
		}
    }
}

