#include "stdafx.h"
#include "Facets\BaseFacet.h"
#include "Facets\ResourceFacet.h"
#include "Facets\ShopGood.h"
#include "AICharacter.h"
#include "Facets\AIFacet.h"
#include "AITactics.h"
#include "Facets\PlayerFacet.h"
#include "Facets\BuildingFacet.h"
#include "Facets\MovementFacet.h"
#include "Facets\PathFindFacet.h"
#include "Facets\FloatingFacet.h"
#include "Facets\WhirlpoolFacet.h"
#include "Facets\BombFacet.h"
#include "Player\Player.h"
#include "World\World.h"
#include "World\Hex.h"
#include "World\Tileset.h"


//------------------------------------------------------------------------
RepairTactic::RepairTactic(AIFacet* pAI, Point ptPosition, EntityHandle hTarget)
	: TacticalInfo(pAI, AI_REPAIR, ptPosition) 
{
	m_hTarget = hTarget;
}

bool RepairTactic::IsValid()
{
    return NULL != m_pAI->GetPlayer();
}

bool RepairTactic::TryComplete()
{
	CombatFacet* combat = m_pAI->GetParent()->GetFacet<CombatFacet>();
    int nCurrentHealth = combat->GetHealth();
    int nMaxHealth = combat->GetMaxHealth();
    bool fSuspend = (nCurrentHealth == 0);
    bool fComplete = (nCurrentHealth >= nMaxHealth);
    if (!fComplete)
    {
        Patrol();
    }

    SignalSuspend(fSuspend, fComplete);    
    return (fComplete);
}

//------------------------------------------------------------------------
bool FetchCrateTactic::IsValid()
{
    bool fResult = false;

    //is there still a crate at the target location?
    //REVIEW:  this seems expensive!
    EntityVector crates;
	if (EntityManager.FindEntities<MatchCrates>(crates))
	{
		FOREACH(EntityVector, crates, it)
		{
			BaseEntity* pCrate = *it;
			if (pCrate && pCrate->GetHexPosition() == m_ptTargetHex)
			{
				fResult = true;
				break;
			}
		}
	}

    return fResult;
}

bool FetchCrateTactic::TryComplete()
{
    return (m_pAI->GetCurrentLocation() == this->m_ptTargetHex);
}


//------------------------------------------------------------------------
UpgradeShipTactic::UpgradeShipTactic(AIFacet* pAI, Point ptPosition, Good::Type upgrade)
        : TacticalInfo(pAI, AI_UPGRADE_SHIP, ptPosition)
{
    m_upgrade = upgrade;
};


bool UpgradeShipTactic::IsValid()
{
    bool fResult = false;
    Player* pPlayer = m_pAI->GetPlayer();
    if (pPlayer)
    {
        fResult = pPlayer->CanAfford( m_upgrade );
    }
    return fResult;
}

bool UpgradeShipTactic::TryComplete()
{
    bool fResult = false;
    Player* pPlayer = m_pAI->GetPlayer();
    BuildingFacet* pPlayerBase = EntityManager.FindBase(m_pAI->GetTeam());
    ShopFacet* pShop = GetFacet<ShopFacet>(pPlayerBase->GetParent());
    if (pPlayer && pPlayerBase && pShop)
    {
		PlayerFacet* pPlayerFacet = pPlayer->GetPlayerFacet();
        if ( ((pPlayerFacet != NULL) && (!pPlayerFacet->HasMoved()) ) 
			|| m_pAI->IsDocked(pPlayerBase->GetParent()) )
        {
            fResult = pPlayer->BuyLoot(pShop, m_upgrade, true);
        }
    }
    return fResult;
}


//------------------------------------------------------------------------
// Experiment with not hiring workers
#if 0
bool HireWorkerTactic::IsValid()
{
    bool fResult = false;
    Player* pPlayer = m_pAI->GetPlayer();
    if (pPlayer)
    {
        fResult = pPlayer->CanAfford(Good::TownWorker);
    }
    return fResult;
}

