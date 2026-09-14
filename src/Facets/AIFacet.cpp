#include "stdafx.h"
#include "BaseFacet.h"
#include "PlayerFacet.h"
#include "BuildingFacet.h"
#include "MovementFacet.h"
#include "PathFindFacet.h"
#include "ResourceFacet.h"
#include "WhirlpoolFacet.h"
#include "BombFacet.h"
#include "ShopGood.h"
#include "Player\AICharacter.h"
#include "AIFacet.h"
#include "Player\AITactics.h"
#include "Player\Player.h"
#include "Player\PlayerManager.h"
#include "Player\Respawn.h"
#include "World\World.h"
#include "World\Hex.h"
#include "World\Tileset.h"
#include "Util\DebugChannel.h"
#include "Util\PointEvaluator.h"
#include <set>


//-----------------------------------------------------------------------------

TacticalInfo::TacticalInfo (AIFacet* pAI, TACTIC t, Point pt)
{
    ASSERT(pAI != NULL);
    m_pAI = pAI;
    m_eTactic = t;
	m_hTarget = NULL;
    m_ptTargetHex = pt;
    m_ptStrategicHex = pt;
    m_fSuspended = false;
}

TACTIC TacticalInfo::GetTactic()
{
    return m_eTactic;
}

EntityHandle TacticalInfo::GetTargetHandle()
{
	return m_hTarget;
}

Point TacticalInfo::GetTargetPosition()
{
    return m_ptTargetHex;
}

Point TacticalInfo::GetStrategicPosition()
{
    return m_ptStrategicHex;
}

bool TacticalInfo::IsSuspended()
{
    return m_fSuspended;
}

void TacticalInfo::SignalSuspend(bool fSuspend, bool fComplete)
{
    m_fSuspended = fSuspend && !fComplete;
}

bool TacticalInfo::operator== (const TacticalInfo& right) const
{
    return ((m_eTactic == right.m_eTactic) && (m_ptTargetHex == right.m_ptTargetHex));
}

int TacticalInfo::GetRotationalDistanceToPoint(Hex::Direction currentDirection, Hex::Direction targetDirection, bool ccw)
{
	ASSERT(currentDirection != Hex::DirectionEnum::Invalid);
	ASSERT(targetDirection != Hex::DirectionEnum::Invalid);

	if(currentDirection != targetDirection)
	{
		if(ccw) // counter clockwise
		{
			switch(currentDirection)
			{
			case Hex::DirectionEnum::North:
				currentDirection = Hex::DirectionEnum::NorthWest;
				break;

			case Hex::DirectionEnum::NorthWest:
				currentDirection = Hex::DirectionEnum::SouthWest;
				break;

			case Hex::DirectionEnum::SouthWest:
				currentDirection = Hex::DirectionEnum::South;
				break;

			case Hex::DirectionEnum::South:
				currentDirection = Hex::DirectionEnum::SouthEast;
				break;

			case Hex::DirectionEnum::SouthEast:
				currentDirection = Hex::DirectionEnum::NorthEast;
				break;

			case Hex::DirectionEnum::NorthEast:
				currentDirection = Hex::DirectionEnum::North;
				break;
			}
		}
		else // clockwise
		{
			switch(currentDirection)
			{
			case Hex::DirectionEnum::North:
				currentDirection = Hex::DirectionEnum::NorthEast;
				break;

			case Hex::DirectionEnum::NorthEast:
				currentDirection = Hex::DirectionEnum::SouthEast;
				break;

			case Hex::DirectionEnum::SouthEast:
				currentDirection = Hex::DirectionEnum::South;
				break;

			case Hex::DirectionEnum::South:
				currentDirection = Hex::DirectionEnum::SouthWest;
				break;

			case Hex::DirectionEnum::SouthWest:
				currentDirection = Hex::DirectionEnum::NorthWest;
				break;

			case Hex::DirectionEnum::NorthWest:
				currentDirection = Hex::DirectionEnum::North;
				break;
			}
		}

		return 1 + GetRotationalDistanceToPoint(currentDirection, targetDirection, ccw);
	}

	return 0;
}

int TacticalInfo::GetTownPortCount(const Point& town, bool includeOccupied)
{
	int ports = 0;
	ForEachHexDirection(dir)
	{
		Point pt = Hex::Add(town, dir);

		if(World.IsSailable(pt) 
			&& (includeOccupied) 
			|| (!includeOccupied && !World.IsOccupied(pt)))
		{
			++ports;
		}
	}

	return ports;
}

//-----------------------------------------------------------------------------

Weight TacticalInfo::ThreatWeight( const EntityVector& entityList )
{
	int totalEnemyCannons = 0;
	FOREACH_const(EntityVector, entityList, itFb)
	{
		BaseEntity* pCurrEnt = *itFb;

		Player* player = ToPlayer(pCurrEnt);
		bool ghostPlayer = false;
		if((player != NULL) && (player->IsGhost()))
		{
			ghostPlayer = true;
		}

		CombatFacet* pCurrEntCombat = pCurrEnt->GetFacet<CombatFacet>();
		if(pCurrEntCombat && !ghostPlayer)
		{
			totalEnemyCannons += pCurrEntCombat->GetCannons();
		}
	}
	return Weight(static_cast<float>(totalEnemyCannons), 1.0f);
}

Weight TacticalInfo::GetHexThreatWeight(const Point& hex)
{
	Weight threat;

	if(m_pAI != NULL)
	{
		EntityVector hostileAdjacentEntities;
		EntityManager.FindEnemiesInRange(hostileAdjacentEntities, hex, 1, m_pAI->GetTeam());

		Weight newThreat = ThreatWeight( hostileAdjacentEntities );

		threat = threat + newThreat;
	}
	
	return threat;
}

//-----------------------------------------------------------------------------

Point TacticalInfo::FindSafestPortCloseToEnemy(const Point& town, const Point& current, const Point& enemy, int maxTravelDistance)
{
	Point bestPosition = current;

	Hex::Direction currentDir = Hex::DirectionEnum::Invalid;
	ForEachHexDirection(dir)
	{
		if(Hex::Add(town, dir) == current)
		{
			currentDir = dir;
			break;
		}
	}

	Hex::Direction enemyDir = Hex::DirectionEnum::Invalid;
	ForEachHexDirection(dir)
	{
		if(Hex::Add(town, dir) == enemy)
		{
			enemyDir = dir;
			break;
		}
	}

	if(currentDir != Hex::DirectionEnum::Invalid && enemyDir != Hex::DirectionEnum::Invalid)
	{
		// determine the weight of our current position
		int currDistToEnemy = GetRotationalDistanceToPoint(currentDir, enemyDir);
		currDistToEnemy = min(currDistToEnemy, GetRotationalDistanceToPoint(currentDir, enemyDir, true));

		Weight currDistWeight(1.0f - (static_cast<float>(currDistToEnemy - 1) / 4.0f), 1.0f);
		Weight bestDistWeight = currDistWeight;

		Weight currHexThreat = GetHexThreatWeight(current);
		Weight bestHexThreat = currHexThreat;

		// check all adjacent hexes
		ForEachHexDirection(dir)
		{
			Point pt = Hex::Add(town, dir);

			if(World.IsSailable(pt) && !World.IsOccupied(pt))
			{
				int ptDistToEnemy = GetRotationalDistanceToPoint(dir, enemyDir);
				ptDistToEnemy = min(ptDistToEnemy, GetRotationalDistanceToPoint(dir, enemyDir, true));

				if(Hex::Distance(current, pt) <= maxTravelDistance)
				{
					Weight ptDistWeight(1.0f - (static_cast<float>(ptDistToEnemy - 1) / 4.0f), 1.0f);
					Weight ptHexThreat = GetHexThreatWeight(pt);

					if(bestDistWeight < ptDistWeight)
					{
						bestHexThreat = ptHexThreat;
						bestDistWeight = ptDistWeight;
						bestPosition = pt;
					}
					else if((bestDistWeight.GetWeight() == ptDistWeight.GetWeight()) && (ptHexThreat < bestHexThreat))
					{
						bestHexThreat = ptHexThreat;
						bestDistWeight = ptDistWeight;
						bestPosition = pt;
					}
				}
			}
		}
	}

	return bestPosition;
}

//-----------------------------------------------------------------------------

bool TacticalInfo::FindWeakestPort(const Point& town, Point& result)
{
	bool valid = false;
	Weight bestThreat;

	TeamId friendly = m_pAI->GetTeam();

	ForEachHexDirection(dir)
	{
		Point pt = Hex::Add(town, dir);
		if(World.IsSailable(pt))
		{
			EntityVector elist;
			EntityManager.FindEnemiesInRange(elist, pt, 0, friendly);
			if (!elist.empty())
			{
				// evaluate threat based on immediate danger (number of cannons)
				Weight portThreat = ThreatWeight( elist );
				if(!valid || portThreat < bestThreat)
				{
					result = pt;
					bestThreat = portThreat;
					valid = true;
				}
			}
		}
	}

	return valid;
}

//-----------------------------------------------------------------------------

bool TacticalInfo::FindSafestPort(const Point& town, const Point& current, Point& result)
{
	bool valid = false;
	Point safest = Point::Invalid;
	Weight bestThreat;

	if (Hex::Distance(town,current) == 1)
	{
		safest = current;
		bestThreat = GetHexThreatWeight(safest);
		valid = true;
	}

	ForEachHexDirection(dir)
	{
		Point pt = Hex::Add(town, dir);
		if(World.IsSailable(pt))
		{
			BaseEntity* ignore = m_pAI->GetParent();
			if (!World.IsOccupied(pt, ignore))
			{
				// evaluate threat based on immediate danger (number of cannons)
				Weight ptThreat = GetHexThreatWeight(pt);
				if(!valid || ptThreat < bestThreat)
				{
					safest = pt;
					bestThreat = ptThreat;
					valid = true;
				}
			}
		}
	}

	if (valid)
	{
		result = safest;
		return true;
	}

	// All ports are blocked and we're not already in port.
	return false;
}

Point TacticalInfo::FindSafestHexToAttackEnemy(const Point& enemy, const Point& current)
{
	Point safest = Point::Invalid;
	Weight bestWeight;

	BaseEntity* ignore = m_pAI->GetParent();

	ForEachHexDirection(dir) // find the best spot to attack the enemy
	{
		Point pt = Hex::Add(enemy, dir);
		if(World.IsSailable(pt) && !World.IsOccupied(pt,ignore))
		{
			Weight ptWeight = GetHexThreatWeight(pt) +	Weight(static_cast<float>(Hex::Distance(current, pt)), 0.5f);
			if((ptWeight < bestWeight) || safest == Point::Invalid)
			{
				bestWeight = ptWeight;
				safest = pt;
			}
		}
	}

	return safest != Point::Invalid ? safest : current;
}

