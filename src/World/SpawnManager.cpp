#include "stdafx.h"
#include "SpawnManager.h"
#include "World.h"
#include "Util\PointEvaluator.h"
#include "Network\Packets.h"
#include "UI\HudEvent.h"
#include "Facets\CargoFacet.h"
#include "Facets\RenderableFacet.h"
#include "Facets\WhirlpoolFacet.h"
#include "Facets\BombFacet.h"
#include "Facets\FrigateFacet.h"

// Singleton
SpawnManagerClass SpawnManager;

//-----------------------------------------------------------------------------

void SpawnManagerClass::DelaySpawn()
{
    if (m_nextSpawn == 0)
    {
        m_nextSpawn = Global.GetTime() + 4; // delay in seconds
    }
}

//-----------------------------------------------------------------------------

int PickPlayerPool()
{
	PlayerList plist;
	PlayerManager.GetPlayerList( plist );
	int size = plist.size();
	if (size > 0)
	{
		int index = Global.Random.Next( size );
		Player* who = plist[index];
		int pool = World.GetPoolIndex( who->GetHexPosition() );
		return pool;
	}
	return -1;
}

//-----------------------------------------------------------------------------

bool SpawnManagerClass::TrySpawnCrate()
{
    if (Network.IsServer())
    {
		int pool = PickPlayerPool();
		if (pool == -1)
		{
			return false;
		}
		Point pos;
		if (World.PickFromPool(pos, pool))
		{
            if (World.IsVacant(pos))
            {
				EntityVector list;
				EntityManager.FindEntitiesInRange(list, pos, 2, NULL);
                if (list.empty())
                {
                    Router.SpawnCrate(pos);
					return true;
                }
            }
        }
    }
    return false;
}

//-----------------------------------------------------------------------------

int NumFrigatesInRange(const Point& pos, int range_inclusive)
{
	int count = 0;
	EntityVector result;
	EntityManager.FindEntitiesInRange(result, pos, range_inclusive, NULL);
	for (unsigned i=0; i<result.size(); ++i)
	{
		BaseEntity* ent = result[i];
		if (ent->GetTile()->GetType() == Tile::FRIGATE)
		{
			count += 1;
		}
	}
	return count;
}

//-----------------------------------------------------------------------------

bool SpawnManagerClass::TrySpawnFrigate()
{
    if (Network.IsServer())
    {
        Point pos;
		bool spawnReady = false;
		// first look for neutral towns to spawn nearby
		BuildingList blist = EntityManager.FindTeamBuildings( TeamId::Neutral );
		if (blist.size() > 0)
		{
			PointEvaluator eval;
			for (unsigned i=0; i<blist.size(); ++i)
			{
				BuildingFacet* bldg = blist[i];
				if (bldg->GetShape() == BuildingFacet::ShapeEnum::Town)
				{
					// find port spaces with no hostiles nearby
					Point hexPos = bldg->GetParent()->GetHexPosition();

					// ignore towns with hostiles nearby
					EntityVector ents;
					EntityManager.FindEnemiesInRange(ents, hexPos, 4, TeamId::Neutral);
					if (ents.empty())
					{
						// never spawn more than 1 merchant near a town
						int crowd = NumFrigatesInRange(hexPos,1);
						if (crowd < 1)
						{
							// find town port spots
							ForEachHexDirection( dir )
							{
								Point port = Hex::Add( hexPos, dir );
								if (World.IsSailable( port ) && World.IsVacantIgnoreCrates(port))
								{
									int score = 1;
									// Todo: avoid whirlpools or bombs?
									eval.Add(port, score);
								}
							}
						}
					}
				}
			}
			if (eval.PickMax(pos))
			{
				spawnReady = true;
			}
		}
		if (!spawnReady)
		{
			// otherwise find a spot in open water
			int pool = World.PickPool(TeamId::Neutral);
			bool pick = (pool == WorldClass::InvalidPool) ?
				World.PickRandomWater(pos) : World.PickFromPool(pos, pool);
			if (pick)
			{
				if (World.IsVacantIgnoreCrates(pos))
				{
					EntityVector list;
					// Note: if we increase this range, it prevents spawning on small maps
					// may need to try a few times with a larger range, then reduce range.
					EntityManager.FindEnemiesInRange(list, pos, 2, TeamId::Neutral);
					if (list.empty())
					{
						spawnReady = true;
					}
				}
			}
		}
		if (spawnReady)
		{
			Router.SpawnFrigate(pos);
			return true;
		}
    }
    return false;
}

