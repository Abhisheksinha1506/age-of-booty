#include "stdafx.h"
#include "EntityManager.h"
#include "BaseEntity.h"
#include "Facets\PlayerFacet.h"
#include "Facets\BuildingFacet.h"
#include "Facets\ResourceFacet.h"
#include "Facets\RenderableFacet.h"
#include "Facets\CargoFacet.h"
#include "Facets\FrigateFacet.h"
#include "World\World.h"

extern bool IsPlayer(BaseEntity* entity);

// Singleton
EntityManagerClass EntityManager;

//-----------------------------------------------------------------------------

void EntityManagerClass::Add( BaseEntity* entity )
{
	if (entity != NULL)
	{
		EntityId id = entity->GetId();
		if (id == EntityId::Invalid)
		{
			ERROR("Entity has no Id.\n");
			return;
		}

		ASSERT_MESSAGE( m_entities.find(id) == m_entities.end(), "Adding entity with duplicate ID" );

		m_entities[id] = entity;

		BuildingFacet* bf = entity->GetFacet<BuildingFacet>();
		if (bf != NULL)
		{
			m_buildingList.push_back( bf );
			World.SetDirty(); // update blocked list
		}
	}
}

//-----------------------------------------------------------------------------

void EntityManagerClass::Delete( BaseEntity *entity )
{
	if (entity != NULL)
	{
		EntityId id = entity->GetId();
		EntityMapIt it = m_entities.find( id );
		if( it != m_entities.end() )
		{
			BaseEntity* entity = it->second;
			m_entities.erase( it );

			BuildingFacet* bldg = entity->GetFacet<BuildingFacet>();
			if (bldg != NULL)
			{
				// Try and remove from building list
				BuildingList::iterator b;
				for (b=m_buildingList.begin(); b!=m_buildingList.end(); )
				{
					BuildingFacet* facet = *b;
					if (facet == bldg)
					{
						b = m_buildingList.erase( b );
						World.SetDirty(); // update blocked list
						break;
					}
					else
					{
						++b;
					}
				}
			}

			delete entity;
		}
		else
		{
			ERROR("unknown BaseEntity pointer?\n");
		}
	}
}

//-----------------------------------------------------------------------------

void EntityManagerClass::DeleteAll()
{
	ASSERT( !IsLocked() );

	m_buildingList.clear();

	EntityVector deadList;
	FOREACH(EntityMap, m_entities, e)
	{
		deadList.push_back( e->second );
	}

	// ~BaseEntity expects objects to be removed from database before deletion
	m_entities.clear();

	FOREACH(EntityVector, deadList, it)
	{
		BaseEntity *entity = *it;
		// it's safe to use delete because the building and entity lists are clear
		delete entity;
	}
}

//-----------------------------------------------------------------------------

void EntityManagerClass::DeleteNonPlayer()
{
	m_buildingList.clear();

	EntityVector deadList;
	FOREACH(EntityMap, m_entities, e)
	{
		BaseEntity* entity = e->second;
		if (!IsPlayer(entity))
		{
			entity->SetDead();
			deadList.push_back( entity );
		}
	}

	FOREACH(EntityVector, deadList, it)
	{
		BaseEntity *entity = *it;
		// it's safe to use delete because the building list is clear
		Delete(entity);
	}
}

//-----------------------------------------------------------------------------

void EntityManagerClass::ClearEffects()
{
	FOREACH(EntityMap, m_entities, e)
	{
		BaseEntity* entity = e->second;
		// Todo: general ClearEffects function on all facets or event?
		CombatFacet* combat = entity->GetFacet<CombatFacet>();
		if (combat != NULL)
		{
			combat->ClearEffects();
		}
		BuildingFacet* building = entity->GetFacet<BuildingFacet>();
		if (building != NULL)
		{
			building->ClearEffects();
		}
	}
}

//-----------------------------------------------------------------------------

bool EntityManagerClass::Contains( BaseEntity *entity )
{
	if (entity != NULL)
	{
		EntityId id = entity->GetId();
		ASSERT(id != EntityId::Invalid);
		return m_entities.find( id ) != m_entities.end();
	}
	return false;
}