/// <summary>
/// returns true if the nearest enemy is in a position to inflict damage
/// to either the player or the objective
/// </summary>
bool TacticalInfo::Patrol()
{
	bool fImminentThreat = false;
	Point ptObjective = m_ptTargetHex;
	Point ptStrategic = m_ptTargetHex;
	if (m_pAI)
	{
		Point currentPos = m_pAI->GetCurrentLocation();
		Point ptEnemy = m_pAI->GetNearestEnemyLocation(ptObjective);
		Point ptFrigate = m_pAI->GetNearestFrigateLocation();

		// if the frigate is closer to us than the enemy player make the frigate the enemy point to "dance" around
		if(ptFrigate != Point::Invalid)
		{
			int distanceToFrigate = Hex::Distance(currentPos, ptFrigate);
			if((ptEnemy == Point::Invalid) || (distanceToFrigate == 1))
			{
				ptEnemy = ptFrigate;
			}
		}

		if(ptEnemy != Point::Invalid)
		{
			if(ptEnemy != ptFrigate)
			{
				fImminentThreat = m_pAI->IsImminentThreat(ptObjective, ptEnemy);
			}

			BuildingFacet* pBuilding = EntityManager.FindBuilding(ptObjective);
			if(pBuilding != NULL)
			{
				CombatFacet* pBuildingCombat = pBuilding->GetParent()->GetFacet<CombatFacet>();

				int enemyDistToTown = Hex::Distance(ptObjective, ptEnemy);
				int enemyDistToSelf =  Hex::Distance(ptEnemy, currentPos);
				int ourDistToTown = Hex::Distance(ptObjective, currentPos);
				
				bool capture = false;
				bool townCritical = false;

				if ((GetTactic() == AI_CAPTURE_TOWN) && (pBuildingCombat != NULL))
				{
					int townHealth = pBuildingCombat->GetHealth();

					// the town is too close to being captured so get in port
					townCritical = pBuilding->IsPlundered() || (townHealth < 4) || m_pAI->IsAlliedBuilding(pBuilding);
					if (townCritical)
					{
						capture = true;
					}
					else // capture if urgent, otherwise evaluate strategy
					{
						capture = ((enemyDistToTown < 2) || (enemyDistToSelf < 2));
					}
				}

				if (capture)
				{
					Weight bestThreat = GetHexThreatWeight(ptStrategic);
					Weight bestWeight = bestThreat + Weight(static_cast<float>(Hex::Distance(currentPos, ptStrategic)), 0.5f);

					// the town is too close to being captured so get in port
					if(townCritical)
					{
						// if were not in port, its ok to find a new strategic position regardless of pathfinding
						if(ourDistToTown > 1)
						{
							Point result;
							if (FindSafestPort(ptObjective, currentPos, result))
							{
								ptStrategic = result;
							}
							else // all ports are blocked
							{
								if (FindWeakestPort(ptObjective, result))
								{
									ptStrategic = result;
								}
								else // no enemy ports
								{
									// Todo: abort command?
									ptStrategic = ptObjective;
								}
							}
							// Handle town with ports in multiple pools
							if (World.GetPoolIndex(currentPos) != World.GetPoolIndex(ptStrategic))
							{
								ptStrategic = ptObjective; // path to any port
							}
						}
						else // were in port so pathing must ensure we dont leave port
						{
							ptStrategic = FindSafestPortCloseToEnemy(ptObjective, currentPos, ptEnemy, 1);
							ASSERT_MESSAGE(Hex::Distance(ptStrategic,currentPos) <= 1, "moving to non-adjacent port?");
						}
					}
					else // the town is not going to be taken soon
					{
						int totalPorts = GetTownPortCount(ptObjective, true);
						//int openPorts = GetTownPortCount(ptObjective, false);

						// only 1 port on this town, check if we should stick it out in the port
						if(totalPorts == 1)
						{
							// if we are not in port pass the town to IsOutmatched() so we get the same result
							// as if we were in port
							EntityVector additionalEntities;
							if(1 < ourDistToTown)
							{
								additionalEntities.push_back(pBuilding->GetParent());
							}

							// if we have a chance at taking the town
							// or the enemy starts to wander away, get in port
							if(!m_pAI->IsOutmatched(&additionalEntities) || (3 < enemyDistToTown))
							{
								ForEachHexDirection(dir)
								{
									Point pt = Hex::Add(ptObjective, dir);
									if(World.IsSailable(pt))
									{
										ptStrategic = pt;
										break;
									}
								}
							}
							else // back out of the port and try and attack the enemy
							{
								ptStrategic = FindSafestHexToAttackEnemy(ptEnemy, currentPos);
							}
						}
						else if(enemyDistToTown < 2)// its ok to leave the port to attack the enemy
						{
							ptStrategic = FindSafestHexToAttackEnemy(ptEnemy, currentPos);
						}
					}
				}
				else if(GetTactic() == AI_DEFEND_TOWN && enemyDistToTown < 2)
				{
					if (ourDistToTown > 1)
					{
						ptStrategic = ptObjective; // first get near town
					}
					else // this function only works if we're adjacent to the town?
					{
						ptStrategic = FindSafestPortCloseToEnemy(ptObjective, currentPos, ptEnemy, ourDistToTown);
					}
				}
				else
				{
					float aggression = -1.0f;
					if (pBuilding && (m_pAI->IsAlliedBuilding(pBuilding) || pBuilding->IsPlundered()))
					{
						aggression = 1.0f;
					}

					Weight bestStrategic;
					//position ourselves in the adjacent hex closest to the enemy
					ForEachHexDirection(dir)
					{
						Point ptAdjacent = Hex::Add(ptObjective, dir);
						if (World.IsSailable(ptAdjacent))
						{
							Weight close_to_enemy = Weight::WeightProximity(ptAdjacent, ptEnemy, aggression);
							Weight vacant(!World.IsOccupied(ptAdjacent, m_pAI->GetParent()));
							//TODO:  give a bonus to any of these hexes that has a crate.

							Weight overall = close_to_enemy + vacant;

							if (overall > bestStrategic)
							{
								ptStrategic = ptAdjacent;
								bestStrategic = overall;
							}
						}
					}
				}
			}
		}

		m_ptStrategicHex = ptStrategic;
    }

    return fImminentThreat;
}


//-----------------------------------------------------------------------------

#if 0 // not used anymore?

int TacticsStack::GetCount() const
{
    return m_tactics.size();
}

TacticalInfo* TacticsStack::Front() const
{
    TacticalInfo* pResult = NULL;
    if (!m_tactics.empty())
    {
        pResult = m_tactics.front();
        //TODO:  send suspended tactics to the back of the list
    }
    return pResult;
}

bool TacticsStack::PushTactic(TacticalInfo* pTactic)
{
    bool fResult = false;
    if (pTactic)
    {
        TacticalInfo* pOldHead = Front();
        if (pOldHead && (*pOldHead == *pTactic))
		{
			// kill duplicate tactic
			delete pTactic;
			fResult = false;
        }
		else
		{
	        m_tactics.push_front(pTactic);
			fResult = true;
		}

        //limit the size of the stack
        while (m_tactics.size() > 5)
        {
            TacticalInfo* pAbandonedTactic = m_tactics.back();
            m_tactics.pop_back();
            if (pAbandonedTactic)
            {
                delete pAbandonedTactic;
            }
        }
    }
    return fResult;
}

TacticalInfo* TacticsStack::PopTactic()
{
    TacticalInfo* pResult = NULL;
    if (!m_tactics.empty())
    {
        pResult = m_tactics.front();
        m_tactics.pop_front();
    }
    return pResult;
}

void TacticsStack::Clear()
{
    FOREACH(TacticsList, m_tactics, it)
    {
        TacticalInfo* pTactic = *it;
        delete pTactic;
    }
    m_tactics.clear();
}

#endif

//-----------------------------------------------------------------------------

#ifndef RETAIL_BUILD

VOID ToggleAIDebugCmd(int argc, char* argv[])
{
	AIFacet::ToggleAIDebugSpew();
}

CONSOLE("ToggleAiDebug",ToggleAIDebugCmd,"Toggle displaying AI debug spew");

#endif

//-----------------------------------------------------------------------------

bool AIFacet::m_DisplayAIDebugSpew = false;

AIFacet::AIFacet(int nCharacterId)
    :BaseFacet()
{
    m_pAICharacter = AICharacterManager::GetCharacter(nCharacterId);
	m_timeUpgradeWaiting = 0;
}


AIFacet::~AIFacet()
{
    m_pendingTactics.Clear();
    m_pAICharacter = NULL;
}

//-----------------------------------------------------------------------------

void AIFacet::Reset()
{
	// Flush all thoughts about the previous map
	// AI players can persist from old game, through lobby to new game
    m_pendingTactics.Clear();
	m_timeUpgradeWaiting = 0;
}

//-----------------------------------------------------------------------------

void AIFacet::SetCharacter(
	int nCharacterId)
{
	 m_pAICharacter= AICharacterManager::GetCharacter(nCharacterId);
	 
	 return;
}

void AIFacet::ToggleAIDebugSpew()
{
	m_DisplayAIDebugSpew = !m_DisplayAIDebugSpew;
}

//-----------------------------------------------------------------------------
// Returns human player (or AI if no humans) on self's team with least number of upgrades
Player* FindWeakTeamMate( Player* self )
{
	TeamId myTeam = self->GetTeam();
	Player* weak = NULL;
	int least = 0;
	PlayerList playerList;
	PlayerManager.GetPlayerList( playerList );
	for (unsigned i=0; i<playerList.size(); ++i)
	{
		Player* player = playerList[i];
		if (player != self && (player->GetTeam() == myTeam))
		{
			int num = player->GetNumUpgrades();
			if (player->IsAi())
			{
				const int Add = 100;
				ASSERT( Add > Game.Settings.MaxShipUpgrades );
				num += Add; // make AI less important than human players
			}
			if (weak == NULL || num < least)
			{
				weak = player;
				least = num;
			}
		}
	}
	return weak;
}

//-----------------------------------------------------------------------------