//-----------------------------------------------------------------------------

bool SpawnManagerClass::TrySpawnVillage()
{
    if (Network.IsServer())
    {
		int mainPool = World.GetMainPool();
		Point pos = World.Map.RandomSpot();
		bool isCoast = false;
		if (mainPool != World.InvalidPool)
		{
			if (World.Map.IsLand( pos ))
			{
				isCoast = World.IsAdjacentToPool(pos,mainPool);
			}
		}
		else
		{
			isCoast = World.Map.IsCoast(pos);
		}
		if (isCoast)
        {
            if (World.IsVacant(pos))
            {
                // Don't spawn villages if they won't have resources
                bool hasResources = false;
				ForEachHexDirection(dir)
                {
					Point adjacent_pos = Hex::Add(pos, dir);
					if (World.Map.GetResource(adjacent_pos) != ResourceType::None)
                    {
                        hasResources = true;
                        break;
                    }
                }
				if (hasResources)
				{
					bool blocked = false;
					EntityVector list;
					EntityManager.FindEntitiesInRange(list, pos, 3, NULL);
					for (unsigned i=0; i<list.size() && !blocked; ++i)
					{
						BaseEntity* entity = list[i];
						int dist = Hex::Distance(pos, entity->GetHexPosition());
						switch (entity->GetTile()->GetType())
						{
						case Tile::PLAYER:
							blocked = (dist <= 3);
							break;
						case Tile::BASE:
						case Tile::TOWN:
						case Tile::VILLAGE:
							blocked = (dist <= 2);
							break;
						}
					}
					if (!blocked)
					{
						Router.SpawnVillage(pos);
						return true;
					}
				}
            }
        }
    }
    return false;
}


//-----------------------------------------------------------------------------

void SpawnManagerClass::HandlePacket(class SpawnVillagePacket& packet)
{
    Point pos = packet.m_point;
    if (World.Map.InBounds(pos))
    {
		Tile* tile = Tileset.FindTile( Tile::VILLAGE );
		if (tile == 0)
		{
			ERROR("Unable to find VILLAGE tile.\n");
			return;
		}

		BaseEntity* ent = tile->CreateEntity( packet.m_entityId, pos );
		BuildingFacet* building = ent->GetFacet<BuildingFacet>();
		if (building != NULL)
		{
			EntityManager.Add( ent );

			building->ClaimResources();
			building->HandlePacket(packet);

			World.Map.SetDirty();

			Game.Send( HudEvent(HudEvent::VillageSpawned, ent, NULL) );
		}
		else
		{
			ERROR("Invalid VILLAGE tile.\n");
			delete ent;
		}
    }
    else
    {
		ERROR("Spawn position is out of bounds.\n");
    }
}

//-----------------------------------------------------------------------------

BaseEntity* SpawnManagerClass::HandlePacket(class SpawnCratePacket& packet)
{
    Point pos = packet.m_point;
    if (World.Map.InBounds(pos))
    {
		Tile* tile = Tileset.FindTile( Tile::CRATE );
		if (tile == 0)
		{
			ERROR("Unable to find CRATE tile.");
			return NULL;
		}

		BaseEntity* entity = tile->CreateEntity( packet.m_entityId, pos );

		CargoFacet* cargo = entity->GetFacet<CargoFacet>();
		if (cargo != NULL)
		{
			ResourceType res = packet.m_resourceType;
			ASSERT(packet.m_resourceCount > 0);
			cargo->Add(res, packet.m_resourceCount);

			// Give magic crates a distinct appearance
			Vector4 worldPos = World.Map.WorldPosFromTile( pos );
			if (res == ResourceType::Card)
			{
				Audio.Instance.PlayCue3d( AudioCue::SpawnCurseCrate, worldPos, TeamId::Invalid );
				RenderableFacet* render = entity->GetFacet<RenderableFacet>();
				if (render != NULL)
				{
					if (render->GetNumModels() > 0)
					{
						render->SetModelIndex( 1 ); // 0=normal, 1=magic
					}
				}
			}
			else
			{
				Audio.Instance.PlayCue3d( AudioCue::SpawnCrate, worldPos, TeamId::Invalid );
			}

			EFFECT_ARCHETYPE(crateSpawnFX,"CrateSpawn");
			ParticleEffect *fx = ParticleManager.CreateEffect(crateSpawnFX);
			if( fx != NULL )
			{
				Matrix mat;
				entity->GetTransform(mat);
				fx->SetTransform(mat);
			}
		}

		EntityManager.Add(entity);

		Game.Send( HudEvent(HudEvent::CrateSpawned, entity, NULL) );

        return entity;
    }
    else
    {
		ASSERT(false); // position is out of bounds
    }
	return NULL;
}