bool HireWorkerTactic::TryComplete()
{
    bool fResult = false;

    Player* pPlayer = m_pAI->GetPlayer();
    BaseEntity* pShopParent = Global.GetMap().GetEntity(m_ptTargetHex);
    ShopFacet* pShop = GetFacet<ShopFacet>(pShopParent);
    if (pPlayer && pShopParent && pShop)
    {
        fResult = pPlayer->BuyLoot(pShop, Good::TownWorker, true);
    }
    return fResult;
}
#endif

//------------------------------------------------------------------------
bool UpgradeTownTactic::IsValid()
{
    bool fResult = false;
    Player* pPlayer = m_pAI->GetPlayer();
    if (pPlayer)
    {
        if (pPlayer->CanAfford(Good::TownUpgrade))
		{
			BuildingFacet* building = EntityManager.FindBuilding(m_ptTargetHex);
			if (building != NULL)
			{
				fResult = building->CanUpgrade();
			}
		}
    }
    return fResult;
}

bool UpgradeTownTactic::TryComplete()
{
    bool fResult = false;

    Player* pPlayer = m_pAI->GetPlayer();
    BuildingFacet* pBuilding = EntityManager.FindBuilding(m_ptTargetHex);
    BaseEntity* pShopParent = NULL;
    ShopFacet* pShop = NULL;

    if (pBuilding)
    {
        pShopParent = pBuilding->GetParent();
        pShop = GetFacet<ShopFacet>(pShopParent);
    }
    if (pPlayer && pBuilding && pShopParent && pShop)
    {
        fResult = pPlayer->BuyLoot(pShop, Good::TownUpgrade, true);
    }
    return fResult;
}


//------------------------------------------------------------------------
bool PlunderTactic::IsValid()
{
    return m_pAI->IsVillage(EntityManager.FindBuilding(m_ptTargetHex));
}

bool PlunderTactic::TryComplete()
{
    return !m_pAI->IsVillage(EntityManager.FindBuilding(m_ptTargetHex));
}

//------------------------------------------------------------------------

HarassTactic::HarassTactic(AIFacet* pAI, EntityHandle hTarget, TACTIC t)
    : TacticalInfo(pAI, t, Point::Invalid)
{
	m_hTarget = hTarget;
    if (m_hTarget.IsValid())
    {
        BaseEntity* pEntity = m_hTarget.GetEntity();
        if (pEntity)
        {
            m_ptTargetHex = pEntity->GetHexPosition();
            m_ptStrategicHex = m_ptTargetHex;
        }
	}
}

bool HarassTactic::IsValid()
{
    bool fResult = false;
    bool fSuspend = false;

    if (m_hTarget.IsValid())
    {
        CombatFacet* pFighter = m_hTarget.GetFacet<CombatFacet>();
        if (pFighter)
        {
			fResult = (pFighter->GetTeam() != m_pAI->GetTeam());
        }
	}
    else
    {
        //it's gone!
        fResult = true;
    }

    return fResult;
}

bool HarassTactic::TryComplete()
{
    bool fComplete = false;
    bool fSuspend = false;
    if (m_hTarget.IsValid())
    {
        //use this opportunity to update the position of the enemy
        BaseEntity* pEntity = m_hTarget.GetEntity();
        if (pEntity)
        {
            m_ptTargetHex = pEntity->GetHexPosition();
            //by default, prepare to grab any crate
            m_ptStrategicHex = m_ptTargetHex;
        }
        CombatFacet* pFighter = m_hTarget.GetFacet<CombatFacet>();
        FloatingFacet* pFloater = m_hTarget.GetFacet<FloatingFacet>();
        if (pFighter && pFloater && m_pAI)
        {
            bool fDefeated = (pFighter->GetHealth() <= 0);
            if (!fDefeated)
            {
                //look out for other hostiles
                Patrol();
            }
            fComplete = (fDefeated && pFloater->IsSunk());
            fSuspend = m_pAI->ShouldRepair();
        }
    }
    SignalSuspend(fSuspend, fComplete);
    return fComplete;
}


//------------------------------------------------------------------------
CaptureTownTactic::CaptureTownTactic(AIFacet* pAI, Point ptPosition, EntityHandle hTarget)
        : TacticalInfo(pAI, AI_CAPTURE_TOWN, ptPosition)
{
	m_hTarget = hTarget;
}