void AIFacet::Update()
{
    if (Game.IsOver() || Global.DisableAI)
    {
        return; // stop moving while player views the map
    }

    //REVIEW:  we should wait until the world is fully initialized (all villages, crates, etc. placed)
    //         before we decide on an initial tactic.

    TacticalInfo* pCurrentTactic = NULL;
    TACTIC tactical_echo = TACTIC::AI_NONE;
    Player* pPlayer = GetPlayer();

    pCurrentTactic = m_pendingTactics.Front();
    if (pCurrentTactic)
    {
        tactical_echo = pCurrentTactic->GetTactic();
        if (pCurrentTactic->IsValid() && !pCurrentTactic->TryComplete())
        {
            if (!pCurrentTactic->IsSuspended())
            {
				Point target = pCurrentTactic->GetStrategicPosition();

				std::vector<EntityId> curses;

				EntityVector entities;
				EntityManager.GetEntityList(entities);
				FOREACH(EntityVector, entities, itF)
				{
					BaseEntity* pEntity = *itF;
					switch ( pEntity->GetTile()->GetType() )
					{
					case Tile::BOMB:
						curses.push_back(pEntity->GetId());
						break;
					case Tile::WHIRLPOOL:
						{
						WhirlpoolFacet* whirl = pEntity->GetFacet<WhirlpoolFacet>();
						if (whirl != NULL)
						{
							// Some characters delay before noticing whirlpools.
							// depending on their speed/cannons you may sink them. 
							float t = whirl->GetTime();
							if (t >= m_pAICharacter->GetAwareTime())
							{
								curses.push_back(pEntity->GetId());
							}
						}
						break;
						}
					}
				}

				if (!curses.empty())
				{
					target = FindTargetToAvoidCurses(curses, target);
				}

                NavigateTo(target);
            }
            else
            {
                pCurrentTactic = NULL;
            }
        }
        else
        {
			if (pCurrentTactic->GetTactic() == TACTIC::AI_UPGRADE_SHIP)
			{
				m_timeUpgradeWaiting = 0;
			}
            m_pendingTactics.PopTactic();
            delete pCurrentTactic;
            //see comment in TacticsStack::Front()
            //pCurrentTactic = m_pendingTactics.Front();
            pCurrentTactic = NULL;
        }
    }

    //PERF:  it's a bit expensive to check this every frame
    bool fHasHumanTeammates = HasHumanTeammates();
    bool fCaptureInProgress = (tactical_echo == AI_CAPTURE_TOWN);
	bool fDefendingTown = (tactical_echo == AI_DEFEND_TOWN || tactical_echo == AI_REPAIR);

    //const Cargo* c = Team::GetCargo(pPlayer->GetTeam());
    //Debug::Print("Gold: %d, Rum: %d, Wood: %d\n", c->GetCount(ResourceType::Gold), c->GetCount(ResourceType::Rum), c->GetCount(ResourceType::Wood));
    
	bool newTactic = false;

    //these actions trump most current tactics
    if (pPlayer && m_pAICharacter)
    {
		// All upgrades cost the same
		static Cargo shipUpgrade = Good( Good::ShipArmor ).GetCost();
		if (pPlayer->CanAfford( shipUpgrade ))
		{
			m_timeUpgradeWaiting += Global.GetDT();
		}
		else // reset timer
		{
			m_timeUpgradeWaiting = 0;
		}

		int myHealth = GetHealth();

		// if the ai-player died, clear out all tactics
		if(myHealth < 1)
		{
			m_pendingTactics.Clear();
			return;
		}

		bool fHealthOK = m_pAICharacter->GetRepairHealthLevel() < myHealth;

		if (!newTactic && fCaptureInProgress)
			newTactic = UseGhostShip();
		if (!newTactic && fCaptureInProgress)
			newTactic = UsePowderKeg();
		if (!newTactic && (fCaptureInProgress || fDefendingTown))
			newTactic = UseWhirlpool();
        if (!newTactic && fHealthOK)
			newTactic = DefendTown();
        if (!newTactic && !fCaptureInProgress)
			newTactic = CherryPickTown();
        if (!newTactic && !fCaptureInProgress && fHealthOK)
			newTactic = Assist();
        if (!newTactic && InSafeHarbor())
			newTactic = Repair();
        if (!newTactic && !fCaptureInProgress)
			newTactic = FetchCrate(FindNearestCrate(), 2);
    }

	if (!pCurrentTactic && !newTactic)
    {
        if (pPlayer && m_pAICharacter)
        {
            // NOTE: cards are player-specific
			newTactic = StealInventory();

            //only allow AI teammates to upgrade if resources are not being used
			int delay = 0;
			Player* weak = FindWeakTeamMate( pPlayer );
			if (weak != NULL)
			{
				// Extension - make sure AI doesn't wait if player is fully upgraded
				if (weak->CanUpgrade())
				{
					// calculate based on relative strength to weakest human?
					int diff = pPlayer->GetNumUpgrades() - weak->GetNumUpgrades();
					if (weak->IsHuman())
					{
						delay = Math::Clamp<int>(20+diff*5, 10,40); // from 10 to 40 seconds
					}
					else if (diff > 0)
					{
						delay = diff*2; // from 0 to 18 seconds
					}
				}
			}
			if (m_timeUpgradeWaiting >= float(delay))
			{
				if (!newTactic)
	                newTactic = UpgradeShip();
            }

			// Let humans upgrade towns
            if (!fHasHumanTeammates)
			{
				if (!newTactic)
					newTactic = UpgradeTown();
            }

            if (!newTactic && ShouldRepair())
				newTactic = Repair();
            if (!newTactic)
				newTactic = CherryPickTown();
			if (!newTactic)
				newTactic = UseWeightedTactic();
			if (!newTactic)
				newTactic = Repair();
        }
    }
}

const TacticsStack& AIFacet::GetTacticsStack() const
{
	return m_pendingTactics;
}

//-----------------------------------------------------------------------------

bool AIFacet::UseWeightedTactic()
{
	Player* pPlayer = GetPlayer();

	Point playerPosition = pPlayer->GetHexPosition();

	float distanceAr = static_cast<float>(Weight::GetFar()) - static_cast<float>(Weight::GetClose());

	TACTIC bestTactic = AI_NONE;
	Weight bestWeight(0.0f, 1.0f);

	Cargo full;
	full.Add(ResourceType::Gold, Config.MaxCargo);
	full.Add(ResourceType::Rum, Config.MaxCargo);
	full.Add(ResourceType::Wood, Config.MaxCargo);
	bool cargoFull = (pPlayer->CanAfford( full ));

	BaseEntity* nearestCrate = NULL;
	if (!cargoFull)
	{
		nearestCrate = FindNearestCrate();
		if(nearestCrate != NULL)
		{
			BaseEntity* pEntity = nearestCrate;
			Weight fetchCrate = Weight::WeightDistanceCloseFar(playerPosition, pEntity->GetHexPosition(), m_pAICharacter->GetFetchCrateScalar());

			if(bestWeight < fetchCrate)
			{
				bestTactic = AI_FETCH_CRATE;
				bestWeight = fetchCrate;
			}
		}
	}
	
	BaseEntity* nearestFrigate = FindNearestFrigate();
	if(nearestFrigate != NULL)
	{
		BaseEntity* pEntity = nearestFrigate;
		Weight plunderFrigate = Weight::WeightDistanceCloseFar(playerPosition, pEntity->GetHexPosition(), m_pAICharacter->GetPlunderFrigateScalar());

		if(bestWeight < plunderFrigate)
		{
			bestTactic = AI_PLUNDER_FRIGATE;
			bestWeight = plunderFrigate;
		}
	}

	BaseEntity* nearestVillage = NULL;
	if (!cargoFull)
	{
		nearestVillage = FindNearestVillage();
		if(nearestVillage != NULL)
		{
			BaseEntity* pEntity = nearestVillage;
			Weight plunderVillage = Weight::WeightDistanceCloseFar(playerPosition, pEntity->GetHexPosition(), m_pAICharacter->GetPlunderVillageScalar());

			if(bestWeight < plunderVillage)
			{
				bestTactic = AI_PLUNDER_VILLAGE;
				bestWeight = plunderVillage;
			}
		}
	}
	
	BaseEntity* nearestPrioritizedTown = FindNearestPrioritizedTown();
	if(nearestPrioritizedTown != NULL)
	{
		BaseEntity* pEntity = nearestPrioritizedTown;
		BuildingFacet* pBuilding = pEntity->GetFacet<BuildingFacet>();
		if(pBuilding != NULL)
		{
			Weight captureTown = Weight::WeightDistanceCloseFar(playerPosition, pEntity->GetHexPosition(), m_pAICharacter->GetPlunderTownScalar());

			if(bestWeight < captureTown)
			{
				bestTactic = AI_CAPTURE_TOWN;
				bestWeight = captureTown;
			}
		}
	}

	bool fQueuedNew = false;

	switch(bestTactic)
	{
	case AI_FETCH_CRATE:
		fQueuedNew = FetchCrate(nearestCrate);
		break;

	case AI_PLUNDER_FRIGATE:
		fQueuedNew = PlunderFrigate(nearestFrigate);
		break;

	case AI_PLUNDER_VILLAGE:
		fQueuedNew = PlunderVillage(nearestVillage);
		break;

	case AI_CAPTURE_TOWN:
		fQueuedNew = CaptureTown(nearestPrioritizedTown);
		break;
	}

	return fQueuedNew;
}

//-----------------------------------------------------------------------------

float ReRange( float value, float src0, float src1, float target0, float target1)
{
	float t = (value - src0) / (src1 - src0);
	if (t <= 0)
	{
		return target0;
	}
	if (t >= 1.0f)
	{
		return target1;
	}
	return target0 + t*(target1-target0);
}

//-----------------------------------------------------------------------------

bool AIFacet::Repair()
{
    bool fValidDestination = false;
	CombatFacet* combat = GetParent()->GetFacet<CombatFacet>();
    if (combat)
    {
		if (combat->GetHealth() < combat->GetMaxHealth())
		{
			Point ptDestination;
			BuildingList buildings = EntityManager.FindTeamBuildings( combat->GetTeam() );
#if 0
			BaseEntity* pSafeHarbor = FindNearest(buildings, true);
#else
			BaseEntity* pSafeHarbor = NULL;
			float bestTime = 0;
			float damagePercent = 1.0f -  combat->GetHealthPercent();
			Point start = GetCurrentLocation();
			for (unsigned i=0; i<buildings.size(); ++i)
			{
				BuildingFacet* bldg = buildings[i];
				BaseEntity* entity = bldg->GetParent();
				// calculate how long it will take to sail there and fully repair
				int dist = bldg->GetMapTileDistance( start ) -1; // minus 1 to port
				float speed = combat->GetSpeed();
				float repairTime = entity->GetTile()->m_repairTime;
				// favor weak buildings to increase their defense
				float hp = bldg->GetParent()->GetFacet<CombatFacet>()->GetHealthPercent();
				if (hp < 0.75f)
				{
					// FAVOR = from 25% to 75% health
					// pretend it takes half to full time to repair
					float factor = ReRange(hp, 0.25f,0.75f, 0.5f,1.0f);
					repairTime *= factor;
				}
				// scale *2 for a round-trip travel (+1 to discourage)
				float time = 3*dist/speed + damagePercent*repairTime;
				if (pSafeHarbor == NULL || time < bestTime)
				{
					bestTime = time;
					pSafeHarbor = entity;
				}
			}
#endif
			if (pSafeHarbor)
			{
				ptDestination = pSafeHarbor->GetHexPosition();
				m_pendingTactics.PushTactic(new RepairTactic(this, ptDestination, pSafeHarbor));
				fValidDestination = true;
			}
		}
    }
    return fValidDestination;
}


bool AIFacet::FetchCrate(BaseEntity* crate, int maxDistance)
{
	if (crate != NULL)
	{
		Player* pPlayer = GetPlayer();
		if(pPlayer != NULL && m_pAICharacter != NULL)
		{
			Point hexPos = crate->GetHexPosition();
			if(maxDistance != 0)
			{
				if(!IsWithinRange(hexPos, maxDistance))
				{
					return false;
				}
			}

			m_pendingTactics.PushTactic(new FetchCrateTactic(this, hexPos));

			return true;
		}
	}
	return false;
}

