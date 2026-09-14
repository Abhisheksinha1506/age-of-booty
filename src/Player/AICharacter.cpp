#include "stdafx.h"
#include "Facets\ShopGood.h"
#include "AICharacter.h"
#include <string>
#include "Util\Parse.h"
#include "Util\FilePreloader.h"
#include "UI\StringTable.h"

//static member initializer
AICharacterManager::CharacterList AICharacterManager::m_characters;
int Weight::HEALTHY = 0;
int Weight::FARAWAY = 0;
int Weight::CLOSE = 0;
int Weight::PRODUCTIVE = 0;
int Weight::NEARESTGHOSTSHIPDIST = 0;
int Weight::FARTHESTGHOSTSHIPDIST = 0;
int Weight::NEARESTPOWDERKEGDIST = 0;
int Weight::FARTHESTPOWDERKEGDIST = 0;
float Weight::NUMBEROFCANNONS = 0;
float Weight::ENEMYREPAIR = 0;
float Weight::TOWNDISTANCE = 0;
float Weight::DISTANCETOPIRATEBASE = 0;
float Weight::TOWNVULNERABILITY = 0;
float Weight::TOWNRESOURCE = 0;
float Weight::VILLAGERESOURCE = 0;
float Weight::TOWNRESOURCEVALUE = 0;

Weight::Weight()
{
    m_value = 0.0f;
    m_scale = 1.0f;
}

Weight::Weight(float value)
{
    m_value = value;
    m_scale = 1.0f;
}

Weight::Weight(bool seed)
{
    m_value = seed ? 1.0f : 0.0f;
    m_scale = 1.0f;
}

Weight::Weight(float value, float scale)
{
    m_value = value;
    m_scale = scale;
}

Weight::Weight(bool seed, float scale)
{
    m_value = seed ? 1.0f : 0.0f;
    m_scale = scale;
}

float Weight::GetWeight() const
{
    return m_value * m_scale;
}

bool Weight::operator! (void) const
{
    return !BOOLIFY(*this);
}

bool Weight::operator&& (const Weight& right) const
{
    return (BOOLIFY(*this) && BOOLIFY(right));
}

bool Weight::operator|| (const Weight& right) const
{
    return (BOOLIFY(*this) || BOOLIFY(right));
}

Weight Weight::operator+ (const Weight& right) const
{
    return Weight(GetWeight() + right.GetWeight(), 1.0f);
}

Weight Weight::operator- (const Weight& right) const
{
    return Weight(GetWeight() - right.GetWeight(), 1.0f);
}


bool Weight::operator> (const Weight& right) const
{
    return GetWeight() > right.GetWeight();
}

bool Weight::operator< (const Weight& right) const
{
    return GetWeight() < right.GetWeight();
}

bool Weight::operator>= (const Weight& right) const
{
    return GetWeight() >= right.GetWeight();
}

bool Weight::operator<= (const Weight& right) const
{
    return GetWeight() <= right.GetWeight();
}


bool Weight::BOOLIFY(const Weight& w)
{
    return w.m_value > 0.5f;
}

Weight Weight::WeightProximity(const Point& start, const Point& goal, float scale)
{
    return Weight::WeightProximity(start, goal, (float)CLOSE, scale);
}

Weight Weight::WeightProximity(const Point& start, const Point& goal, float max_distance, float scale)
{
    float estimate = (float)Hex::Distance(start, goal);
    float percentage = estimate <= max_distance ? (max_distance - estimate) / max_distance : 0.0f;
    return Weight(percentage, scale);
}

Weight Weight::WeightDistanceCloseFar(const Point& start, const Point& end, float scalar)
{
	float value = 0.0f;

	int distance = Hex::Distance(start, end);
	if(distance < GetClose())
	{
		value = 1.0f;
	}
	else if(distance < GetFar())
	{
		float distanceAr = static_cast<float>(Weight::GetFar()) - static_cast<float>(Weight::GetClose());
		value = 1.0f - (static_cast<float>(distance - Weight::GetClose()) / distanceAr);
	}

	return Weight(value, scalar);
}

Weight Weight::WeightHealth(int nHealth, float scale)
{
    return Weight(nHealth >= HEALTHY, scale);
}

Weight Weight::WeightProwess(int cFriendlyHealth, int cFriendlyCannons, int cHostileHealth, int cHostileCannons, float scale)
{
    float friendly_prowess = (float)cFriendlyHealth * (float)cFriendlyCannons;
    float hostile_prowess = (float)cHostileHealth * (float)cHostileCannons;
    float result = 0.0f;

    if (friendly_prowess + hostile_prowess > 0.0f)
    {
        result = friendly_prowess / (friendly_prowess + hostile_prowess);
    }

    return Weight(result, scale);

}



