#pragma once

#include "Facets\ShopGood.h"

class AICharacterManager;

struct Weight
{
public:
    Weight();
    Weight(float value);
    Weight(bool seed);
    Weight(float value, float scale);
    Weight(bool seed, float scale);
    float GetWeight() const;

    bool operator! (void) const;
	bool operator&& (const Weight& right) const;
	bool operator|| (const Weight& right) const;
    Weight operator+ (const Weight& right) const;
    Weight operator- (const Weight& right) const;
	bool operator> (const Weight& right) const;
	bool operator< (const Weight& right) const;
	bool operator>= (const Weight& right) const;
	bool operator<= (const Weight& right) const;
    
    static bool BOOLIFY(const Weight& w);
    static Weight WeightProximity(const Point& start, const Point& end, float scale);
    static Weight WeightProximity(const Point& start, const Point& end, float max_distance, float scale);
	static Weight WeightDistanceCloseFar(const Point& start, const Point& end, float scalar = 1.0f);
    //static Weight VERY(const Weight& seed);
    //static Weight WeightFar(const Point& start, const Point& end);
    //static Weight WeightDistance2(const Point& start, const Point& end); // squared-distance
    static Weight WeightHealth(int nHealth, float scale);
    static Weight WeightProwess(int cFriendlyHealth, int cFriendlyCannons, int cHostileHealth, int cHostileCannons, float scale);
    static Weight WeightHostility(TeamId us, TeamId them, float scale);
    static Weight WeightProductivity(int cWorkers, float scale);


	static int GetFar();
	static int GetClose();
	static int GetNearestGhostShipDist();
	static int GetFarthestGhostShipDist();
	static int GetNearestPowderKegDist();
	static int GetFarthestPowderKegDist();
	static float GetNumberOfCannons();
	static float GetEnemyRepair();
	static float GetTownDistance();
	static float GetDistanceToPirateBase();
	static float GetTownVulnerability();
	static float GetTownResource();
	static float GetVillageResource();
	static float GetTownResourceValue();

private:
    float m_value;
    float m_scale;


	friend class AICharacterManager;
    static void DefineHealthy(int x);
    static void DefineFar(int x);
    static void DefineClose(int x);
    static void DefineProductive(int x);
	static void DefineNearestGhostShipDist(int x);
	static void DefineFarthestGhostShipDist(int x);
	static void DefineNearestPowderKegDist(int x);
	static void DefineFarthestPowderKegDist(int x);

    static int HEALTHY;
    static int FARAWAY;
    static int CLOSE;
    static int PRODUCTIVE;
	static int NEARESTGHOSTSHIPDIST;
	static int FARTHESTGHOSTSHIPDIST;
	static int NEARESTPOWDERKEGDIST;
	static int FARTHESTPOWDERKEGDIST;

	// town capturing weights
	static void DefineNumberOfCannons(float x);
	static void DefineEnemyRepair(float x);
	static void DefineTownDistance(float x);
	static void DefineDistanceToPirateBase(float x);
	static void DefineTownVulnerability(float x);
	static void DefineTownResource(float x);
	static void DefineVillageResource(float x);
	static void DefineTownResourceValue(float x);

	static float NUMBEROFCANNONS;
	static float ENEMYREPAIR;
	static float TOWNDISTANCE;
	static float DISTANCETOPIRATEBASE;
	static float TOWNVULNERABILITY;
	static float TOWNRESOURCE;
	static float VILLAGERESOURCE;
	static float TOWNRESOURCEVALUE;
};


class AICharacter
{
public:
	const wchar_t* GetDisplayName() const;
	const wchar_t* GetDescription() const;
	const char* GetImageFile() const;
	const char* GetHeadshotFile() const;

	int GetId() const // Todo: define a cusom Id class to protect conversion?
	{
		return m_characterIndex; // aka profileId = 0..N
	}

	bool IsMultiplayer() const
	{
		return m_multiplayer;
	}

    const bool LazyUpgradeShip() const;
    const bool LazyUpgradeTown() const;
    const bool LazyHireWorker() const;

	const float GetFetchCrateScalar() const;
	const float GetPlunderFrigateScalar() const;
	const float GetPlunderVillageScalar() const;
	const float GetPlunderTownScalar() const;

    const int GetDefendRadius() const;
    const int GetAssistRadius() const;
    const int GetPerceivedThreatRadius() const;
    const int GetImminentThreatRadius() const;
    const int GetTacticalRadius() const;
    const int GetRepairHealthLevel() const;
    const int GetStealInventoryMinimum() const;
    const Vector3 GetPreferredShipUpgrade(unsigned short index) const;

	float GetAwareTime() const { return m_awareTime; }

private:
    AICharacter();

	int m_characterIndex; // unique identifier comes from index in master list of characters

	bool m_multiplayer; // (true) = usable in multiplayer games vs. custom single-player characters

    bool m_fLazyUpgradeShip;
    bool m_fLazyUpgradeTown;
    bool m_fLazyHireWorker;
	float m_fFetchCrateScalar;
	float m_fPlunderFrigateScalar;
	float m_fPlunderVillageScalar;
	float m_fPlunderTownScalar;
    int m_nDefendRadius;
    int m_nAssistRadius;
    int m_nPerceivedThreatRadius;
    int m_nImminentThreatRadius;
    int m_nTacticalRadius;
    int m_nRepairHealthLevel;
    int m_nStealInventoryMinimum;
	float m_awareTime; // how long (seconds) does it take to notice whirlpools
	Vector3 m_shipUpgradeWeights[9];

	std::wstring m_strDisplayName;
	String<200> m_description;
	CharString<64> m_imageFile;
	CharString<64> m_headshotFile;

	friend class AICharacterManager;
};

class AICharacterManager
{
public: // Public member functions ============================================

    static bool Load();
    static void Unload();
    static const AICharacter* GetCharacter(int nIndex);
    static const int GetCharacterCount();

	static void GetMultiplayerCharacters( std::vector<AICharacter*>& result )
	{
		result.clear();
		for (unsigned i=0; i<m_characters.size(); ++i)
		{
			AICharacter* ch = m_characters[i];
			if (ch->IsMultiplayer())
			{
				result.push_back(ch);
			}
		}
	}

private:
	typedef std::vector<AICharacter*> CharacterList;
    static CharacterList m_characters;

	static bool Add(AICharacter* pCharacter);
};