Good::Type AIFacet::ChooseShipUpgrade()
{
    Player* pPlayer = GetPlayer();
    if (pPlayer && m_pAICharacter)
    {
		if (pPlayer->CanUpgrade())
        {
			Vector3 upgradeWeight = m_pAICharacter->GetPreferredShipUpgrade(pPlayer->GetNumUpgrades());

			WeightList<Good::Type> weightedUpgrade;

			if(pPlayer->CanUpgrade(Good::Type::ShipSpeed))
			{
				int weight = static_cast<int>(upgradeWeight.x * 100.0f);
				if( weight > 0 )
				{
					weightedUpgrade.Add(Good::Type::ShipSpeed, weight);
				}
			}

			if(pPlayer->CanUpgrade(Good::Type::ShipArmor))
			{
				int weight = static_cast<int>(upgradeWeight.y * 100.0f);
				if( weight > 0 )
				{
					weightedUpgrade.Add(Good::Type::ShipArmor, weight);
				}
			}

			if(pPlayer->CanUpgrade(Good::Type::ShipCannon))
			{
				int weight = static_cast<int>(upgradeWeight.z * 100.0f);
				if( weight > 0 )
				{
					weightedUpgrade.Add(Good::Type::ShipCannon, weight);
				}
			}

			Good::Type result = Good::Type::None;
			if(weightedUpgrade.Pick(result))
			{
				return result;
			}
        }
    }

    return Good::Type::None;
}

bool AIFacet::StealInventory()
{
    bool fResult = false;
    Player* pPlayer = GetPlayer();
    if (pPlayer && m_pAICharacter)
    {
        CurseCard card = pPlayer->GetCard();
        if (card.Type == CardType::StealGold
			|| card.Type == CardType::StealWood
			|| card.Type == CardType::StealRum)
        {
            int nMinimum = m_pAICharacter->GetStealInventoryMinimum();
            if (card.GetExpectedReward(pPlayer) >= nMinimum)
            {
                TacticalInfo* pTactic = new StealInventoryTactic(this, nMinimum);
                m_pendingTactics.PushTactic(pTactic);
                fResult = true;
            }
        }
    }
    return fResult;
}

bool AIFacet::UseGhostShip()
{
	bool fResult = false;
    Player* pPlayer = GetPlayer();
    if (pPlayer && m_pAICharacter)
    {
        CurseCard card = pPlayer->GetCard();
		TacticalInfo* currentTactic = m_pendingTactics.Front();
        if (card.Type == CardType::GhostShip
			&& currentTactic != NULL)
        {
			int distToTarget = -1;

			Point currentLocation = GetCurrentLocation();
			if(currentTactic->GetTargetHandle().IsValid())
			{
				BaseEntity* pEntAtPt = EntityManager.FindEntityById(currentTactic->GetTargetHandle().GetId());
				if(pEntAtPt != NULL)
				{
					BuildingFacet* pEntAtPtBuilding = pEntAtPt->GetFacet<BuildingFacet>();
					if(pEntAtPtBuilding != NULL)
					{
						if(pEntAtPtBuilding->HasMapTileDistances())
						{
							distToTarget = pEntAtPtBuilding->GetMapTileDistance(currentLocation);
						}
					}
				}
			}

			if(distToTarget == -1)
			{
				Point targetLocation = currentTactic->GetTargetPosition();
				distToTarget = Hex::Distance(currentLocation, targetLocation);
			}

			if(Weight::GetNearestGhostShipDist() < distToTarget
				&& distToTarget < Weight::GetFarthestGhostShipDist())
			{
				TacticalInfo* pTactic = new GhostShipTactic(this, currentTactic->GetTargetHandle());
				m_pendingTactics.PushTactic(pTactic);
				fResult = true;
			}
        }
    }
    return fResult;
}

bool AIFacet::UseWhirlpool()
{
	bool fResult = false;
    Player* pPlayer = GetPlayer();
    if (pPlayer && m_pAICharacter)
    {
        CurseCard card = pPlayer->GetCard();
		TacticalInfo* currentTactic = m_pendingTactics.Front();
        if (card.Type == CardType::Whirlpool
			&& currentTactic != NULL)
        {
			switch(currentTactic->GetTactic())
			{
			case AI_REPAIR:
			case AI_DEFEND_TOWN:
			case AI_CAPTURE_TOWN:
				if(currentTactic->GetTargetHandle().IsValid())
				{
					BaseEntity* pEntAtPt = EntityManager.FindEntityById(currentTactic->GetTargetHandle().GetId());
					if(pEntAtPt != NULL)
					{
						BuildingFacet* pEntAtPtBuilding = pEntAtPt->GetFacet<BuildingFacet>();
						if(pEntAtPtBuilding != NULL)
						{
							ASSERT(pEntAtPtBuilding->HasMapTileDistances());

							int distToTarget = pEntAtPtBuilding->GetMapTileDistance(GetCurrentLocation());
							if(distToTarget < 2)
							{
								Point buildingHex = pEntAtPt->GetHexPosition();

								EntityVector enemies;
								EntityManager.FindEnemiesInRange(enemies, buildingHex, 1, pPlayer->GetTeam());
								FOREACH(EntityVector, enemies, itF)
								{
									BaseEntity* pEntity = *itF;

									Player* player = ToPlayer(pEntity);
									if((player != NULL) && (!player->IsGhost()))
									{
										TacticalInfo* pTactic = new WhirlpoolTactic(this, EntityHandle(pEntity));
										m_pendingTactics.PushTactic(pTactic);
										fResult = true;
										break;
									}
								}
							}
						}
					}
				}
				break;
			}

        }
    }
    return fResult;
}

bool AIFacet::UsePowderKeg()
{
	bool fResult = false;

    Player* pPlayer = GetPlayer();
    if (pPlayer && m_pAICharacter)
    {
        CurseCard card = pPlayer->GetCard();
		TacticalInfo* currentTactic = m_pendingTactics.Front();
        if (card.Type == CardType::PowderKeg
			&& currentTactic != NULL)
        {
			switch(currentTactic->GetTactic())
			{
			case AI_CAPTURE_TOWN:
				if(currentTactic->GetTargetHandle().IsValid())
				{
					BaseEntity* pEntAtPt = EntityManager.FindEntityById(currentTactic->GetTargetHandle().GetId());
					if(pEntAtPt != NULL)
					{
						BuildingFacet* pEntAtPtBuilding = pEntAtPt->GetFacet<BuildingFacet>();
						if(pEntAtPtBuilding != NULL)
						{
							ASSERT(pEntAtPtBuilding->HasMapTileDistances());

							int distToTarget = pEntAtPtBuilding->GetMapTileDistance(GetCurrentLocation());
							if(distToTarget < Weight::GetFarthestPowderKegDist()
								&& Weight::GetNearestPowderKegDist() < distToTarget)
							{
								Point buildingHex = pEntAtPt->GetHexPosition();

								bool safeToPlaceBomb = true;
								PlayerList players = PlayerManager.FindPlayers(pPlayer->GetTeam());
								FOREACH(PlayerList, players, itF)
								{
									Player* currentPlayer = *itF;
									
									short distToTarget = pEntAtPtBuilding->GetMapTileDistance(currentPlayer->GetHexPosition());
									if(distToTarget < Weight::GetNearestPowderKegDist())
									{
										safeToPlaceBomb = false;
										break;
									}
								}

								bool healthTooLow = false;
								CombatFacet* pCombatFacet = pEntAtPt->GetFacet<CombatFacet>();
								if((pCombatFacet != NULL) && (pCombatFacet->GetHealth() < 1))
								{
									healthTooLow = true;
								}

								if(safeToPlaceBomb && (!healthTooLow))
								{
									ForEachHexDirection(dir)
									{
										Point pt = Hex::Add(buildingHex, dir);
										if(World.IsVacant(pt) && World.IsSailable(pt))
										{
											TacticalInfo* pTactic = new PowderKegTactic(this, pt);
											m_pendingTactics.PushTactic(pTactic);
											fResult = true;
											break;
										}
									}
								}
							}
						}
					}
				}
				break;
			}
		}
	}

	return fResult;
}

bool AIFacet::UpgradeShip()
{
    bool fCanAfford = false;

    BaseEntity* pParent = GetParent();
    Player* pPlayer = this->GetPlayer();
    if (pParent && pPlayer && m_pAICharacter)
    {
        BuildingFacet* pPlayerBase = EntityManager.FindBase(pParent->GetTeam());
        if (pPlayerBase)
        {
            Good::Type upgrade = ChooseShipUpgrade();
            if (upgrade != Good::Type::None)
            {
                Cargo cost = Good::CostOf(upgrade);
                if (m_pAICharacter->LazyUpgradeShip()) // Todo: no longer used by AI characters?
                {
                    cost.Pad(); // add 1 to each non-zero resource
                }

                fCanAfford = pPlayer->CanAfford(cost);
				if (fCanAfford)
                {
                    TacticalInfo* pTactic = new UpgradeShipTactic(this, pPlayerBase->GetParent()->GetHexPosition(), upgrade);
                    m_pendingTactics.PushTactic(pTactic);
                }
            }
        }
    }
    return fCanAfford;
}

bool AIFacet::HireWorker()
{
    return HireWorker(ResourceType::None);
}

bool AIFacet::HireWorker(ResourceType specific_resource)
{
    bool fResult = false;
#if 0 // Experiment with not hiring workers.
    Player* pPlayer = this->GetPlayer();
    if (pPlayer && m_pAICharacter)
    {
        Cargo cost = Good::CostOf(Good::Type::TownWorker);
        if (m_pAICharacter->LazyHireWorker())
        {
            cost.Pad();
        }

        if (pPlayer->CanAfford(cost))
        {
            Weight best;
            const Cargo* pInventory = Team::GetCargo(pPlayer->GetTeam());
            int cTotalWorkers = pPlayer->GetNumWorkers();
            //TODO:  what's the programmatic way to know that there are only 4 raw materials?
            int nAverageWorkersPerResource = cTotalWorkers / 4;


            BaseEntity* pTarget = NULL;
            BuildingList buildings = EntityManager.FindBuildings(pPlayer);
            FOREACH(BuildingList, buildings, it)
            {
                BuildingFacet* pBuilding = *it;
                if (pBuilding)
                {
                    std::vector<ResourceFacet*> resources;
                    pBuilding->GetResources( resources );
                    for( unsigned i = 0; i < resources.size(); ++i )
                    {
                        ResourceFacet *pResource = resources[i];
                        if (pResource)
                        {
                            ResourceType r = pResource->GetResourceType();
                            if (r == specific_resource || specific_resource == ResourceType::None)
                            {
                                int cExistingResourceWorkers = pPlayer->GetNumWorkers(r);
                                //there can't be any more than one worker per hex
                                //   and we want to make sure we don't overload production of any single resource
                                if (0 == pResource->GetNumWorkers() && cExistingResourceWorkers <= nAverageWorkersPerResource)
                                {
                                    Weight healthy = Weight::WeightHealth(GetBuildingHealth(pBuilding), 2.0f);
                                    Weight fortified(pBuilding->GetNumUpgrades() > 1, 1.0f);
                                    Weight in_stock(pInventory->GetCount(r) > 2, 1.0f); 
                                    Weight in_production(cExistingResourceWorkers > 0, 3.0f);
                                    //REVIEW:  weight proximity of nearest enemy?

                                    Weight overall = healthy + fortified - in_stock - in_production;

                                    if (pTarget == NULL || overall > best)
                                    {
                                        pTarget = pResource->GetParent();
                                    }
                                }
                            }
                        }
                    }
                }
            }

            if (pTarget)
            {
                TacticalInfo* pTactic = new HireWorkerTactic(this, pTarget->GetHexPosition());
                m_pendingTactics.PushTactic(pTactic);
                fResult = true;
            }
        }
    }
#endif
    return fResult;
}

