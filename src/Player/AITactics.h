#pragma once
#include "Facets\ShopGood.h"


class RepairTactic : public TacticalInfo
{
public:
    RepairTactic(AIFacet* pAI, Point ptPosition, EntityHandle hTarget);

    bool IsValid();
    bool TryComplete();
};


class FetchCrateTactic : public TacticalInfo
{
public:
    inline FetchCrateTactic(AIFacet* pAI, Point ptPosition)
        : TacticalInfo(pAI, AI_FETCH_CRATE, ptPosition) {};

    bool IsValid();
    bool TryComplete();

};

class UpgradeShipTactic : public TacticalInfo
{
public:
	UpgradeShipTactic(AIFacet* pAI, Point ptPosition, Good::Type upgrade);

    bool IsValid();
    bool TryComplete();

private:
	Good m_upgrade;

};

// Experiment with not hiring workers
#if 0
class HireWorkerTactic : public TacticalInfo
{
public:
    inline HireWorkerTactic(AIFacet* pAI, Point ptPosition)
        : TacticalInfo(pAI, AI_HIRE_WORKER, ptPosition) {};

    bool IsValid();
    bool TryComplete();

};
#endif

class UpgradeTownTactic : public TacticalInfo
{
public:
    inline UpgradeTownTactic(AIFacet* pAI, Point ptPosition)
        : TacticalInfo(pAI, AI_UPGRADE_TOWN, ptPosition) {};

    bool IsValid();
    bool TryComplete();

};


class PlunderTactic : public TacticalInfo
{
public:
    inline PlunderTactic(AIFacet* pAI, Point ptPosition)
        : TacticalInfo(pAI, AI_PLUNDER_VILLAGE, ptPosition) {};

    bool IsValid();
    bool TryComplete();

};

class HarassTactic : public TacticalInfo
{
public:
	HarassTactic(AIFacet* pAI, EntityHandle hTarget, TACTIC t);

	bool IsValid();
    bool TryComplete();

private:
	EntityHandle m_hTarget;

};

class PlunderFrigateTactic : public HarassTactic
{
public:
	PlunderFrigateTactic(AIFacet* pAI, EntityHandle hTarget) 
		: HarassTactic(pAI, hTarget, AI_PLUNDER_FRIGATE) {}
};

class AssistTactic : public HarassTactic
{
public:
    AssistTactic(AIFacet* pAI, EntityHandle hTarget)
		: HarassTactic(pAI, hTarget, AI_ASSIST) {}
};

class CaptureTownTactic : public TacticalInfo
{
public:
    CaptureTownTactic(AIFacet* pAI, Point ptPosition, EntityHandle hTarget);

    bool IsValid();
    bool TryComplete();

};

class DefendTownTactic : public TacticalInfo
{
public:
    DefendTownTactic(AIFacet* pAI, Point ptPosition, EntityHandle hTarget);

    bool IsValid();
    bool TryComplete();
};

class StealInventoryTactic : public TacticalInfo
{
public:
    StealInventoryTactic(AIFacet* pAI, int nMinimum);

    bool IsValid();
    bool TryComplete();

private:
    int m_nMinimum;

};

class GhostShipTactic : public TacticalInfo
{
public:
    GhostShipTactic(AIFacet* pAI, EntityHandle hTarget);

    bool IsValid();
    bool TryComplete();
};

class WhirlpoolTactic : public TacticalInfo
{
public:
    WhirlpoolTactic(AIFacet* pAI, EntityHandle hTarget);

    bool IsValid();
    bool TryComplete();
};

class PowderKegTactic : public TacticalInfo
{
public:
    PowderKegTactic(AIFacet* pAI, Point hexTarget);

    bool IsValid();
    bool TryComplete();

private:
	Point m_HexTarget;
};