//-----------------------------------------------------------------------------

void SpawnManagerClass::HandlePacket(class SpawnEntityPacket& packet)
{
    Point pos = packet.m_point;
    if (World.Map.InBounds(pos))
    {
        switch (packet.DecodeSpawnType())
        {
            case SpawnEntityPacket::SpawnType::Frigate:
            {
                Tile* tile = Tileset.FindTile( Tile::FRIGATE );
                if (tile == NULL)
                {
                    ERROR("Unable to find FRIGATE tile.");
                    return;
                }
                BaseEntity* ship = tile->CreateEntity( packet.m_entityId, pos );
                EntityManager.Add( ship );
                break;
            }

            case SpawnEntityPacket::SpawnType::Whirlpool:
            {
                Tile* tile = Tileset.FindTile( Tile::WHIRLPOOL );
                if (tile == NULL)
                {
                    ERROR("Unable to find WHIRLPOOL tile.");
                    return;
                }
				BaseEntity* whirl = EntityManager.FindEntityType(pos, Tile::WHIRLPOOL);
				if (whirl == NULL)
				{
					whirl = tile->CreateEntity( packet.m_entityId, pos );
					EntityManager.Add( whirl );
				}
				WhirlpoolFacet* wf = whirl->GetFacet<WhirlpoolFacet>();
				if (wf != NULL)
				{
					wf->ResetTimer();
					wf->SetOwner( packet.m_owner );
				}
				break;
			}

            case SpawnEntityPacket::SpawnType::Bomb:
            {
                Tile* tile = Tileset.FindTile( Tile::BOMB );
                if (tile == NULL)
                {
                    ERROR("Unable to find BOMB tile.");
                    return;
                }
				Vector4 soundLoc = World.Map.WorldPosFromTile( pos );
				Audio.Instance.PlayCue3d( AudioCue::BombPlaced, soundLoc, TeamId::Invalid );
				BaseEntity* bomb = EntityManager.FindEntityType(pos, Tile::BOMB);
				if (bomb == NULL)
				{
					bomb = tile->CreateEntity( packet.m_entityId, pos );

					BombFacet* f = bomb->GetFacet<BombFacet>();
					if (f != NULL)
					{
						f->SetOwner( packet.m_owner );
					}

					EntityManager.Add( bomb );
				}
				else
				{
					BombFacet* f = bomb->GetFacet<BombFacet>();
					if (f != NULL)
					{
						f->SetOwner( packet.m_owner );
						f->ResetTimer();
					}
				}
				
				break;
			}

            default:
				ERROR("SpawnType not supported?\n");
                break;
        }
    }
    else
    {
        ASSERT_MESSAGE(false, "position is out of bounds");
    }
}

//-----------------------------------------------------------------------------

void SpawnManagerClass::Update()
{
    if (!Global.Spawning)
    {
        return; // disabled
    }

    if (!Network.IsServer())
    {
        return; // only the server can spawn things
    }

    float time = Global.GetTime();
    if (time >= m_nextSpawn)
    {
		m_nextSpawn = 0; // reset timer

		int crates = 0;
		int frigates = 0;
		int villages = 0;

		EntityMap& entityList = EntityManager.GetEntities();
		FOREACH(EntityMap, entityList, e)
		{
			BaseEntity* entity = e->second;
			switch (entity->GetTile()->GetType())
			{
			case Tile::FRIGATE:
				frigates += 1;
				break;
			case Tile::CRATE:
				crates += 1;
				break;
			case Tile::VILLAGE:
				villages += 1;
				break;
			}
		}

		// number of floating crates waiting to spawn
		for (int i = crates; i < Game.Settings.SpawnCrates; i++)
		{
			TrySpawnCrate();
		}

		// number of enemy ships waiting to spawn
		for (int i = frigates; i < Game.Settings.SpawnFrigates; i++)
		{
			TrySpawnFrigate();
		}

		// number of coastal villages waiting to spawn
		for (int i = villages; i < Game.Settings.SpawnVillages; i++)
		{
			TrySpawnVillage();
		}
    }
}