bool CaptureTownTactic::IsValid()
{
    return m_pAI->IsConquerableTown(EntityManager.FindBuilding(m_ptTargetHex));
}

bool CaptureTownTactic::TryComplete()
{
    bool fComplete = false;
    bool fSuspend = false;
    BuildingFacet* pBuilding = EntityManager.FindBuilding(m_ptTargetHex);
    if (pBuilding)
    {
        fComplete = m_pAI->IsAlliedBuilding(pBuilding);
        if (!fComplete)
        {
            bool fPlundered = pBuilding->IsPlundered();
            bool fImminentThreat = Patrol();
            if (fImminentThreat)
            {
                fSuspend = !fPlundered && m_pAI->IsOutmatched();
            }
            else
            {
                fSuspend = m_pAI->ShouldRepair() && m_pAI->IsOutsideTacticalRange(m_ptTargetHex);
            }
        }
    }


    SignalSuspend(fSuspend, fComplete);
    return fComplete;
}

//------------------------------------------------------------------------
DefendTownTactic::DefendTownTactic(AIFacet* pAI, Point ptPosition, EntityHandle hTarget)
	: TacticalInfo(pAI, AI_DEFEND_TOWN, ptPosition) 
{
	m_hTarget = hTarget;
}

bool DefendTownTactic::IsValid()
{
    BuildingFacet* pTown = EntityManager.FindBuilding(m_ptTargetHex);
    if (pTown)
	{
		ASSERT( pTown->GetParent()->GetId() == m_hTarget );
		return true;
	}
	return false;
}

bool DefendTownTactic::TryComplete()
{
    bool fSuspend = false;
    bool fComplete = false;

    if (m_pAI)
    {
        BuildingFacet* pTown = EntityManager.FindBuilding(m_ptTargetHex);
        if (pTown)
        {
            fComplete = !m_pAI->IsVulnerableTown(pTown) || !m_pAI->IsEnemyNear(pTown);
            //Did the town fall before we arrived?
            fSuspend = !m_pAI->IsAlliedBuilding(pTown) && !pTown->IsPlundered() && m_pAI->IsOutsideTacticalRange(m_ptTargetHex);
            Patrol();
        }
    }
    
    SignalSuspend(fSuspend, fComplete);
    return fComplete;
}


//------------------------------------------------------------------------
StealInventoryTactic::StealInventoryTactic(AIFacet* pAI, int nMinimum)
        : TacticalInfo(pAI, AI_STEAL_INVENTORY, Point::Invalid)
{
    m_nMinimum = nMinimum;
}


bool StealInventoryTactic::IsValid()
{
    bool fResult = false;
    if (m_pAI)
    {
        Player* pPlayer = m_pAI->GetPlayer();
        if (pPlayer)
        {
			CardType playerCardType = pPlayer->GetCardType();

            fResult = ((playerCardType == CardType::StealGold) 
					|| (playerCardType == CardType::StealWood)
					|| (playerCardType == CardType::StealRum));
        }
    }
    return fResult;
}

bool StealInventoryTactic::TryComplete()
{
    bool fComplete = false;
    bool fSuspend = false;
    if (m_pAI)
    {
        Player* pPlayer = m_pAI->GetPlayer();
        if (pPlayer)
        {
            CurseCard card = pPlayer->GetCard();
            if (IsValid())
            {
                //REVIEW:  there should be a way to get this information in a single call
                TeamId victim = card.FindMost(pPlayer->GetTeam());
                int gain = card.GetExpectedReward(pPlayer);
				if ((victim != TeamId::Invalid) && gain >= m_nMinimum)
                {
        			Router.RequestUseCard(pPlayer);
                    fComplete = true;
                }
                else
                {
                    fSuspend = true;
                }
            }

        }
    }
    SignalSuspend(fSuspend, fComplete);
    return fComplete;
}

//------------------------------------------------------------------------

