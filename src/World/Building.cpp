#include "stdafx.h"
#include "Building.h"
#include "Player\PlayerManager.h"
#include "EntityManager.h"
#include "Facets\CombatFacet.h"
#include "Facets\BuildingFacet.h"
#include "Facets\ResourceFacet.h"

bool IsPlayer(BaseEntity*);
Player* ToPlayer(BaseEntity*);

TeamId GetTeam (BaseEntity* entity)
{
	if (entity != NULL)
	{
		CombatFacet* combat = entity->GetFacet<CombatFacet>();
		if (combat != NULL)
		{
			return combat->GetTeam();
		}
	}
	return TeamId::Invalid;
}

void GiveLoot(Player* player, ResourceType resource, int count, Point hexPosition)
{
    // Early out if player or number of resources are no good
    if ((player == NULL) || (count <= 0))
        return;

	if (resource != ResourceType::None)
    {
		Cargo cargo;
        cargo.Add(resource, count);
	    player->GiveCargo(cargo);
	    Router.PickupCargoFX(player, resource, hexPosition);
    }
}

void Town_SignalHandler( class SignalHandler* self, BaseSignal& sig )
{
	BaseEntity* entity = static_cast<BaseEntity*>(self);
	BuildingFacet* building = entity->GetFacet<BuildingFacet>();
	ASSERT(building != NULL);
	ClassId msg = sig.GetClassId();
	if (msg == WonCombatSignal::StaticClassId())
	{
		// TODO: Update stats for building winning combat?
	}
	else if (msg == LostCombatSignal::StaticClassId())
	{
		LostCombatSignal& lost = (LostCombatSignal&)sig;

		bool give_resource_per_worker = false;

		Player* player = ToPlayer(lost.Opponent->GetParent());
		CombatFacet* fighter = entity->GetFacet<CombatFacet>();

		TeamId team = (fighter != NULL) ? fighter->GetTeam() : TeamId::Invalid;

		if (player != NULL)
		{
			if ( team != player->GetTeam())
			{
				// Give 1 resource per worker if we just beat city or town
				give_resource_per_worker = true;
			}
		}

		// Note: villages are plundered and not captured!
		if (building->GetShape() == BuildingFacet::ShapeEnum::Village)
        {
            // plundered, health is already zero
            entity->SetDead();
			if (fighter != NULL)
			{
				fighter->SetCannons(0);
			}
			Router.TriggerVisualFX(entity, FxType::VillageDeath);
			Router.SoundCue(AudioCue::VillageDestroyed, TeamId::Invalid, entity->GetHexPosition());
        }
		else if (building->GetShape() == BuildingFacet::ShapeEnum::Town)
		{
			// If this is the first time the building was plundered, remember it for cherry picker achievement
			if( team == TeamId::Neutral )
			{
				building->SetFirstTeamToPlunder( lost.Opponent->GetTeam() );
			}
			else
			{
				Router.SoundCue( AudioCue::TownLost, team, AUDIO_POSITION_NONE );
				building->SetFirstTeamToPlunder( TeamId::Invalid );
			}
			building->SetPlundered();
			Router.TriggerVisualFX(entity, FxType::TownDeath);
			Router.SoundCue(AudioCue::TownDestroyed, TeamId::Invalid, entity->GetHexPosition());
		}
		else
		{
			ERROR("no other buildings can be plundered!");
		}

		// Testing a gameplay tweak where players don't receive instant resources when
		// plundering a town.  Workers are also not removed.
		// TODO: Playtest to decide if this change should be permanent.
		if (building->GetShape() == BuildingFacet::ShapeEnum::Village)
		{
			// Remove workers from Resources attached to city
			if (player != NULL)
			{
				std::vector<ResourceFacet*> resources;
				building->GetResources( resources );
				for (unsigned i = 0; i < resources.size(); ++i)
				{
					ResourceFacet* resource = resources[i];
					if (give_resource_per_worker)
					{
						int count = resource->GetNumWorkers() * Config.TownCaptureRewardPerWorker;
						if (count > 0)
						{
							Point pos = player->GetHexPosition();
							GiveLoot(player, resource->GetResourceType(), count, pos);
						}
					}
					//resource->ClearWorkers();
				}
			}
			building->RemoveWorkers();
		}
	}
}

//-----------------------------------------------------------------------------