bool AIFacet::EnsureWorker(ResourceType specific_resource)
{
    bool fResult = false;
    Player* pPlayer = this->GetPlayer();
    if (pPlayer)
    {
        if (pPlayer->GetNumWorkers(specific_resource) == 0)
        {
            //CONSISTENCY:  return true only if a worker was hired
            fResult = HireWorker(specific_resource);
        }
    }
    return fResult;
}

bool AIFacet::UpgradeTown()
{
    bool fResult = false;
    Player* pPlayer = this->GetPlayer();
    if (pPlayer && m_pAICharacter)
    {
        Cargo cost = Good::CostOf(Good::Type::TownUpgrade);
        if (m_pAICharacter->LazyUpgradeTown())
        {
            cost.Pad();
        }
        if (pPlayer->CanAfford(cost))
        {
            BuildingList allied_buildings = EntityManager.FindBuildings(pPlayer);
            EntityVector candidates;
            FOREACH(BuildingList, allied_buildings, it)
            {
                BuildingFacet* pBuilding = *it;
                if (pBuilding && !IsBase(pBuilding))
                {
                    candidates.push_back(pBuilding->GetParent());
                }
            }

            BaseEntity* pTarget = PrioritizeTownsForUpgrade(candidates);
            if (pTarget)
            {
                TacticalInfo* pTactic = new UpgradeTownTactic(this, pTarget->GetHexPosition());
                m_pendingTactics.PushTactic(pTactic);
                fResult = true;
            }
        }
    }
    return fResult;
}


bool AIFacet::PlunderVillage(BaseEntity* pTarget)
{
	if(pTarget != NULL)
	{
		Player* pPlayer = GetPlayer();
		if (pPlayer!= NULL && m_pAICharacter != NULL)
		{
			m_pendingTactics.PushTactic(new PlunderTactic(this, pTarget->GetHexPosition()));

			return true;
		}
	}
    return false;
}

bool AIFacet::PlunderFrigate(BaseEntity* pTarget)
{
	if(pTarget != NULL)
	{
		Player* pPlayer = GetPlayer();
		if(pPlayer!= NULL && m_pAICharacter != NULL)
		{
			m_pendingTactics.PushTactic(new PlunderFrigateTactic(this, pTarget));

			return true;
		}
	}
	return false;
}

bool AIFacet::Assist()
{
    EntityHandle hTarget;
    Player* pPlayer = this->GetPlayer();
    if (pPlayer)
    {
        PlayerList players = PlayerManager.FindPlayers(pPlayer->GetTeam());
        FOREACH(PlayerList, players, it)
        {
            Player* pTeammate = *it;
            if (pTeammate && pPlayer->GetPlayerId() != pTeammate->GetPlayerId())
            {                
                if (IsWithinRange(pTeammate->GetHexPosition(), m_pAICharacter->GetAssistRadius()))
                {
                    CombatFacet* pTeamFighter = pTeammate->GetCombatFacet();
                    if (pTeamFighter && pTeamFighter->IsFighting() && IsVulnerable(pTeamFighter->GetParent()))
                    {
                        hTarget = FindWeakest(pTeamFighter->GetCurrentTargets());
                        break;
                    }
                }
            }
        }

        if (hTarget.IsValid())
        {
            m_pendingTactics.PushTactic(new AssistTactic(this, hTarget));
        }
    }
    return hTarget.IsValid();

}

bool AIFacet::CherryPickTown()
{
    bool fValidDestination = false;
    Player* pPlayer = this->GetPlayer();
    if (pPlayer)
    {
		int myHealth = pPlayer->GetHealth();
		if (myHealth < m_pAICharacter->GetRepairHealthLevel())
		{
			return false; // not a good idea if we are severely damaged
		}
        Point ptDestination;
        BuildingList all_buildings = EntityManager.GetBuildings();
		BaseEntity* pTarget = 0;
		short closestTown = 0;
        FOREACH(BuildingList, all_buildings, it)
        {
            BuildingFacet* pBuilding = *it;
            if (pBuilding && pBuilding->IsPlundered())
			{
				short distance = pBuilding->GetMapTileDistance(GetCurrentLocation());
				if(distance < 10 && (pTarget == 0 || distance < closestTown))
				{
					closestTown = distance;
					pTarget = pBuilding->GetParent();
				}
            }
        }

		if (pTarget)
		{
			ptDestination = pTarget->GetHexPosition();
			m_pendingTactics.PushTactic(new CaptureTownTactic(this, ptDestination, EntityHandle(pTarget)));
			fValidDestination = true;
		}
    }
    return fValidDestination;
}

bool AIFacet::CaptureTown(BaseEntity* pTarget)
{
	if (pTarget != NULL)
	{
		Player* pPlayer = GetPlayer();
		if(pPlayer!= NULL && m_pAICharacter != NULL)
		{
			m_pendingTactics.PushTactic(new CaptureTownTactic(this, pTarget->GetHexPosition(), pTarget));
			return true;
		}
	}
	return false;
}

bool AIFacet::DefendTown()
{
    bool fValidDestination = false;
    Player* pPlayer = this->GetPlayer();
    if (pPlayer)
    {
        Point ptDestination;
        BuildingList team_buildings = EntityManager.FindTeamBuildings(pPlayer->GetTeam());
        EntityVector candidates;
        FOREACH(BuildingList, team_buildings, it)
        {
            BuildingFacet* pBuilding = *it;
            if (pBuilding && IsVulnerableTown(pBuilding) && IsEnemyNear(pBuilding))
            {
                candidates.push_back(pBuilding->GetParent());
            }
        }

        BaseEntity* pNearestSiege = FindNearest(candidates, true);
        if (pNearestSiege)
        {
            ptDestination = pNearestSiege->GetHexPosition();
            fValidDestination = IsWithinRange(ptDestination, m_pAICharacter->GetDefendRadius());
        }
        
        if (fValidDestination)
        {
            m_pendingTactics.PushTactic(new DefendTownTactic(this, ptDestination, EntityHandle(pNearestSiege)));
        }
    }
    return fValidDestination;
}


Point AIFacet::FindTargetToAvoidCurses(std::vector<EntityId>& curseEntities, Point target)
{
	Point bestTarget = target;

	TacticalInfo* currentTactic = m_pendingTactics.Front();
	if(currentTactic != NULL)
	{
		EntityHandle targetHandle = currentTactic->GetTargetHandle();
		BaseEntity* pEntity = targetHandle.GetEntity();
		Point currentLocation = GetCurrentLocation();

		switch(currentTactic->GetTactic())
		{
		case AI_CAPTURE_TOWN:
		case AI_DEFEND_TOWN:
		case AI_REPAIR:
			{
				ASSERT(pEntity != NULL);
				Point buildingHex = pEntity->GetHexPosition();

				Weight bestThreat = GetPointThreatForCurses(curseEntities, bestTarget);
				if(0.0f < bestThreat.GetWeight())
				{
					ForEachHexDirection(dir)
					{
						Point pt = Hex::Add(buildingHex, dir);
						if((World.IsSailable(pt) && World.IsVacant(pt)) || (pt == currentLocation))
						{
							Weight ptThreat = GetPointThreatForCurses(curseEntities, pt);

							if(ptThreat < bestThreat)
							{
								bestThreat = ptThreat;
								bestTarget = pt;
							}
						}
					}
				}
			}
			break;

		default:
			break;
		}
	}

	return bestTarget;
}

Weight AIFacet::GetPointThreatForCurses(std::vector<EntityId>& curseEntities, Point target)
{
	Weight threat(0.0f, 1.0f);

	FOREACH(std::vector<EntityId>, curseEntities, itF)
	{
		EntityId curseId = *itF;
		BaseEntity* curseEntity = EntityManager.FindEntityById(curseId);
		if(curseEntity != NULL)
		{
			int distanceToCurse = Hex::Distance(target, curseEntity->GetHexPosition());
			WhirlpoolFacet* whirlPool = curseEntity->GetFacet<WhirlpoolFacet>();
			
			if (whirlPool != NULL)
			{
				// a whirlpool is on this hex
				if(distanceToCurse < 1)
				{
					threat = threat + Weight(1.0f, 3.0f);
				}
			}

			BombFacet* bomb = curseEntity->GetFacet<BombFacet>();
			if (bomb != NULL)
			{
				// a bomb is close enough to this hex to hit it
				if(distanceToCurse < 2)
				{
					threat = threat + Weight(1.0f, static_cast<float>(2 - distanceToCurse));
				}
			}
		}
	}

	return threat;
}

bool AIFacet::IsAlliedBuilding(BuildingFacet* pBuilding)
{
    bool fResult = false;

    if (pBuilding)
    {
        BaseEntity* pParent = pBuilding->GetParent();
        if (pParent)
        {
            fResult = this->GetParent()->GetTeam() == pParent->GetTeam();
        }
    }
    return fResult;
}

bool AIFacet::IsVillage(BuildingFacet* pBuilding)
{
    bool fResult = false;

    if (pBuilding)
    {
        BaseEntity* pParent = pBuilding->GetParent();
        if (pParent)
        {
            const Tile* pTile = pParent->GetTile();
            fResult = (pTile && (pTile->GetType() == Tile::TileType::VILLAGE));
        }
    }
    return fResult;
}

bool AIFacet::IsBase(BuildingFacet* pBuilding)
{
    bool fResult = false;

    if (pBuilding)
    {
        BaseEntity* pParent = pBuilding->GetParent();
        if (pParent)
        {
            const Tile* pTile = pParent->GetTile();
            fResult = (pTile && (pTile->GetType() == Tile::TileType::BASE));
        }
    }
    return fResult;
}



bool AIFacet::IsConquerableTown(BuildingFacet* pBuilding)
{
    bool fResult = false;

    if (pBuilding)
    {
        BaseEntity* pParent = pBuilding->GetParent();
        if (pParent)
        {
            bool fOccupyable = false;
            bool fAllied = false;
			bool fReachable = false;
            const Tile* pTile = pParent->GetTile();

            fOccupyable = (pTile && (pTile->GetType() == Tile::TileType::TOWN));
            fAllied = this->GetParent()->GetTeam() == pParent->GetTeam();
			fReachable = pBuilding->HasMapTileDistances() && (pBuilding->GetMapTileDistance(GetCurrentLocation()) > 0);
            fResult = fOccupyable && !fAllied && fReachable;
        }
    }
    return fResult;
}

