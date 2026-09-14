#pragma once
#include <map>

#include "BaseEntity.h"
#include "World\Tileset.h"

class BaseEntity;
class PlayerFacet;
class ResourceFacet;
class Player;

typedef std::vector<class BaseEntity*> EntityVector;

typedef std::map<EntityId, BaseEntity*> EntityMap;
typedef std::map<EntityId, BaseEntity*>::iterator EntityMapIt;

class BuildingFacet;
typedef std::vector<BuildingFacet*> BuildingList;
typedef BuildingList::iterator BuildingListIt;

//-----------------------------------------------------------------------------

// Singleton
extern class EntityManagerClass EntityManager;

//-----------------------------------------------------------------------------
// Predicate structures for qualifying player searches
//-----------------------------------------------------------------------------

	struct MatchAnyEntity
	{
		bool Compare(BaseEntity* entity)
		{
			return (entity != NULL);
		}
	};


	struct MatchCrates
	{
		bool Compare(BaseEntity* entity)
		{
			return (entity != NULL) && entity->GetTile()->GetType() == Tile::CRATE;
		}
	};

	struct MatchFrigates
	{
		bool Compare(BaseEntity* entity)
		{
			return (entity != NULL) && entity->GetTile()->GetType() == Tile::FRIGATE;
		}
	};


//-----------------------------------------------------------------------------

class EntityManagerClass : public Lockable
{
public:

	EntityManagerClass()
	{
		ASSERT(this == &EntityManager); // Enforce single instance!
	}

public:

	void Add( BaseEntity *entity );
	void Delete( BaseEntity *entity );
	bool Contains( BaseEntity *entity );		// for debugging

	//void AddBuilding( BuildingFacet *building );
	//void RemoveBuilding( BuildingFacet *building );
	BuildingFacet* FindBuilding( Point tilePos );

	// Returns a list of all facets of requested Type in the given hex
	template <class Type> std::vector<Type*> FindFacets( Point tilePos );

	EntityMap& GetEntities()
	{
		return m_entities;
	}

	// returns a copy of the list
	void GetEntityList(EntityVector& result);

	void UpdateEntities();

	// TODO: Extend to get all players or iterate over all players
	PlayerFacet* GetPlayer();

	void DeleteAll();
	void DeleteNonPlayer();

	void ClearEffects();

    BuildingList& GetBuildings()
	{
		return m_buildingList;
	}

    /// <summary>
    /// return list of all buildings (cloned copy)
    /// </summary>
    void GetBuildingList(BuildingList& copyList);

// FIND FUNCTIONS

	// return (true)
	bool IsVacant(const Point& pos);

    /// <summary>
	/// Finds dynamic objects (ships, crates, etc.) and buildings.
    /// </summary>
    void FindEntities(const Point& pos, EntityVector& result);

    EntityVector FindEntities(const Point& pos)
	{
		EntityVector result;
		FindEntities(pos, result);
		return result;
	}

	// Todo: is there ever a case where multiple entities occupy the same hex and something cares?
	BaseEntity* FindEntityType(const Point& pos, Tile::TileType type);

	// search for players that match the predicate comparison
	// return (true) if the return list contains any players
    template <typename Predicate> bool FindEntities(EntityVector& result)
    {
		Predicate check;
        result.clear();
        FOREACH(EntityMap, m_entities, it)
        {
			BaseEntity* pEntity = it->second;
			if (check.Compare(pEntity))
            {
                result.push_back(pEntity);
            }
        }
		return !result.empty();
	}

    /// <summary>
    /// Returns list of all buildings and ships within radius units of world_pos
    /// </summary>
	void FindAllEntitiesInRange(EntityVector& result, Vector4 world_pos, float radius, BaseEntity* ignore);

	// this version of the function does not use a cache and is suitable for the MapEditor
	// FindAllEntitiesInRange is a little faster, but can miss objects created during the frame
	void FindEntitiesInRange(EntityVector& result, Point hexPos, int range_inclusive, BaseEntity* ignore);

	void FindEnemiesInRange(EntityVector& result, Point hexPos, int range_inclusive, TeamId friendly);

	template <class T> void FindAllFacetsInRange(SharpVector<T*>& result, Vector4 world_pos, float radius, BaseEntity* ignore)
    {
		EntityVector ents;
		EntityManager.FindAllEntitiesInRange(ents, world_pos, radius, ignore);
        FOREACH(EntityVector, ents, e)
        {
            T* facet = (*e)->GetFacet<T>();
            if (facet != NULL)
            {
				result.push_back(facet);
            }
        }
    }

    /// <summary>
    /// Only finds map entities and buildings.
    /// Does not find players!
    /// Use Global.FindEntityById() for a more general search
    /// </summary>
	inline BaseEntity* FindEntity(EntityId entityId)
	{
		return FindEntityById( entityId );
	}
	BaseEntity* FindEntityById(EntityId entityId);

    BaseEntity* FindBuildingById(EntityId entityId)
	{
		return FindEntityById(entityId); // Todo: do we have to verify that it's a building?
	}

	// Returns how many workers of each type a team has in production
	ResourceValues<int> GetTeamResourceProductionCounts(TeamId team);
	BuildingList FindTeamBuildings(TeamId team);

    /// <summary>
    /// return list of neutral buildings
    /// </summary>
	BuildingList FindNeutralBuildings()
	{
		return FindTeamBuildings( TeamId::Neutral );
	}

    BuildingList FindVillages();

    /// <summary>
    /// return list of buildings owned by player (or null for neutral buildings)
    /// </summary>
    BuildingList FindBuildings(Player* player);

	// Pirate Base searches
    BuildingFacet* FindBase(TeamId team);

	void Draw( const Camera3d &camera );
	void DrawNonBuildingEntitiesForRefraction( const Camera3d &camera ); //used to render things under the water

private:

	EntityMap m_entities;

	BuildingList m_buildingList;
};


//-----------------------------------------------------------------------------
// inline implementation
//-----------------------------------------------------------------------------
template <class Type>
inline std::vector<Type*> EntityManagerClass::FindFacets( Point tilePos )
{
	EntityVector entities;
	FindEntities( tilePos, entities );

	std::vector<Type*> list;
	for( unsigned i = 0; i < entities.size(); i++ )
	{
		BaseEntity *ent = entities[i];
		Type *facet = ent->GetFacet<Type>();
		if( facet != NULL )
		{
			list.push_back( facet );
		}
	}
	return list;
}