//-----------------------------------------------------------------------------

void EntityManagerClass::GetEntityList(EntityVector& result)
{
	result.clear();
	result.reserve( m_entities.size() );
	FOREACH(EntityMap, m_entities, it)
	{
		BaseEntity* entity = it->second;
		result.push_back( entity );
	}
}

//-----------------------------------------------------------------------------

void EntityManagerClass::GetBuildingList(BuildingList& copyList)
{
	copyList.clear();
	copyList.reserve( m_buildingList.size() );
	copyList.insert( copyList.begin(), m_buildingList.begin(), m_buildingList.end() );
}

//-----------------------------------------------------------------------------

#include "Util\PointEvaluator.h" // WeightList<>
#include "Facets\MovementFacet.h"

void EntityManagerClass::UpdateEntities()
{
	PERF_TIMING( "Entities" );

	// Note: allow fast players to move onto Merchant crates first!
	// Prevent host and player list from having an unfair advantage.
	WeightList<BaseEntity*> movers;

	// TODO: Are there any OTHER update order considerations that need to be taken into account?
	FOREACH( EntityMap, m_entities, it )
	{
		BaseEntity* entity = it->second;
		MovementFacet* mv = entity->GetFacet<MovementFacet>();
		if (mv == NULL)
		{
			entity->Update(); // update non-moving objects normally
		}
		else
		{
			float speed = mv->GetMoveRate(); 

			// Note: this Luck factor is an attempt to lessen the frustration
			// of other people sailing in and stealing cargo from merchants that
			// you sunk. Faster ships still have the advantage... but ships with
			// similar speeds have some randomness.
			float Luck = 0.15f;
			speed += Global.Random.NextFloat(0,Luck);

			int weight = int(speed * 100); // more precision than 0..1
			movers.Add(entity, weight);
		}
	}

	// update the fastest ships first
	// ships with same speed are selected randomly
	BaseEntity* ship = NULL;
	while (movers.PickHighest(ship))
	{
		ship->Update();
		movers.Remove(ship);
	}
}

//-----------------------------------------------------------------------------