bool AIFacet::IsVulnerableTown(BuildingFacet* pBuilding)
{
    bool fResult = false;

    if (pBuilding)
    {
        BaseEntity* pParent = pBuilding->GetParent();
        if (pParent)
        {
            bool fOccupyable = false;
            const Tile* pTile = pParent->GetTile();

            fOccupyable = (pTile && (pTile->GetType() == Tile::TileType::TOWN));
            fResult = fOccupyable && IsVulnerable(pParent);
        }
    }
    return fResult;
}

bool AIFacet::IsVulnerable(BaseEntity* pEntity)
{
    bool fResult = false;

    if (pEntity)
    {
        float percentHealth = 1.0f;
        CombatFacet* pFighter = GetFacet<CombatFacet>(pEntity);
        if (pFighter)
        {
			percentHealth = pFighter->GetHealthPercent();
        }
        fResult = (percentHealth < 0.85f);
    }
    return fResult;
}

int AIFacet::GetBuildingHealth(BuildingFacet* pBuilding)
{
    int nResult = 0;

    if (pBuilding)
    {
        BaseEntity* pParent = pBuilding->GetParent();
        if (pParent)
        {
            CombatFacet* pFighter = pParent->GetFacet<CombatFacet>();
            if (pFighter)
            {
                nResult = pFighter->GetHealth();
            }
        }
    }
    return nResult;
}


bool AIFacet::IsEnemyNear(BuildingFacet* pBuilding)
{
    bool fResult = false;

    if (pBuilding)
    {
        BaseEntity* pParent = pBuilding->GetParent();
        if (pParent)
        {
            fResult = IsEnemyNear(pParent->GetHexPosition());
        }
    }
    return fResult;
}


bool AIFacet::IsEnemyNear(Point pt)
{
    bool fResult = false;
    Player* pPlayer = this->GetPlayer();

    if (pPlayer)
    {
        TeamId our_team = pPlayer->GetTeam();
        PlayerList players = PlayerManager.GetPlayerList();
        FOREACH(PlayerList, players, it)
        {
            Player* pOther = *it;
            if (pOther && (our_team != pOther->GetTeam()) && (!pOther->IsGhost()))
            {
                int estimate = Hex::Distance(pOther->GetHexPosition(), pt);
                fResult = fResult || estimate < m_pAICharacter->GetPerceivedThreatRadius();
                break;
            }
        }
    }
    return fResult;
}

bool AIFacet::IsImminentThreat(Point ptFoe)
{
    return IsImminentThreat(GetCurrentLocation(), ptFoe);
}

bool AIFacet::IsImminentThreat(Point ptFriend, Point ptFoe)
{
    bool fResult = false;
    if (m_pAICharacter)
    {
        fResult = (Hex::Distance(ptFriend, ptFoe) <= m_pAICharacter->GetImminentThreatRadius());
    }
    return fResult;
}


bool AIFacet::IsWithinRange(Point pt, int nRange)
{
    return Hex::Distance(GetCurrentLocation(), pt) <= nRange;
}

bool AIFacet::IsOutsideTacticalRange(Point pt)
{
    bool fResult = false;
    if (m_pAICharacter)
    {
        fResult = !IsWithinRange(pt, m_pAICharacter->GetTacticalRadius());
    }
    return fResult;
}

int AIFacet::GetHealth()
{
    int nResult = 0;
    BaseEntity* pParent = GetParent();
    if (pParent)
    {
        CombatFacet* pFighter = GetFacet<CombatFacet>(pParent);
        if (pFighter)
        {
            nResult = pFighter->GetHealth();
        }
    }
    return nResult;
}

int AIFacet::GetMaxHealth()
{
    int nResult = 0;
    BaseEntity* pParent = GetParent();
    if (pParent)
    {
        CombatFacet* pFighter = GetFacet<CombatFacet>(pParent);
        if (pFighter)
        {
            nResult = pFighter->GetMaxHealth();
        }
    }
    return nResult;
}

int AIFacet::GetCannons()
{
    int nResult = 0;
    BaseEntity* pParent = GetParent();
    if (pParent)
    {
        CombatFacet* pFighter = GetFacet<CombatFacet>(pParent);
        if (pFighter)
        {
            nResult = pFighter->GetCannons();
        }
    }
    return nResult;
}

bool AIFacet::ShouldRepair()
{
    bool fResult = false;
    if (m_pAICharacter)
    {
        fResult = this->GetHealth() <= m_pAICharacter->GetRepairHealthLevel();

		TACTIC currentTactic = AI_NONE;
		if (GetTacticsStack().Front() != NULL)
		{
			currentTactic = GetTacticsStack().Front()->GetTactic();
		}

		// if we are currently in a hostile situation, make sure that leaving to repair
		// is not hurting our team, they may be in the area helping
		if (fResult)
		{
			switch(currentTactic)
			{
			case AI_CAPTURE_TOWN:
			case AI_PLUNDER_VILLAGE:
			case AI_PLUNDER_FRIGATE:
			case AI_ASSIST:
				fResult = IsOutmatched();
				break;
			}
		}
    }
    return fResult;
}

Point AIFacet::GetCurrentLocation() const
{
    Point ptResult;
    BaseEntity* pParent = GetParent();
    if (pParent)
    {
        ptResult = pParent->GetHexPosition();
    }
    return ptResult;
}

Point AIFacet::GetBaseLocation()
{
    Point ptResult;
    BaseEntity* pParent = GetParent();
    Player* pPlayer = this->GetPlayer();
    if (pParent && pPlayer)
    {
        BuildingFacet* pPlayerBase = EntityManager.FindBase(pParent->GetTeam());
        if (pPlayerBase)
        {
            ptResult = pPlayerBase->GetParent()->GetHexPosition();
        }
    }
    return ptResult;
}


Player* AIFacet::GetPlayer()
{
    Player* pResult = NULL;
    BaseEntity* pParent = GetParent();
    if (pParent)
    {
        PlayerFacet* pFacet = GetFacet<PlayerFacet>(pParent);
        if (pFacet)
        {
            pResult = pFacet->GetPlayer();
        }
    }

    return pResult;
}

TeamId AIFacet::GetTeam()
{
    BaseEntity* pParent = GetParent();
    return pParent ? pParent->GetTeam() : TeamId::Invalid;
}


bool AIFacet::HasHumanTeammates()
{
    bool fResult = false;
    Player* pPlayer = this->GetPlayer();
    if (pPlayer)
    {
        PlayerList players = PlayerManager.FindPlayers(pPlayer->GetTeam());
        FOREACH(PlayerList, players, it)
        {
            Player* pTeammate = *it;
            if (pTeammate && pTeammate->IsHuman())
            {
                fResult = true;
                break;
            }
        }
    }
    return fResult;

}