Weight Weight::WeightHostility(TeamId us, TeamId them, float scale)
{
    float hostility = 1.0f;
    if (them == TeamId::Neutral)
    {
        hostility = 0.70f;
    }
    if (us == them)
    {
        hostility = 0.00f;
    }
    return Weight(hostility, scale);
}

Weight Weight::WeightProductivity(int cWorkers, float scale)
{
    return Weight(cWorkers >= PRODUCTIVE, scale);
}

int Weight::GetFar()
{
	return FARAWAY;
}

int Weight::GetClose()
{
	return CLOSE;
}

int Weight::GetNearestGhostShipDist()
{
	return NEARESTGHOSTSHIPDIST;
}

int Weight::GetFarthestGhostShipDist()
{
	return FARTHESTGHOSTSHIPDIST;
}

int Weight::GetNearestPowderKegDist()
{
	return NEARESTPOWDERKEGDIST;
}

int Weight::GetFarthestPowderKegDist()
{
	return FARTHESTPOWDERKEGDIST;
}

float Weight::GetNumberOfCannons()
{
	return NUMBEROFCANNONS;
}

float Weight::GetEnemyRepair()
{
	return ENEMYREPAIR;
}

float Weight::GetTownDistance()
{
	return TOWNDISTANCE;
}

float Weight::GetDistanceToPirateBase()
{
	return DISTANCETOPIRATEBASE;
}

float Weight::GetTownVulnerability()
{
	return TOWNVULNERABILITY;
}

float Weight::GetTownResource()
{
	return TOWNRESOURCE;
}

float Weight::GetVillageResource()
{
	return VILLAGERESOURCE;
}

float Weight::GetTownResourceValue()
{
	return TOWNRESOURCEVALUE;
}

void Weight::DefineHealthy(int x)
{
    //write once
    if (HEALTHY == 0)
    {
        HEALTHY = x;
    }
}

void Weight::DefineFar(int x)
{
    //write once
    if (FARAWAY == 0)
    {
        FARAWAY = x;
    }
}

void Weight::DefineClose(int x)
{
    //write once
    if (CLOSE == 0)
    {
        CLOSE = x;
    }
}

void Weight::DefineProductive(int x)
{
    //write once
    if (PRODUCTIVE == 0)
    {
        PRODUCTIVE = x;
    }
}

void Weight::DefineNearestGhostShipDist(int x)
{
	//write once
    if (NEARESTGHOSTSHIPDIST == 0)
    {
        NEARESTGHOSTSHIPDIST = x;
    }
}

void Weight::DefineFarthestGhostShipDist(int x)
{
	//write once
    if (FARTHESTGHOSTSHIPDIST == 0)
    {
        FARTHESTGHOSTSHIPDIST = x;
    }
}

void Weight::DefineNearestPowderKegDist(int x)
{
	//write once
    if (NEARESTPOWDERKEGDIST == 0)
    {
        NEARESTPOWDERKEGDIST = x;
    }
}

void Weight::DefineFarthestPowderKegDist(int x)
{
	//write once
    if (FARTHESTPOWDERKEGDIST == 0)
    {
        FARTHESTPOWDERKEGDIST = x;
    }
}

void Weight::DefineNumberOfCannons(float x)
{
    //write once
    if (NUMBEROFCANNONS == 0.0f)
    {
        NUMBEROFCANNONS = x;
    }
}

void Weight::DefineEnemyRepair(float x)
{
    //write once
    if (ENEMYREPAIR == 0.0f)
    {
        ENEMYREPAIR = x;
    }
}

void Weight::DefineTownDistance(float x)
{
    //write once
    if (TOWNDISTANCE == 0.0f)
    {
        TOWNDISTANCE = x;
    }
}

void Weight::DefineDistanceToPirateBase(float x)
{
    //write once
    if (DISTANCETOPIRATEBASE == 0.0f)
    {
        DISTANCETOPIRATEBASE = x;
    }
}

void Weight::DefineTownVulnerability(float x)
{
    //write once
    if (TOWNVULNERABILITY == 0.0f)
    {
        TOWNVULNERABILITY = x;
    }
}

void Weight::DefineTownResource(float x)
{
    //write once
    if (TOWNRESOURCE == 0.0f)
    {
        TOWNRESOURCE = x;
    }
}

void Weight::DefineVillageResource(float x)
{
    //write once
    if (VILLAGERESOURCE == 0.0f)
    {
        VILLAGERESOURCE = x;
    }
}