GhostShipTactic::GhostShipTactic(AIFacet* pAI, EntityHandle hTarget)
        : TacticalInfo(pAI, AI_USE_GHOST_SHIP, Point::Invalid)
{
	m_hTarget = hTarget;
}


bool GhostShipTactic::IsValid()
{
    bool fResult = false;
    if (m_pAI)
    {
        Player* pPlayer = m_pAI->GetPlayer();
        if (pPlayer)
        {
            fResult = (pPlayer->GetCardType() == CardType::GhostShip);
        }
    }
    return fResult;
}

bool GhostShipTactic::TryComplete()
{
    bool fComplete = false;
    bool fSuspend = false;
    if (m_pAI)
    {
		Player* pPlayer = m_pAI->GetPlayer();
        if (pPlayer && IsValid())
        {
			Point currentLocation = m_pAI->GetCurrentLocation();

			int distToTarget = -1;

			if(m_hTarget.IsValid())
			{
				BaseEntity* pEntAtPt = EntityManager.FindEntityById(m_hTarget.GetId());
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
			else
			{
				// NOTE: we should never get here but for now call complete to remove this tactic, 
				// since it does not contain adequate information to properly use the tactic.
				fComplete = true;
			}

			if(Weight::GetNearestGhostShipDist() < distToTarget
				&& distToTarget < Weight::GetFarthestGhostShipDist())
			{
				Router.RequestUseCard(pPlayer);
				fComplete = true;
			}
			else
			{
				fSuspend = true;
			}				
        }
    }
    SignalSuspend(fSuspend, fComplete);
    return fComplete;
}

//------------------------------------------------------------------------

WhirlpoolTactic::WhirlpoolTactic(AIFacet* pAI, EntityHandle hTarget)
	: TacticalInfo(pAI, AI_USE_WHIRLPOOL, Point::Invalid)
{
	m_hTarget = hTarget;
}


bool WhirlpoolTactic::IsValid()
{
    bool fResult = false;
    if (m_pAI)
    {
        Player* pPlayer = m_pAI->GetPlayer();
        if (pPlayer)
        {
            fResult = (pPlayer->GetCardType() == CardType::Whirlpool);
        }
    }
    return fResult;
}

bool WhirlpoolTactic::TryComplete()
{
    bool fComplete = false;
    if (m_pAI)
    {
		BaseEntity* pTargetEntity = EntityManager.FindEntityById(m_hTarget.GetId());
		Player* pPlayer = m_pAI->GetPlayer();

        if (pPlayer != NULL && pTargetEntity != NULL && IsValid())
        {
			PlayerFacet* pPlayerFacet = pPlayer->GetPlayerFacet();
			if(pPlayerFacet != NULL)
			{
				pPlayerFacet->SetCursorPosition( pTargetEntity->GetHexPosition() );
				Router.RequestUseCard(pPlayer);
				fComplete = true;
			}
        }
		else
		{
			fComplete = true;
		}
    }
    return fComplete;
}

//------------------------------------------------------------------------
PowderKegTactic::PowderKegTactic(AIFacet* pAI, Point hexTarget)
	: TacticalInfo(pAI, AI_USE_POWDER_KEG, Point::Invalid)
{
	m_HexTarget = hexTarget;
}

bool PowderKegTactic::IsValid()
{
	bool fResult = false;
    if (m_pAI)
    {
        Player* pPlayer = m_pAI->GetPlayer();
        if (pPlayer)
        {
            fResult = (pPlayer->GetCardType() == CardType::PowderKeg);
        }
    }
    return fResult;
}

bool PowderKegTactic::TryComplete()
{
	bool fComplete = false;
    if (m_pAI)
    {
		Player* pPlayer = m_pAI->GetPlayer();

        if (pPlayer != NULL && IsValid())
        {
			PlayerFacet* pPlayerFacet = pPlayer->GetPlayerFacet();
			if(pPlayerFacet != NULL)
			{
				pPlayerFacet->SetCursorPosition( m_HexTarget );
				Router.RequestUseCard(pPlayer);
				fComplete = true;
			}
        }
		else
		{
			fComplete = true;
		}
    }
    return fComplete;
}

//------------------------------------------------------------------------