BaseEntity* AIFacet::PrioritizeTownsForCapture(const EntityVector& entities)
{
	BaseEntity* pResult = NULL;

	Player* pPlayer = GetPlayer();
	ASSERT(pPlayer != NULL);

	if(m_DisplayAIDebugSpew)
	{
		DebugChannel.Printf("-- %S - evaluating the best town to capture --\n", pPlayer->GetGamerTag());
	}

	TeamId ourTeam = pPlayer->GetTeam();
	Point ourPos = GetCurrentLocation();
	BuildingFacet* pPlayerBase = EntityManager.FindBase(ourTeam);
	Point ourBasePort;
	if (pPlayerBase != NULL)
	{
		ourBasePort = GetWaterPort(pPlayerBase);
	}
	else // Todo: need to handle user maps with no lairs?
	{
		// could pick a town we own, center of map or our current position?
		ourBasePort = pPlayer->GetHexPosition();
	}

	EntityVector allEntities;
	EntityManager.GetEntityList(allEntities);

	// determine the value of each resource type
	float rumCount = 0;
	float goldCount = 0;
	float woodCount = 0;
	BuildingList buildings = EntityManager.GetBuildings();
	FOREACH_const(BuildingList, buildings, itFa)
    {
		BuildingFacet* pBuilding = *itFa;

		BuildingFacet::Shape shape = pBuilding->GetShape();

		std::vector<ResourceFacet*> buildingResources;
		pBuilding->GetResources(buildingResources);
		FOREACH_const(std::vector<ResourceFacet*>, buildingResources, itFb)
		{
			ResourceFacet* pResource = *itFb;
			switch(pResource->GetResourceType())
			{
			case ResourceType::Rum:
				if(shape == BuildingFacet::ShapeEnum::Village)
					rumCount += Weight::GetVillageResource();
				else
					rumCount += Weight::GetTownResource();
				break;

			case ResourceType::Gold:
				if(shape == BuildingFacet::ShapeEnum::Village)
					goldCount += Weight::GetVillageResource();
				else
					goldCount+= Weight::GetTownResource();
				break;

			case ResourceType::Wood:
				if(shape == BuildingFacet::ShapeEnum::Village)
					woodCount += Weight::GetVillageResource();
				else
					woodCount+= Weight::GetTownResource();
				break;
			}
		}
	}

	float rumValue = 1.0f;
	float goldValue = 1.0f;
	float woodValue = 1.0f;

	float denom = rumCount + goldCount + woodCount;
	if ( denom > 0.0f )
	{
		rumValue	= 1.0f - ( rumCount / denom );
		goldValue	= 1.0f - ( goldCount / denom );
		woodValue	= 1.0f - ( woodCount / denom);
	}
	else
	{
		int dummy = 1;
	}

	// build up our worst-case towns for each weight category
	float worstLogistic = 0.001f;
	float worstThreat = 0.001f;
	float worstEnemyRepair = 0.001f;
	float worstVulnerability = 0.001f;
	float worstDistanceFromBase = 0.001f;
	FOREACH_const(EntityVector, entities, itFa)
    {
		BaseEntity* pEntity = *itFa;

		BuildingFacet* pBuilding = pEntity->GetFacet<BuildingFacet>();
		ASSERT(pBuilding != NULL);

		CombatFacet* pBuildingCombat = pEntity->GetFacet<CombatFacet>();
        ASSERT(pBuildingCombat != NULL);

		// logistic
		float distanceToTown = static_cast<float>(pBuilding->GetMapTileDistance(ourPos));
		ASSERT(0.0f <= distanceToTown);
		worstLogistic = max(worstLogistic, distanceToTown);

		// distance from pirate base
		float distanceToBase = 0.0f;
		distanceToBase = static_cast<float>(pBuilding->GetMapTileDistance(ourBasePort));
		worstDistanceFromBase = max(worstDistanceFromBase, distanceToBase);

		// threat
		float townThreat = 0.0f;
		float enemiesRepairing = 0.0f;
		Point townPosition = pEntity->GetHexPosition();
		
		int townCannons = 0;
		switch(pBuilding->GetUpgradeLevel())
		{
		case TownUpgrade::Enum::Plundered:
			break;

		case TownUpgrade::Enum::Zero:
			townCannons = 1;
			break;

		case TownUpgrade::Enum::Upgrade1:
			townCannons = 2;
			break;

		case TownUpgrade::Enum::Upgrade2:
			townCannons = 3;
			break;
		}
		townThreat += static_cast<float>(townCannons);
		
		FOREACH_const(EntityVector, allEntities, itFb)
		{
			BaseEntity* pCurrEnt = *itFb;

			Player* player = ToPlayer(pCurrEnt);
			bool ghostPlayer = false;
			if((player != NULL) && (player->IsGhost()))
			{
				ghostPlayer = true;
			}

			short distanceFromBuilding = pBuilding->GetMapTileDistance(pCurrEnt->GetHexPosition());
			if(0 < distanceFromBuilding
				&& distanceFromBuilding < 3)
			{
				CombatFacet* pCurrEntCombat = pCurrEnt->GetFacet<CombatFacet>();
				if(pCurrEntCombat)
				{
					if(pCurrEntCombat->GetTeam() != ourTeam)
					{
						if(!ghostPlayer)
						{
							townThreat += static_cast<float>(pCurrEntCombat->GetCannons());

							if(pCurrEntCombat->GetTeam() == pBuildingCombat->GetTeam())
							{
								enemiesRepairing += 1.0f;
							}
						}
					}
					else
					{
						townThreat -= static_cast<float>(pCurrEntCombat->GetCannons());
					}
				}
			}
		}
		worstThreat = max(worstThreat, townThreat);
		worstEnemyRepair = max(worstEnemyRepair, enemiesRepairing);

		worstVulnerability = max(static_cast<float>(pBuildingCombat->GetHealth()), worstVulnerability);
	}

	// now find the best match
	Weight best(0.0f);
	FOREACH_const(EntityVector, entities, itFa)
    {
		BaseEntity* pEntity = *itFa;

		BuildingFacet* pBuilding = pEntity->GetFacet<BuildingFacet>();
		ASSERT(pBuilding != NULL);

		CombatFacet* pBuildingCombat = pEntity->GetFacet<CombatFacet>();
		ASSERT(pBuildingCombat != NULL);

		// weigh the value of the town based on its resources
		float resourceValue = 0.0f;
		std::vector<ResourceFacet*> townResources;
		pBuilding->GetResources(townResources);
		FOREACH_const(std::vector<ResourceFacet*>, townResources, itFb)
		{
			ResourceFacet* pResource = *itFb;
			switch(pResource->GetResourceType())
			{
			case ResourceType::Rum:
				resourceValue += rumValue;
				break;

			case ResourceType::Gold:
				resourceValue += goldValue;
				break;

			case ResourceType::Wood:
				resourceValue += woodValue;
				break;
			}
		}
		Weight value(resourceValue, Weight::GetTownResourceValue());

		// weigh the logistic of the town
		float distanceToTown = static_cast<float>(pBuilding->GetMapTileDistance(ourPos));
		Weight logistic(distanceToTown / worstLogistic, Weight::GetTownDistance());

		// weight the distance to our pirate base
		float distanceToBase = 0.0f;
		float enemiesRepairing = 0.0f;
		distanceToBase = static_cast<float>(pBuilding->GetMapTileDistance(ourBasePort));
		Weight pirateBaseDistance(distanceToBase / worstDistanceFromBase, Weight::GetDistanceToPirateBase());

		// weigh the threat of the town
		float townThreat = 0.0f;	
		Point townPosition = pEntity->GetHexPosition();

		int townCannons = 0;
		switch(pBuilding->GetUpgradeLevel())
		{
		case TownUpgrade::Enum::Plundered:
			break;

		case TownUpgrade::Enum::Zero:
			townCannons = 1;
			break;

		case TownUpgrade::Enum::Upgrade1:
			townCannons = 2;
			break;

		case TownUpgrade::Enum::Upgrade2:
			townCannons = 3;
			break;
		}
		townThreat += static_cast<float>(townCannons);

		int enemiesAssisting = 0;
		FOREACH_const(EntityVector, allEntities, itFb)
		{
			BaseEntity* pCurrEnt = *itFb;

			Player* player = ToPlayer(pCurrEnt);
			bool ghostPlayer = false;
			if((player != NULL) && (player->IsGhost()))
			{
				ghostPlayer = true;
			}

			short distanceFromBuilding = pBuilding->GetMapTileDistance(pCurrEnt->GetHexPosition());
			if(0 < distanceFromBuilding
				&& distanceFromBuilding < 3)
			{
				CombatFacet* pCurrEntCombat = pCurrEnt->GetFacet<CombatFacet>();
				if(pCurrEntCombat)
				{
					if(pCurrEntCombat->GetTeam() != ourTeam)
					{
						if(!ghostPlayer)
						{
							townThreat += static_cast<float>(pCurrEntCombat->GetCannons());

							if(pCurrEntCombat->GetTeam() == pBuildingCombat->GetTeam())
							{
								++enemiesAssisting;
								enemiesRepairing += 1.0f;
							}
						}
					}
					else
					{
						townThreat -= static_cast<float>(pCurrEntCombat->GetCannons());
					}
				}
			}
		}
		Weight threat(townThreat / worstThreat, Weight::GetNumberOfCannons());
		Weight enemyRepair(enemiesRepairing / worstEnemyRepair, Weight::GetEnemyRepair());

		Weight vulnerability(pBuildingCombat->GetHealth() / worstVulnerability, Weight::GetTownVulnerability());

		// now add up the weights and see if its better than what we have
		Weight total = value - threat - enemyRepair - vulnerability - logistic - pirateBaseDistance;
		if(pResult == NULL || total > best)
		{
			best = total;
			pResult = pEntity;
		}

#ifndef RETAIL_BUILD
		if(m_DisplayAIDebugSpew)
		{
			DebugChannel.Printf("%S", pEntity->GetFacet<BuildingFacet>()->GetName());

			DebugChannel.Printf("Town Cannons(%d), Town Armor(%d), Enemies Assisting(%d), Distance To Town(%d), Distance From Base(%d)\n", 
				townCannons, pBuildingCombat->GetHealth(), enemiesAssisting, static_cast<int>(distanceToTown), static_cast<int>(distanceToBase));

			DebugChannel.Printf("Weights[total = %2.4f (value = %2.4f, threat = %2.4f, enemyRepair = %2.4f, vulnerability = %2.4f, logistic = %2.4f, pirateBaseDistance = %2.4f)]\n", 
				total.GetWeight(), value.GetWeight(), threat.GetWeight(), enemyRepair.GetWeight(), vulnerability.GetWeight(), logistic.GetWeight(), pirateBaseDistance.GetWeight());

			DebugChannel.Printf("\n");
		}
#endif
	}

#ifndef RETAIL_BUILD
	if(m_DisplayAIDebugSpew)
	{
		if (pResult != NULL)
		{
			DebugChannel.Printf("-- %S chosen for capture --\n", pResult->GetFacet<BuildingFacet>()->GetName());
		}
	}
#endif

	return pResult;
}

BaseEntity* AIFacet::PrioritizeTownsForUpgrade(const EntityVector& entities)
{
    BaseEntity* pResult = NULL;
    Weight best;

    FOREACH_const(EntityVector, entities, it)
    {
        BaseEntity* pEntity = *it;
        int health = 0;

        BuildingFacet* pBuilding = pEntity->GetFacet<BuildingFacet>();
        if (pBuilding)
        {
			int nCurrentUpgrades = pBuilding->GetNumUpgrades();
			int nMaxUpgrades = Game.Settings.MaxTownUpgrades;

            bool fUpgradable = nCurrentUpgrades < nMaxUpgrades;
            Weight productive = Weight::WeightProductivity(pBuilding->GetNumWorkers(), 1.0f);

            CombatFacet* pFighter = pEntity->GetFacet<CombatFacet>();
            if (pFighter)
            {
                health = pFighter->GetHealth();
            }

            Weight healthy = Weight::WeightHealth(health, 2.0f);

            Weight threatened;
            BaseEntity* pEnemy = FindNearestEnemy(pEntity->GetHexPosition());
            if (pEnemy)
            {
                threatened = Weight::WeightProximity(pEntity->GetHexPosition(), pEnemy->GetHexPosition(), 3.0f);
            }
            Weight overall = productive + healthy - threatened;
            if (fUpgradable && (pResult == NULL || overall > best))
            {
                pResult = pEntity;
                best = overall;
            }
        }
    }

    return pResult;
}

BaseEntity* AIFacet::FindNearestCrate()
{
    EntityVector crates;
	if (EntityManager.FindEntities<MatchCrates>(crates))
	{
		BaseEntity* nearestCrate = FindNearest(crates, false);
		return nearestCrate;
	}
	return NULL;
}

BaseEntity* AIFacet::FindNearestFrigate()
{
	EntityVector merchants;
	if (EntityManager.FindEntities<MatchFrigates>(merchants))
	{
		BaseEntity* nearestFrigate = FindNearest(merchants, false);
		return nearestFrigate;
	}
	return NULL;
}

BaseEntity* AIFacet::FindNearestVillage()
{
	BaseEntity* nearestVillage = NULL;

	Player* pPlayer = GetPlayer();
    if (pPlayer)
    {
        Cargo* pCargo = Team::GetCargo(pPlayer->GetTeam());
        if (pCargo)
        {
			BuildingList prioritizedVillages;
			BuildingList villages = EntityManager.FindVillages();
			FOREACH(BuildingList, villages, itF)
			{
				BuildingFacet* pBuilding = *itF;
				
				std::vector<ResourceFacet*> villageResources;
				pBuilding->GetResources(villageResources);
				if(!villageResources.empty())
				{
					ResourceType rt = villageResources[0]->GetResourceType();
					if(pCargo->GetCount(rt) < Config.MaxCargo)
					{
						prioritizedVillages.push_back(pBuilding);
					}
				}
			}

			if(!prioritizedVillages.empty())
			{
				nearestVillage = FindNearest(prioritizedVillages, false);
			}
		}
	}

	return nearestVillage;
}

BaseEntity* AIFacet::FindNearestPrioritizedTown()
{
	BaseEntity* nearestPrioritizedTown = NULL;

    Player* pPlayer = GetPlayer();
    if (pPlayer)
    {
        Point ptDestination;
        BuildingList all_buildings = EntityManager.GetBuildings();
        EntityVector candidates;
        FOREACH(BuildingList, all_buildings, it)
        {
            BuildingFacet* pBuilding = *it;
            if (pBuilding && IsConquerableTown(pBuilding))
            {
                candidates.push_back(pBuilding->GetParent());
            }
        }
        nearestPrioritizedTown = PrioritizeTownsForCapture(candidates);
    }

	return nearestPrioritizedTown;
}

BaseEntity* AIFacet::FindNearest(const EntityVector& entities, bool fIncludeCurrentLocation) const
{
    Point ptCurrent = GetCurrentLocation();
    BaseEntity* pClosest = NULL;
    int shortest = 0;

    FOREACH_const(EntityVector, entities, it)
    {
        BaseEntity* pEntity = *it;
        Point ptCandidate = pEntity->GetHexPosition();
        int estimate = Hex::Distance(ptCurrent, ptCandidate);
        if (pClosest == NULL || estimate < shortest)
        {
            if (fIncludeCurrentLocation || (ptCurrent != ptCandidate))
            {
                pClosest = pEntity;
                shortest = estimate;
            }
        }
    }

    return pClosest;
}