void Weight::DefineTownResourceValue(float x)
{
    //write once
    if (TOWNRESOURCEVALUE == 0.0f)
    {
        TOWNRESOURCEVALUE = x;
    }
}

//-----------------------------------------------------------------------------

AICharacter::AICharacter()
{
	m_characterIndex = -1; // invalid

	m_multiplayer = false;
    m_fLazyUpgradeShip = false;
    m_fLazyUpgradeTown = true;
    m_fLazyHireWorker = false;
	m_fFetchCrateScalar = 1.0f;
	m_fPlunderFrigateScalar = 1.0f;
	m_fPlunderVillageScalar = 1.0f;
	m_fPlunderTownScalar = 1.0f;
    m_nDefendRadius = 0;
    m_nAssistRadius = 0;
    m_nPerceivedThreatRadius = 0;
    m_nImminentThreatRadius = 0;
    m_nTacticalRadius = 0;
    m_nRepairHealthLevel = 0;
	m_awareTime = 0;

	for(unsigned i=0; i < countof(m_shipUpgradeWeights); ++i)
	{
		m_shipUpgradeWeights[i].x = 0.33f;
		m_shipUpgradeWeights[i].y = 0.33f;
		m_shipUpgradeWeights[i].z = 0.33f;
	}

    //wait until opponent has multiple resources to steal
    m_nStealInventoryMinimum = 2; // possible values = +1 or +2

    m_strDisplayName = StringTable::Lookup(IDS_PLAYER_NAME_AI_CHARACTER);
}

const wchar_t* AICharacter::GetDisplayName() const
{
    return m_strDisplayName.c_str();
}

const wchar_t* AICharacter::GetDescription() const
{
    return m_description;
}

const char* AICharacter::GetImageFile() const
{
    return m_imageFile.c_str();
}

const char* AICharacter::GetHeadshotFile() const
{
	if (m_headshotFile.IsEmpty())
	{
		return m_imageFile.c_str();
	}
    return m_headshotFile.c_str();
}

const bool AICharacter::LazyUpgradeShip() const
{
    return m_fLazyUpgradeShip;
}

const bool AICharacter::LazyUpgradeTown() const
{
    return m_fLazyUpgradeTown;
}

const bool AICharacter::LazyHireWorker() const
{
    return m_fLazyHireWorker;
}

const float AICharacter::GetFetchCrateScalar() const
{
	return m_fFetchCrateScalar;
}

const float AICharacter::GetPlunderFrigateScalar() const
{
	return m_fPlunderFrigateScalar;
}

const float AICharacter::GetPlunderVillageScalar() const
{
	return m_fPlunderVillageScalar;
}

const float AICharacter::GetPlunderTownScalar() const
{
	return m_fPlunderTownScalar;
}

const int AICharacter::GetDefendRadius() const
{
    return m_nDefendRadius;
}

const int AICharacter::GetAssistRadius() const
{
    return m_nAssistRadius;
}

const int AICharacter::GetPerceivedThreatRadius() const
{
    return m_nPerceivedThreatRadius;
}

const int AICharacter::GetImminentThreatRadius() const
{
    return m_nImminentThreatRadius;
}


const int AICharacter::GetTacticalRadius() const
{
    return m_nTacticalRadius;
}

const int AICharacter::GetRepairHealthLevel() const
{
    return m_nRepairHealthLevel;
}

const int AICharacter::GetStealInventoryMinimum() const
{
    return m_nStealInventoryMinimum;
}

const Vector3 AICharacter::GetPreferredShipUpgrade(unsigned short index) const
{
	ASSERT(index < 9);
    return m_shipUpgradeWeights[index];
}

const AICharacter* AICharacterManager::GetCharacter(int nIndex)
{
    AICharacter* pResult = NULL;
    if ((unsigned)nIndex < m_characters.size())
    {
        pResult = m_characters[nIndex];
		ASSERT(pResult->GetId() == nIndex);
    }
    return pResult;
}

const int AICharacterManager::GetCharacterCount()
{
    return m_characters.size();    
}


bool AICharacterManager::Add(AICharacter* pCharacter)
{
    if (pCharacter)
    {
		// set Id to index into master list
		int nextIndex = m_characters.size();
		pCharacter->m_characterIndex = nextIndex;
        m_characters.push_back(pCharacter);
    }

    return pCharacter != NULL;
}