// TODO: Extend to get all players or iterate over all players
//       Maybe keep track of a seperate list of entities with player facets?
PlayerFacet* EntityManagerClass::GetPlayer()
{
	FOREACH( EntityMap, m_entities, it )
	{
		BaseEntity* entity = it->second;
		PlayerFacet* player_facet = GetFacet<PlayerFacet>( entity );
		if( player_facet != NULL )
		{
			return player_facet;
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

BuildingFacet* EntityManagerClass::FindBuilding( Point tilePos )
{
	// Check for out of bounds
	if (World.Map.InBounds(tilePos))
	{
		FOREACH(BuildingList, m_buildingList, it)
		{
			BuildingFacet* bldg = *it;
			Point pos = bldg->GetParent()->GetHexPosition();
			if (pos == tilePos)
			{
				return bldg;
			}
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

bool EntityManagerClass::IsVacant(const Point& pos)
{
	if (World.Map.InBounds(pos))
	{
		FOREACH(EntityMap, m_entities, it)
		{
			BaseEntity* entity = it->second;
			if (entity->GetHexPosition().Equals(pos))
			{
				return false;
			}
		}
	}
	return true;
}

//-----------------------------------------------------------------------------

// Todo: how to spatially optimize this search?
void EntityManagerClass::FindEntities(const Point& pos, EntityVector& result)
{
	result.clear();
	if (World.Map.InBounds(pos))
	{
		FOREACH(EntityMap, m_entities, it)
		{
			BaseEntity* entity = it->second;
			if (entity->GetHexPosition().Equals(pos))
			{
				result.push_back(entity);
			}
		}
	}
}

//-----------------------------------------------------------------------------

BaseEntity* EntityManagerClass::FindEntityType(const Point& pos, Tile::TileType type)
{
	if (World.Map.InBounds(pos))
	{
		FOREACH(EntityMap, m_entities, it)
		{
			BaseEntity* entity = it->second;
			if (entity->GetTile()->GetType() == type)
			{
				if (entity->GetHexPosition().Equals(pos))
				{
					return entity;
				}
			}
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

BuildingList EntityManagerClass::FindVillages()
{
    BuildingList result;
    BuildingList candidates = FindBuildings(NULL);
    FOREACH(BuildingList, candidates, it)
    {
        BuildingFacet* pBuilding = *it;
        if (pBuilding)
        {
            BaseEntity* pEntity = pBuilding->GetParent();
            if (pEntity)
            {
                const Tile* pTile = pEntity->GetTile();
                if(pTile && (pTile->GetType() == Tile::TileType::VILLAGE))
                {
                    result.push_back(pBuilding);
                }
            }
        }
    }
    return result;
}


//-----------------------------------------------------------------------------


BaseEntity* EntityManagerClass::FindEntityById(EntityId entityId)
{
    if (entityId != EntityId::Invalid)
    {
		EntityMap::iterator it = m_entities.find(entityId);
		if (it != m_entities.end())
		{
			BaseEntity* entity = it->second;
			ASSERT(entity->GetId() == entityId);
			return entity;
		}
    }
    return NULL;
}

//-----------------------------------------------------------------------------

void EntityManagerClass::FindEnemiesInRange(EntityVector& result, Point hexPos, int range_inclusive, TeamId friendly)
{
	result.clear();

	FOREACH(EntityMap, m_entities, it)
	{
		BaseEntity* entity = it->second;
		int dist = Hex::Distance(hexPos, entity->GetHexPosition());
		if (dist <= range_inclusive)
		{
			if (entity->GetTeam() != friendly)
			{
				result.push_back(entity);
			}
		}
	}
}

//-----------------------------------------------------------------------------

void EntityManagerClass::FindEntitiesInRange(EntityVector& result, Point hexPos, int range_inclusive, BaseEntity* ignore)
{
	result.clear();

	FOREACH(EntityMap, m_entities, it)
	{
		BaseEntity* entity = it->second;
		int dist = Hex::Distance(hexPos, entity->GetHexPosition());
		if (dist <= range_inclusive)
		{
			if (entity != ignore)
			{
				result.push_back(entity);
			}
		}
	}
}

//-----------------------------------------------------------------------------

void EntityManagerClass::FindAllEntitiesInRange(EntityVector& result, Vector4 world_pos, float radius, BaseEntity* ignore)
{
	// Builds a cache, no more then once a frame, of all entities in the world
	static float s_last_entity_cache_update = 0.0f;
	static EntityId s_entity_cache[Map::MAX_COORDINATE * Map::MAX_COORDINATE];	// Max number of alive entities possible?
	static Vector4 s_position_cache[Map::MAX_COORDINATE * Map::MAX_COORDINATE];
	static int s_cache_count = 0;

	float current_time = Global.GetTime();
	if( current_time > s_last_entity_cache_update + 0.016f )	// update 60 times per second
	{
		s_last_entity_cache_update = current_time;
		s_cache_count = 0;
		FOREACH(EntityMap, m_entities, e)
		{
			BaseEntity* entity = e->second;
			s_entity_cache[ s_cache_count ] = entity->GetId();
			s_position_cache[ s_cache_count ] = entity->GetWorldPosition();
			s_cache_count++;
		}
	}



	result.clear();

    float radius_squared = radius * radius;
	EntityId ignore_id = (ignore == NULL) ? EntityId::Invalid : ignore->GetId();

	for( int i = 0; i < s_cache_count; i++ )
	{
		EntityId entity_id = s_entity_cache[i];
		if( entity_id != ignore_id )
		{
			Vector4 pos = s_position_cache[i];
			if (Vector4(world_pos - pos).LengthSquared() <= radius_squared)
			{
				BaseEntity* entity = EntityManager.FindEntity( entity_id );
				if( entity != NULL )
				{
					result.push_back(entity);
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

ResourceValues<int> EntityManagerClass::GetTeamResourceProductionCounts(TeamId team)
{
	ResourceValues<int> production(0);
	BuildingList result;
	std::vector<ResourceFacet*> resources;
	FOREACH(BuildingList, m_buildingList, it)
    {
		BuildingFacet* b = *it;
		if (b->GetParent()->GetTeam() == team)
        {
			b->GetResources( resources );
			for( int i = 0; i < (int)resources.size(); i++ )
			{
				ResourceType resource_type = resources[i]->GetResourceType();
				production.m_valueList[resource_type] += resources[i]->GetNumWorkers();
			}
        }
    }
    return production;
}

//-----------------------------------------------------------------------------

BuildingList EntityManagerClass::FindTeamBuildings(TeamId team)
{
	BuildingList result;
	FOREACH(BuildingList, m_buildingList, it)
    {
		BuildingFacet* b = *it;
		if (b->GetParent()->GetTeam() == team)
        {
            result.push_back(b);
        }
    }
    return result;
}

//-----------------------------------------------------------------------------

BuildingList EntityManagerClass::FindBuildings(Player* player)
{
	TeamId team = (player == NULL) ? TeamId::Neutral : player->GetTeam();
	return FindTeamBuildings( team );
}

//-----------------------------------------------------------------------------

BuildingFacet* EntityManagerClass::FindBase(TeamId team)
{
    BuildingList list = FindTeamBuildings(team);
    FOREACH(BuildingList, list, it)
    {
		BuildingFacet* bldg = *it;
		if (bldg->GetShape() == BuildingFacet::ShapeEnum::PirateBase)
        {
            return bldg;
        }
    }
    return NULL;
}

//-----------------------------------------------------------------------------

void EntityManagerClass::Draw( const Camera3d &camera )
{
    // Create a PIX event that labels and encapsulates our draw calls.
    PIXBeginNamedEvent( 0, "EntityManager");

	if (Global.RenderFlags.ShowEntities)
	{
		Frustum3d frustum;
		camera.GetFrustum(frustum);

		FOREACH(EntityMap, m_entities, it)
		{
			BaseEntity* entity = it->second;
			Vector4 center = entity->GetWorldPosition();
			ATG::Sphere sphere = entity->GetTile()->GetBoundingSphere();
			center += Vector4( sphere.Center.x, sphere.Center.y, sphere.Center.z );
			bool visible = frustum.IsVisible( center, sphere.Radius );
			if (visible)
			{
				entity->Draw(camera);
			}
		}
	}
	PIXEndNamedEvent();
}

void EntityManagerClass::DrawNonBuildingEntitiesForRefraction( const Camera3d &camera )
{
    // Create a PIX event that labels and encapsulates our draw calls.
    PIXBeginNamedEvent( 0, "EntityManager");

	if (Global.RenderFlags.ShowEntities)
	{
		Frustum3d frustum;
		camera.GetFrustum(frustum);

		FOREACH(EntityMap, m_entities, it)
		{
			BaseEntity* entity = it->second;
			const Tile *tile = entity->GetTile();

			if (tile->IsBuilding() == false)
			{
				Vector4 center = entity->GetWorldPosition();
				ATG::Sphere sphere = entity->GetTile()->GetBoundingSphere();
				center += Vector4( sphere.Center.x, sphere.Center.y, sphere.Center.z );
				bool visible = frustum.IsVisible( center, sphere.Radius );

				if (visible)
				{
					switch (tile->GetType())
					{
						// Only draw player ships or frigates if they're under water
						case Tile::PLAYER:
						case Tile::FRIGATE:
						{
							FloatingFacet *floating = entity->GetFacet<FloatingFacet>();
							if ((floating == NULL) || floating->IsSubmerged() || floating->IsSinking())
							{
								entity->Draw(camera);
							}
							break;
						}

						// Always draw crates because of how they bob
						case Tile::CRATE:
							entity->Draw(camera);
							break;
					}
				}
			}
		}
	}
	PIXEndNamedEvent();
}
