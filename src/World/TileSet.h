#pragma once
#include "Render\ModelX.h"
#include "Util\Reflect.h"
#include "Facets\CombatData.h"
#include "World\Hex.h"

// Singleton
extern class TilesetClass Tileset;

class BaseEntity;

#define MAX_TILES 128 // could allow tile indices from 0..254

#define MAX_REPAIR_TIME (5*60) // 5 minutes

//-----------------------------------------------------------------------------

class Tile : ReflectBase
{
public:

	Tile()
	{
		m_tileIndex = 255; // Invalid
		m_facetBits = 0;
		m_blockerBits = 0;
		m_resourceId = 0;
		m_resourceType = ResourceType::None;
		m_tileType = Tile::NONE;
		m_nameId = CRC::Invalid;
		m_combat.SetDefaults();
		m_repairTime = 0;

		m_lootCount = 0;
		m_numWorkers = 0;

		m_goldWeight = 0;
		m_rumWeight = 0;
		m_woodWeight = 0;
		m_cardWeight = 0;

		m_time1 = 0;
		m_time2 = 0;
		m_time3 = 0;
		m_time4 = 0;
		m_time5 = 0;

		m_editable = false;
		m_editorDesc = CRC::Invalid;

		m_miniMapIndex = -1;

		ZeroMemory( &m_boundingSphere, sizeof(m_boundingSphere) );

		m_minSeparation = 0;
		m_tileSelectorTexture.Clear();
	}

	~Tile(void);

	enum TileType
	{
		NONE,
		WATER,
		VILLAGE,
		TOWN,		// aka Town
		BASE,		// aka PirateBase or Lair
		WORKER,
		PLAYER,		// aka PlayerShip
		FRIGATE,	// aka Merchant Vessel
		CRATE,
		BOMB,
		WHIRLPOOL,
	};

	BaseEntity* CreateEntity(EntityId id, Point hexPos);

	TileType GetType() const
	{
		return m_tileType;
	}

	bool IsBuilding() const
	{
		switch ( GetType() )
		{
			// Villages, towns and pirate bases are buildings
			case VILLAGE:
			case TOWN:
			case BASE:
				return true;

			// Everything else isn't
			default:
				return false;
		}
	}

	void CalculateBoundingSphere();
	ATG::Sphere GetBoundingSphere() const
	{
		if (m_boundingSphere.Radius == 0.0f)
		{
			Tile* tile = const_cast<Tile*>(this);
			tile->CalculateBoundingSphere();
		}

		return m_boundingSphere;
	}

	bool IsWater() const
	{
		return (m_tileType == Tile::WATER);
	}

	bool IsBlocker() const
	{
		return (m_blockerBits & 128) != 0;
	}

	// return (true) if tile blocks any adjacent hexes
	bool IsMultihex() const
	{
		return (m_blockerBits & 63) != 0;
	}

	bool IsBlocked (Hex::Direction dir, int hexAngle) const;

	void SetRepairTime(float time)
	{
		if (time >= 0 && time <= MAX_REPAIR_TIME)
		{
			m_repairTime = time;
		}
		else
		{
			ERROR("Invalid repair time: %g\n", time);
		}
	}

public:

	std::string m_id;

	byte m_tileIndex;	// map-wide unique index

    enum FacetBits
    {
		FB_NONE			=0,
		FB_RESOURCE		=1,
		FB_COMBAT		=2,
		FB_BUILDING		=4,
		FB_FRIGATE		=8,
		FB_FLOATING		=16,
		FB_MOVEMENT		=32,
		FB_PATHFIND		=64,
		FB_CARGO		=128,
		FB_REPAIR		=256,
		FB_AI			=512,
		FB_WANDER		=1024,
		FB_WHIRLPOOL	=2048,
		FB_BOMB			=4096,
    };

	// any combination of FacetBits to indicate which facets to build
	unsigned m_facetBits;

	static const unsigned BlockerMask = 1 | 2 | 4 | 8 | 16 | 32 | 128;

	unsigned m_blockerBits;   // bit-value (1) means player cannot move through the hex
	// bit (1) = top hex
	// bit (2) = top-left hex
	// bit (4) = bot-left hex
	// bit (8) = bottom hex
	// bit (16) = bot-right hex
	// bit (32) = top-right hex
	// bit (128) = center hex

	/// <summary>
	/// what type of resource is associated?
	/// </summary>
	ResourceType m_resourceType;

	// Todo?
	CrcValue m_resourceId;

	CrcValue m_nameId; // optional display name (Localized)

	TileType m_tileType;

	ModelXList m_models;

	CombatData m_combat;

	float m_repairTime;	// RepairYardFacet value for time in seconds to repair 100% damage

	int m_numWorkers;	// initial number of workers for towns and villages

	int m_lootCount;	// optional - number of resources in crate when frigate sinks

	// weights determine probability of resources in crates
	int m_goldWeight;
	int m_rumWeight;
	int m_woodWeight;
	int m_cardWeight;

	bool m_editable;	// Can this tile be placed in the editor?
	CrcValue m_editorDesc;	//Description displayed in map editor for this tile.

	// Optional - used by tiles for magic cards etc.
	float m_time1;
	float m_time2;
	float m_time3;
	float m_time4;
	float m_time5;

	int m_miniMapIndex;

	String<64> m_tileSelectorTexture;

	// Bounding sphere used for drawing this tile.
	ATG::Sphere m_boundingSphere;

	//the minimum amount of distance between this tile and 
	//any other tile with a separation requirement.
	//NOTE: If a tile has no separation requirement then it can
	//be placed next to a tile that DOES have one
	//ie. a cosmetic tile with min separation 0 can be placed next to
	//a town even if the town has a min separation of 3.
	int m_minSeparation;

	RFX_BEGIN(TileDesc)
		RFX_INT( m_facetBits,		0 )
		RFX_INT( m_blockerBits,		0 )
		RFX_FLOAT( m_resourceId,	CRC::Invalid )	// Todo: m_resourceType?
	RFX_END(TileDesc)
};

//-----------------------------------------------------------------------------

// TODO: downloadable content may provide new tilesets?
// TODO: multiple files?
// TODO: map descriptions need list of tile dependencies?
// TODO: do all tiles need to fit in memory?

//-----------------------------------------------------------------------------

class TilesetClass
{
public: // Public member functions ============================================

	TilesetClass()
	{
		ASSERT(this == &Tileset); // Enforce single instance!
	}
	~TilesetClass();

	void Load();

	Tile* GetTile(int tileIndex);

	void GetTiles(std::vector<Tile*>& result);

	Tile* FindTile(const char* id);
	Tile* FindTile(Tile::TileType type);

public: // Public member variables ============================================

	ModelX Arrow;
	ModelX Hammer;

private:
};

//=============================================================================
// Inline implementation
//=============================================================================
