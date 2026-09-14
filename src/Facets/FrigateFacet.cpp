#include "stdafx.h"
#include "FrigateFacet.h"
#include "FloatingFacet.h"
#include "Network\Packets.h"
#include "World\World.h"
#include "World\SpawnManager.h"

extern TeamId GetTeam (BaseEntity* entity);

const float TimeToSink = 3.5f; // seconds

//-----------------------------------------------------------------------------

extern float Init(ResourceValues<int>& weights, const Tile* tile);

void FrigateFacet::SpawnLoot()
{
	const Tile* tile = GetParent()->GetTile();

	if (tile == NULL)
	{
		return;
	}

	ResourceValues<int> weights(0);
	float cardChance = Init(weights, tile);
	ResourceType res = ResourceManager::RandomResource(cardChance, weights);
	if (res != ResourceType::None)
	{
		int count = (res == ResourceType::Card) ? 1 : tile->m_lootCount;

		Point pos = GetParent()->GetHexPosition();
		Router.SpawnCrate(pos,res,count);
		// Note: crates automatically submerge
	}
}

//-----------------------------------------------------------------------------

void FrigateFacet::Update()
{
	//Frigates pick up crates so if they die you don't get double crates.
	if( Network.IsServer() )
	{
		bool dead = GetParent()->IsDead();
		if( !dead ) // don't pickup your own crate while sinking
		{
			FloatingFacet *floating = GetParent()->GetFacet<FloatingFacet>();
			if( (floating == NULL) || (floating->IsSinking() == false) )
			{
				BaseEntity* crate = EntityManager.FindEntityType(GetParent()->GetHexPosition(), Tile::CRATE);
				if( crate != NULL )
				{
					SpawnManager.DelaySpawn();
					Router.RemoveEntity( crate );	
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

#include "WhirlpoolFacet.h"

void Frigate_SignalHandler( class SignalHandler* self, BaseSignal& sig )
{
	BaseEntity* entity = static_cast<BaseEntity*>(self);
	ClassId msg = sig.GetClassId();
	TeamId team = GetTeam(entity);
	if (msg == WonCombatSignal::StaticClassId())
	{
        // If building is owned by player, give owner Victory Points
		WonCombatSignal& won = (WonCombatSignal&)sig;
		//Todo: m_cargo += 1; // increase loot?
	}
	else if (msg == LostCombatSignal::StaticClassId())
	{
		LostCombatSignal& lost = (LostCombatSignal&)sig;
		Router.SinkShip( entity, SinkType::Normal );
	}
	else if (msg == Signal::BeginSink::StaticClassId())
	{
		FloatingFacet *facet = entity->GetFacet<FloatingFacet>();
		if( facet != NULL )
		{
			Signal::BeginSink& sink = (Signal::BeginSink&)sig;
			facet->Sink( sink.Style );
			Audio.Instance.PlayCue3d(AudioCue::FrigateSinking, entity->GetWorldPosition(), TeamId::Invalid );
		}
	}
	else if (msg == Signal::DropLoot::StaticClassId())
	{
		if (Network.IsServer())
		{
			FrigateFacet* frig = entity->GetFacet<FrigateFacet>();
			if (frig != NULL)
			{
				frig->SpawnLoot();
			}
		}
	}
	else if (msg == Signal::EndSink::StaticClassId())
	{
        if (Network.IsServer())
        {
			Signal::EndSink& sink = (Signal::EndSink&)sig;
			if (sink.Style == SinkType::Whirl)
			{
				Point dest = WhirlpoolFacet::GetTeleportDestination( entity );
				Router.Teleport( entity, dest );
				Router.UnsinkShip( entity );
			}
			else
			{
				entity->SetDead();
			}
        }
	}
#if 0 // Todo: not needed anymore?
	else if (msg == FinishDeathSignal::StaticClassId())
	{
		FrigateFacet* facet = entity->GetFacet<FrigateFacet>();
		if (facet != NULL)
		{
			facet->FinishDeath();
		}
	}
#endif
}