BaseEntity* AIFacet::FindNearest(const BuildingList& buildings, bool fIncludeCurrentLocation) const
{
    EntityVector candidates;
    FOREACH_const(BuildingList, buildings, it)
    {
        BuildingFacet* pBuilding = *it;
        if (pBuilding)
        {
            candidates.push_back(pBuilding->GetParent());
        }
    }
    return FindNearest(candidates, fIncludeCurrentLocation);
}

Point AIFacet::GetNearestEnemyLocation(Point pt)
{
    Point ptResult = Point::Invalid;
    BaseEntity* pEnemy = FindNearestEnemy(pt);
    if (pEnemy)
    {
        ptResult = pEnemy->GetHexPosition();
    }
    return ptResult;
}

Point AIFacet::GetNearestFrigateLocation()
{
	Point ptResult = Point::Invalid;
	
	BaseEntity* pFrigate = FindNearestFrigate();
    if (pFrigate)
    {
        ptResult = pFrigate->GetHexPosition();
    }

    return ptResult;
}

BaseEntity* AIFacet::FindNearestEnemy(Point pt)
{
    BaseEntity* pResult = NULL;
    int nearest = 0;
    Player* pPlayer = this->GetPlayer();

// TODO: if a user creates a map with a town surrounded by land can we ignore that?

    if (pPlayer)
    {
        TeamId our_team = pPlayer->GetTeam();
        PlayerList players = PlayerManager.GetPlayerList();
        FOREACH(PlayerList, players, it)
        {
            Player* pOther = *it;
            if (pOther && (our_team != pOther->GetTeam()) && (!pOther->IsGhost()))
            {
                int estimate = Hex::Distance(pOther->GetHexPosition(), pt);
                if (nearest == 0.0f || estimate < nearest)
                {
                    nearest = estimate;
                    pResult = pOther->GetShip();
                }
            }
        }
    }
    return pResult;
}


BaseEntity* AIFacet::FindWeakest(const TargetList targets) const
{
    BaseEntity* result = NULL;
    int nWeakest = 0;

    FOREACH_const(TargetList, targets, it)
    {
        EntityId ent = *it;
		BaseEntity* entity = EntityManager.FindEntityById(ent);
		if (entity != NULL)
		{
			CombatFacet* pFighter = entity->GetFacet<CombatFacet>();
			if (pFighter)
			{
				if (result == NULL || pFighter->GetHealth() < nWeakest)
				{
					nWeakest = pFighter->GetHealth();
					result = entity;
				}
			}
		}
    }
    return result;
}

BaseEntity* AIFacet::FindWeakest(const EntityVector& targets) const
{
    BaseEntity* pResult = NULL;
    int nWeakest = 0;

    FOREACH_const(EntityVector, targets, it)
    {
        BaseEntity* pEntity = *it;
        if (pEntity)
        {
            CombatFacet* pFighter = pEntity->GetFacet<CombatFacet>();
            if (pFighter)
            {
                if (pResult == NULL || pFighter->GetHealth() < nWeakest)
                {
                    nWeakest = pFighter->GetHealth();
                    pResult = pEntity;
                }
            }
        }
    }
    return pResult;
}


BaseEntity* AIFacet::FindRandom(const EntityVector& entities) const
{
    BaseEntity* pResult = NULL;

    int nSize = entities.size();
    int i = 0;
    if (nSize > 0)
    {
        i = Global.Random.Next(nSize);
        pResult = entities[i];
    }

    return pResult;
}

typedef std::vector<ResourceFacet*> ResourceList;
BaseEntity* AIFacet::FindResource(const BuildingList& buildings, ResourceType eDesiredResource) const
{
    EntityVector candidates;
    FOREACH_const(BuildingList, buildings, b)
    {
        BuildingFacet* pBuilding = *b;
        if (pBuilding)
        {
            ResourceList resources;
            pBuilding->GetResources(resources);
            FOREACH(ResourceList, resources, r)
            {
                ResourceFacet* pResource = *r;
                if (pResource && (pResource->GetResourceType() == eDesiredResource))
                {
                    candidates.push_back(pBuilding->GetParent());
                }
            }
            resources.clear();
        }
    }
    return FindNearest(candidates, true);
}




bool AIFacet::NavigateTo(Point ptDestination)
{
    bool fResult = false;
    BaseEntity* pParent = GetParent();
    if (pParent && (ptDestination != Point::Invalid))
    {
        PathFindFacet* pNavigator = GetFacet<PathFindFacet>(pParent);
        if (pNavigator)
        {
            //already there?
            fResult = fResult || (ptDestination == this->GetCurrentLocation());
            //already heading there?
            fResult = fResult || (ptDestination == pNavigator->GetDestination());

            if (!fResult)
            {
                fResult = pNavigator->SetDestination( ptDestination );
            }
        }
    }
    return fResult;
}

#include "World\PortFinder.h"

bool AIFacet::IsDocked(BaseEntity* building)
{
    bool fResult = false;

    BaseEntity* pParent = GetParent();
    if (pParent)
    {
        MovementFacet* pMovement = GetFacet<MovementFacet>(pParent);
        if (pMovement)
        {
            //make sure we've arrived adjacent to the base
            if (pMovement->IsNotMoving())
            {
				PortFinder ports;
				ports.Find( building );
				if (ports.Contains( this->GetCurrentLocation() ))
				{
					fResult = true;
				}
            }
        }
    }
    return fResult;
}

bool AIFacet::InSafeHarbor()
{
    bool fResult = false;

    Player* pPlayer = this->GetPlayer();
    if (pPlayer)
    {
        BuildingList buildings = EntityManager.FindBuildings(pPlayer);
        BaseEntity* pSafeHarbor = FindNearest(buildings, true);
        if (pSafeHarbor)
        {
            fResult = IsDocked( pSafeHarbor );
        }            
    }
    return fResult;
}

bool AIFacet::IsOutmatched(EntityVector* additionalEntities)
{
    bool fResult = false;

    BaseEntity* pParent = GetParent();
    if (pParent)
    {
        CombatFacet* pMyFighter = GetFacet<CombatFacet>(pParent);
        if (pMyFighter)
        {
            TargetList hostiles = pMyFighter->GetCurrentTargets();
            std::set<EntityHandle> friendlies;

            //the enemy of my enemy is my friend
            FOREACH(TargetList, hostiles, hostile)
            {
				EntityHandle ent = *hostile;

				Player* player = ToPlayer(ent.GetEntity());
				bool ghostPlayer = false;
				if((player != NULL) && (player->IsGhost()))
				{
					ghostPlayer = true;
				}

                CombatFacet* pHostileFighter = ent.GetFacet<CombatFacet>();
                if (pHostileFighter && (!ghostPlayer))
                {
                    TargetList helpers = pHostileFighter->GetCurrentTargets();
                    FOREACH_const(TargetList, helpers, helper)
                    {
                        //std::set ignores duplicate entries
                        friendlies.insert(*helper);
                    }
                }
            }

			if(additionalEntities != NULL)
			{
				FOREACH(EntityVector, (*additionalEntities), itF)
				{
					BaseEntity* pEntity = *itF;

					Player* player = ToPlayer(pEntity);
					bool ghostPlayer = false;
					if((player != NULL) && (player->IsGhost()))
					{
						ghostPlayer = true;
					}

					CombatFacet* pEntityCombat = pEntity->GetFacet<CombatFacet>();
					if (pEntityCombat)
					{
						if(pEntityCombat->GetTeam() == GetTeam())
						{
							friendlies.insert(EntityHandle(pEntity));
						}
						else if(!ghostPlayer)
						{
							hostiles.push_back(pEntity->GetId());
						}
					}
				}
			}

            //At this point, hostiles contains "everyone I'm targeting" and
            //               friendlies contains "everyone targeting the hostiles (including me)".
            //    This assumes two teams.  Note that there may be additional hostiles (targeting our
            //    helpers) that we're currently not accounting for.

            int cHostiles = hostiles.size();
            int cFriendlies = friendlies.size();

            int cHostileHealth = 0;
            int cHostileCannons = 0;
            int cFriendlyHealth = 0;
            int cFriendlyCannons = 0;

            FOREACH(TargetList, hostiles, hostile)
            {
				EntityHandle ent = *hostile;
                CombatFacet* pHostileFighter = ent.GetFacet<CombatFacet>();
                if (pHostileFighter)
                {
                    cHostileHealth += pHostileFighter->GetHealth();
                    cHostileCannons += pHostileFighter->GetCannons();
                }
            }

            FOREACH(std::set<EntityHandle>, friendlies, friendly)
            {
                CombatFacet* pFriendlyFighter = friendly->GetFacet<CombatFacet>();
                if (pFriendlyFighter)
                {
                    cFriendlyHealth += pFriendlyFighter->GetHealth();
                    cFriendlyCannons += pFriendlyFighter->GetCannons();
                }
            }
            
            // +1 "for luck"
            fResult = (cHostileCannons * cHostileHealth) > (cFriendlyCannons * (cFriendlyHealth + 1));
        }
    }


    return fResult;
}


ResourceRanking AIFacet::RankInventory(int& cTotalResourceCount)
{
    ResourceRanking result;

    Player* pPlayer = this->GetPlayer();
    if (pPlayer)
    {
        Cargo* pCargo = Team::GetCargo(pPlayer->GetTeam());
        if (pCargo)
        {
            cTotalResourceCount = 0;
            for(int i = 1; i < ResourceType::MAX; i++)
            {
                //ignore cards
                if (i != ResourceType::Card)
                {
                    int count = pCargo->GetCount((ResourceType)i);
                    ResourceType resource = (ResourceType)i;
                    result.insert(ResourceRanking::value_type(count, resource));
                    cTotalResourceCount += count;
                }
            }
        }
    }
    return result;
}

//ResourceRanking AIFacet::RankProduction(int& cTotalWorkerCount)
//{
//    ResourceRanking result;
//
//    Player* pPlayer = this->GetPlayer();
//    if (pPlayer)
//    {
//        cTotalWorkerCount = 0;
//        for(int i = 1; i < ResourceType::MAX; i++)
//        {
//            //ignore cards
//            if (i != ResourceType::Card)
//            {
//                int count = pPlayer->GetNumWorkers((ResourceType)i);
//                ResourceType resource = (ResourceType)i;
//                result.insert(ResourceRanking::value_type(count, resource));
//                cTotalWorkerCount += count;
//            }
//        }
//    }
//    return result;
//
//}

//-----------------------------------------------------------------------------

#ifndef RETAIL_BUILD

VOID RCmdDisableAI( int argc, char* argv[] )
{
	Global.DisableAI = !Global.DisableAI;
    
	if (Global.DisableAI)
		DebugChannel.Printf("AI disabled.\n");
	else
		DebugChannel.Printf("AI enabled.\n");
}

CONSOLE("AI", RCmdDisableAI, "toggle AI enable/disable");

#endif