bool AICharacterManager::Load()
{
	TickTimer tick;
	tick.Start();

	PreloadedFile file( AI_TXT_FILE );
	if( file.IsLoaded() )
    {
        AICharacter* pCharacter = NULL;

        char buffer[256];
        bool fWeightInit = false;
        while( file.fgets(buffer,sizeof(buffer)) )
        {
            char line[256];
            StripWhitespace(line,sizeof(line),buffer);

            if (line[0])
            {
                if (line[0] == '/' && line[1] == '/')
                {
                    continue; // ignore comment lines
                }

                Parse::StrList words = Parse::Split(line, 256, " \t,");

                Parse::StrList::iterator it = words.begin();
                if (it != words.end())
                {
                    const char* cmd = *it;
                    ++it;

                    const char* arg = (it != words.end()) ? *it++ : "";

                    // skip equal symbols
                    if (arg[0] == '=')
                    {
                        arg = *it++;
                    }

                    bool fUnknown = false;
                    if (stricmp(cmd,"WEIGHT")==0)
                    {
                        //the WEIGHT section must appear before any characters
                        if (0 == AICharacterManager::GetCharacterCount())
                        {
                            fWeightInit = true;
                        }
                    }
                    else if (stricmp(cmd,"CHARACTER")==0)
                    {
                        if (pCharacter)
                        {
                            AICharacterManager::Add(pCharacter);
                        }                        
                        pCharacter = new AICharacter();
                        fWeightInit = false;
                    }
                    else if (fWeightInit)
                    {
                        if (stricmp(cmd,"HEALTHY")==0)
                        {
                            Weight::DefineHealthy(atoi(arg));
                        }
                        else if (stricmp(cmd,"FAR")==0)
                        {
                            Weight::DefineFar(atoi(arg));
                        }
                        else if (stricmp(cmd,"CLOSE")==0)
                        {
                            Weight::DefineClose(atoi(arg));
                        }
                        else if (stricmp(cmd,"PRODUCTIVE")==0)
                        {
                            Weight::DefineProductive(atoi(arg));
                        }
						else if (stricmp(cmd,"NEARESTGHOSTSHIPDIST")==0)
                        {
                            Weight::DefineNearestGhostShipDist(atoi(arg));
                        }
						else if (stricmp(cmd,"FARTHESTGHOSTSHIPDIST")==0)
                        {
                            Weight::DefineFarthestGhostShipDist(atoi(arg));
                        }
						else if (stricmp(cmd,"NEARESTPOWDERKEGDIST")==0)
                        {
                            Weight::DefineNearestPowderKegDist(atoi(arg));
                        }
						else if (stricmp(cmd,"FARTHESTPOWDERKEGDIST")==0)
                        {
                            Weight::DefineFarthestPowderKegDist(atoi(arg));
                        }
						else if (stricmp(cmd,"NUMBEROFCANNONS")==0)
                        {
							Weight::DefineNumberOfCannons(static_cast<float>(atof(arg)));
                        }
						else if (stricmp(cmd,"ENEMYREPAIR")==0)
                        {
							Weight::DefineEnemyRepair(static_cast<float>(atof(arg)));
                        }
						else if (stricmp(cmd,"TOWNDISTANCE")==0)
                        {
							Weight::DefineTownDistance(static_cast<float>(atof(arg)));
                        }
						else if (stricmp(cmd,"DISTANCETOPIRATEBASE")==0)
                        {
							Weight::DefineDistanceToPirateBase(static_cast<float>(atof(arg)));
                        }
						else if (stricmp(cmd,"TOWNVULNERABILITY")==0)
                        {
							Weight::DefineTownVulnerability(static_cast<float>(atof(arg)));
                        }
						else if (stricmp(cmd,"TOWNRESOURCE")==0)
                        {
							Weight::DefineTownResource(static_cast<float>(atof(arg)));
                        }
						else if (stricmp(cmd,"VILLAGERESOURCE")==0)
                        {
							Weight::DefineVillageResource(static_cast<float>(atof(arg)));
                        }
						else if (stricmp(cmd,"TOWNRESOURCEVALUE")==0)
                        {
							Weight::DefineTownResourceValue(static_cast<float>(atof(arg)));
                        }
                        else
                        {
                            fUnknown = true;
                        }
                    }
                    else if (pCharacter)
                    {
                        if (stricmp(cmd,"Id")==0)
                        {
                            const WCHAR* text = StringTable::LookupId(arg, false);
                            if (text == NULL)
                            {
                                text = StringTable::Lookup(IDS_UNKNOWN);
                            }
                            pCharacter->m_strDisplayName = text;
                        }
                        else if (stricmp(cmd,"Text")==0)
                        {
                            const WCHAR* text = StringTable::LookupId(arg, false);
                            if (text == NULL)
                            {
                                text = StringTable::Lookup(IDS_UNKNOWN);
                            }
                            pCharacter->m_description.Set( text );
                        }
						else if (stricmp(cmd,"Image")==0)
						{
                            pCharacter->m_imageFile = arg;
						}
						else if (stricmp(cmd,"Headshot")==0)
						{
                            pCharacter->m_headshotFile = arg;
						}
						else if (stricmp(cmd,"Multiplayer")==0)
						{
							pCharacter->m_multiplayer = Convert::ToBoolean(arg);
						}
                        else if (stricmp(cmd,"LazyUpgradeShip")==0)
                        {
                            pCharacter->m_fLazyUpgradeShip = Convert::ToBoolean(arg);
                        }
                        else if (stricmp(cmd,"LazyUpgradeTown")==0)
                        {
                            pCharacter->m_fLazyUpgradeTown = Convert::ToBoolean(arg);
                        }
                        else if (stricmp(cmd,"LazyHireWorker")==0)
                        {
                            pCharacter->m_fLazyHireWorker = Convert::ToBoolean(arg);
                        }
						else if (stricmp(cmd,"AWARETIME")==0)
						{
							pCharacter->m_awareTime = Convert::ToFloat(arg);
						}
                        else if (StartsWith(cmd,"Upgrade"))
                        {
							bool scriptError = true;

							if(words.size() == 5)
							{
								int validCommandLen = strlen("UpgradeN");
								if(strlen(words[0]) == validCommandLen)
								{
									int index = atoi(&words[0][validCommandLen - 1]);
									if((0 < index) && (index < 10))
									{
										float speedWeight = abs(static_cast<float>(atof(words[2])));
										float armorWeight = abs(static_cast<float>(atof(words[3])));
										float canonWeight = abs(static_cast<float>(atof(words[4])));

										pCharacter->m_shipUpgradeWeights[index - 1].x = speedWeight;
										pCharacter->m_shipUpgradeWeights[index - 1].y = armorWeight;
										pCharacter->m_shipUpgradeWeights[index - 1].z = canonWeight;

										scriptError = false;
									}
								}
							}
							
							if(scriptError)
							{
								 WARNING("Unknown AI property ignored: %s\n", cmd);
							}		
                        }
						else if (stricmp(cmd,"FetchCrateScalar")==0)
                        {
                            pCharacter->m_fFetchCrateScalar = static_cast<float>(atof(arg));
                        }
						else if (stricmp(cmd,"PlunderFrigateScalar")==0)
                        {
                            pCharacter->m_fPlunderFrigateScalar = static_cast<float>(atof(arg));
                        }
						else if (stricmp(cmd,"PlunderVillageScalar")==0)
                        {
                            pCharacter->m_fPlunderVillageScalar = static_cast<float>(atof(arg));
                        }
						else if (stricmp(cmd,"PlunderTownScalar")==0)
                        {
                            pCharacter->m_fPlunderTownScalar = static_cast<float>(atof(arg));
                        }
                        else if (stricmp(cmd,"DefendRadius")==0)
                        {
                            pCharacter->m_nDefendRadius = atoi(arg);
                        }
                        else if (stricmp(cmd,"AssistRadius")==0)
                        {
                            pCharacter->m_nAssistRadius = atoi(arg);
                        }
                        else if (stricmp(cmd,"PerceivedThreatRadius")==0)
                        {
                            pCharacter->m_nPerceivedThreatRadius = atoi(arg);
                        }
                        else if (stricmp(cmd,"ImminentThreatRadius")==0)
                        {
                            pCharacter->m_nImminentThreatRadius = atoi(arg);
                        }
                        else if (stricmp(cmd,"TacticalRadius")==0)
                        {
                            pCharacter->m_nTacticalRadius = atoi(arg);
                        }
                        else if (stricmp(cmd,"RepairHealthLevel")==0)
                        {
                            pCharacter->m_nRepairHealthLevel = atoi(arg);
                        }
                        else
                        {
                            fUnknown = true;
                        }
                    }
                    else
                    {
                        fUnknown = true;
                    }

                    if (fUnknown)
                    {
                        WARNING("Unknown AI property ignored: %s\n", cmd);
                    }
                }
            }
        } // while

        if (pCharacter)
        {
            // end-of-file marks end of previous definition
            AICharacterManager::Add(pCharacter);
        }

        pCharacter = NULL;
    }
    else
    {
        WARNING( "AI.txt file(s) missing.");
		Global.DirtyDiscError();
    }

	tick.Stop("Load AI.txt");

    return m_characters.size() > 0;

}

void AICharacterManager::Unload()
{
    FOREACH(std::vector<AICharacter*>, m_characters, it)
    {
        delete *it;
    }
    m_characters.clear();
}


