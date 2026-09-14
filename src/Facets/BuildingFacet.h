#pragma once
#include "BaseFacet.h"
#include "World\Hex.h"
#include "ParticleSystem\EffectList.h"

#define MAX_BUILDING_NAME_LENGTH 32

//-----------------------------------------------------------------------------
// TownUpgrade wrapper class
//-----------------------------------------------------------------------------

class TownUpgrade
{
public:

	enum Enum
	{
		Plundered,
		Zero,
		Upgrade1,
		Upgrade2,
	};

	static Enum Next( Enum level )
	{
		int next = level + 1;
		if (next <= Upgrade2)
		{
			return Enum(next);
		}
		return level;
	}

	static int NumUpgrades (Enum level)
	{
		switch (level)
		{
		case Upgrade1: return 1;
		case Upgrade2: return 2;
		}
		return 0;
	}

	static Enum FromByte (byte value)
	{
		ASSERT(value >= Plundered && value <= Upgrade2);
		return Enum(value);
	}
	static byte ToByte (Enum type)
	{
		byte value = (byte)type;
		ASSERT(value >= Plundered && value <= Upgrade2);
		return value;
	}

	static inline int GetHealth(TownUpgrade::Enum upgradeLevel)
	{
		switch(upgradeLevel)
		{
		case Plundered:	return 0;
		case Zero:		return 10;
		case Upgrade1:	return 20;
		case Upgrade2:	return 30;
		}
		return 0;
	}
	static inline int GetCannons(TownUpgrade::Enum upgradeLevel)
	{
		switch(upgradeLevel)
		{
		case Plundered:	return 0;
		case Zero:		return 1;
		case Upgrade1:	return 2;
		case Upgrade2:	return 3;
		}
		return 0;
	}
};

//=============================================================================
// The BuildingFacet describes Towns, Villages and PirateBases.
// The core concept implemented here is the ability to have workers.
//=============================================================================
class BuildingFacet : public BaseFacet
{
	DEFINE_CLASS_ID( BuildingFacet );

public: // Public internal classes ============================================

	struct ShapeEnum
	{
		enum Enum
		{
			None,
			Village,
			Town,
			PirateBase,
		};
	};
	typedef ShapeEnum::Enum Shape;

public: // Public static functions ============================================

public: // Public member functions ============================================

	BuildingFacet();
	virtual ~BuildingFacet();

	void ClearEffects()
	{
		m_effectList.DestroyAll();
	}

	const wchar_t* GetName();
	int GetNameId() { return m_nameId; }
	void SetNameId( int nameIndex );

	Shape GetShape();
	void InitShape();

	int GetNumWorkers();
	int GetNumWorkers( ResourceType res );

	// Make the building neutral and helpless.  Must stay in port to capture.
	void SetPlundered();
	bool IsPlundered() { return GetUpgradeLevel() == TownUpgrade::Plundered && GetShape() == Shape::Town; }
	float GetCapturePercent() { return m_capturePercent; }
	float GetCaptureSpeed() { return m_captureSpeed; }

	// Returns a bit flag of which players are trying to capture this town.
	// Bit 'n' is set if player id 'n' is in port and this building is plundered
	DWORD GetCapturingPlayerFlags();

	// Returns true if this is a plundered town whose capture progress
	// is stalled because more than one team is in port
	bool IsCaptureContested();

	void HandlePacket( const class UpdateCapturePacket& packet );
	void HandlePacket( const class SpawnVillagePacket& packet );
	void HandlePacket( const class SetBuildingUpgradeLevelPacket& packet );
    void HandlePacket( const class UpdateWorkersPacket& packet );

	static HexDirectionList AdjacentResources(Point pos);

	static HexDirectionList GenerateWorkers(Point pos, const Tile* shape);

    /// <summary>
    /// removes any existing workers and generates the appropriate number for the building
    /// </summary>
	void CreateDefaultWorkers();

	void RebuildShoppingFacet();

    /// <summary>
	/// look for un-claimed resources adjacent to hex and set ownership
    /// </summary>
	void ClaimResources();

    /// <summary>
	/// release any resources owned by this building (un-claim)
    /// </summary>
	void ReleaseResources();

	/// <summary>
	/// looks for owned resources nearby and removes all workers (but maintains ownership of resource)
	/// </summary>
	void RemoveWorkers();

    /// <summary>
    /// adds workers given a bit field of hex directions
    /// </summary>
    void SetWorkerBits(byte hexBits);

	/// <summary>
	/// returns a bit field of Hex directions containing workers
	/// </summary>
	byte GetWorkerBits();

	virtual void Update();

	// return (true) if town is not fully upgraded
	bool CanUpgrade();

	TownUpgrade::Enum GetUpgradeLevel() const
    {
        return m_upgradeLevel;
    }
	int GetNumUpgrades() const
	{
		return TownUpgrade::NumUpgrades( m_upgradeLevel );
	}

	// set upgrade level and adjust MaxHealth appropriately
	void SetUpgradeLevel(TownUpgrade::Enum upgradeLevel);

	void GetResources( std::vector<ResourceFacet*>& resources );
	TeamId GetTeamOwner() { return m_capturePercent == 1.0f ? m_teamCaptor : TeamId::Invalid; }
	TeamId GetTeamCaptor() { return m_teamCaptor; }
	void SetTeamCaptor( TeamId team) { m_teamCaptor = team; UpdateModel(); }
	float GetCapturedTime() { return m_capturedTimeStamp; }	// used for playing town capture hud animation

	void SetFirstTeamToPlunder( TeamId team );
	TeamId GetFirstTeamToPlunder();

	// create the distance map from this tile to every other travel-able tile
	void BuildMapTileDistances();
	bool HasMapTileDistances();
	short GetMapTileDistance(const Point& pt);

private:
	void UpdateModel();
	void UpdateServer();

private: // Private member variables ==========================================
	Shape m_shape;
	TownUpgrade::Enum m_upgradeLevel;
	int m_nameId; // town name index
	String<MAX_BUILDING_NAME_LENGTH> m_name;
	EffectList m_effectList;
	TeamId m_SmokeTeam;//team that our smoke is set to
	float m_timeWithoutFighting;	// how long building has been out of combat
	TeamId m_teamCaptor;		// team who is trying to capture or most recently captured this building
	DWORD m_playerCapturingFlags;	// bit flags that tell which players are currently trying to capture this town (only valid for plundered towns)
	float m_capturePercent;		// How close is a team to owning this town (1.0f if town is owned)
	float m_captureSpeed;		// How fast is the flag going up or down (%/second)
	float m_capturedTimeStamp;	// Timestamp of when the town was last captured
	
	TeamId m_teamToFirstPlunderTown;	// Used for Cherry Picker achievement. 

	// distances to other buildings of the same shape, indexed by height * x + y
	std::vector< short > m_mapTileDistances;
	bool m_mapTileDistancesBuilt;

	static GameEffect s_emmisiveEffect;
};


//=============================================================================
// Inline implementation
//=============================================================================

inline BuildingFacet::Shape BuildingFacet::GetShape()
{
	return m_shape;
}
