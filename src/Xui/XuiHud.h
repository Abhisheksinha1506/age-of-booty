#pragma once

#include "Network\Packets.h" // HudMessage::IconEnum
#include "XuiMiniStats.h"

class CombatFacet;
class ShopFacet;
class HudMessage;

#define NUM_TEAMS_SHOWN 8

//-----------------------------------------------------------------------------

extern EventSourceType<HudMessage&> HudMessages;

struct HudMessageHandler
{
public:

	HudMessageHandler()
	{
		m_self = NULL;
		Hide();
	}

	void Hide()
	{
		m_currentTime = -1; // not active
		m_ltBuilding = EntityId::Invalid;
	}

	void Enable()
	{
		Functor1<HudMessageHandler,HudMessage&> func(this,&HudMessageHandler::OnHudMessage);
		HudMessages.Request( func );
	}
	void Disable()
	{
		Functor1<HudMessageHandler,HudMessage&> func(this,&HudMessageHandler::OnHudMessage);
		HudMessages.Cancel( func );
	}

protected:

	struct HudMessageItem
	{
		HudMessage::IconEnum	Icon;
		String<128>				Text;
		TeamId					Team;
		EntityId				Building;
	};

	void __fastcall OnHudMessage( HudMessage& msg );

	void RefreshHudMessage( Player *player );

	void Display(const HudMessageItem& item);

protected:

	Player* m_self;

	float m_currentTime; // count down time
	EntityId m_ltBuilding;

	XuiStateObject	MessagePanel;
	XuiImage		MessageIcon;
	XuiStateObject	MessageText;
	XuiImage		MessageTeamIcon;

	std::vector< HudMessageItem > m_messageList;
};

//-----------------------------------------------------------------------------

class XuiHud : public CXuiSceneImpl, HudMessageHandler
{
public:
	XUI_IMPLEMENT_CLASS( XuiHud, L"XuiHud", XUI_CLASS_SCENE);

public: // Public member functions --------------------------------------------
	XuiHud();
	virtual ~XuiHud();

	static void Signal( BaseSignal &signal );
	static XuiHud* FromObject( HXUIOBJ hObj );

	HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);
	HRESULT OnDestroy();

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_DESTROY(OnDestroy)
	XUI_END_MSG_MAP()

	void InitValues();
	void InitChildren();
	void Refresh(Player* player);

	MiniStatsManager* GetMiniStats()
	{
		return &m_miniStats;
	}

	EntityId GetActiveHudMessageBuilding();

private: // Private member functions ------------------------------------------
	void InitializeMembers();
	void FindChildXuiObjects( HXUIOBJ node );

	void RefreshCargoDisplay( Player *player );
	void RefreshCombatDisplay( Player *player );
	void RefreshCurseCardDisplay( Player *player );
	void RefreshTeamScore( Player *player );
	void RefreshTimeRemaining( Player *player );
	void RefreshShopDisplay( Player *player );
	void RefreshTownControlMessage( Player *player );

private: // Private member variables ------------------------------------------

	XuiStateObject Root;

	XuiStateObject ShipUpgradeDisplay;
	XuiStateObject TownUpgradeDisplay;

	XuiStateObject PlayerNameLabel;

	//Gold HUD Items
	XuiStateObject GoldCountText1;
	XuiStateObject Gold1Up;
	XuiStateObject GoldTimer;
	XuiStateObject GoldStatus; //play animations on
	XuiStateObject GoldPilfer; //play animations on
	XuiStateObject GoldProduction;
	XuiStateObject GoldNoProduction;
	XuiStateObject GoldRing;
	XuiStateObject GoldCoins;

	//Wood HUD Items
	XuiStateObject WoodCountText1;
	XuiStateObject Wood1Up;
	XuiStateObject WoodTimer;
	XuiStateObject WoodStatus; //play animations on
	XuiStateObject WoodPilfer; //play animations on
	XuiStateObject WoodProduction;
	XuiStateObject WoodNoProduction;
	XuiStateObject WoodRing;
	XuiStateObject WoodCoins;

	//Rum HUD Items
	XuiStateObject RumCountText1;
	XuiStateObject Rum1Up;
	XuiStateObject RumTimer;
	XuiStateObject RumStatus; //play animations on
	XuiStateObject RumPilfer; //play animations on
	XuiStateObject RumProduction;
	XuiStateObject RumNoProduction;
	XuiStateObject RumRing;
	XuiStateObject RumCoins;

	XuiStateObject TownUpgradeCountText;
	XuiStateObject ShipUpgradeCountText;

	XuiStateObject CurseCardScene;
	XuiStateObject CurseCardImage;
	XuiStateObject CurseCardCountText;

	XuiStateObject CannonCountText;
	XuiStateObject ArmorCountText;

	XuiStateObject CanBuyShipUpgrade;
	XuiStateObject CanBuyTownUpgrade;
	
	XuiStateObject Pointer;
	XuiStateObject TeamGroup[NUM_TEAMS_SHOWN];
	XuiStateObject TeamScoreText[NUM_TEAMS_SHOWN];
	XuiStateObject TeamSkullImage[NUM_TEAMS_SHOWN];

	XuiStateObject TimeRemainingPanel;
	XuiStateObject TownsToWinPanel;
	XuiStateObject TownsToWinText;
	
	XuiStateObject CapturePercentOnesPlace;
	XuiStateObject CapturePercentTensPlace;
	XuiStateObject TownControlMessage;
	const WCHAR *m_lastTownControlAnimationPlayed;

	XuiStateObject TimeText;

	// Sparse 2d matrix mapping (ResourceType, count) to a vector of Xui objects
	std::map<ResourceType, std::map<int, std::vector<XuiStateObject>>> ResourceIcons;

	TeamRankList CachedRankList;

	// Static to have 1 list for all players on this box.
	// set (true) per TeamId after OneTownToWin cue is played
	// set (false) if 
	static bool m_winAlert[ TeamId::MaxNumTeams ];

	//used for keeping track of clock animations and sound effects
	enum
	{
		Normal,
		TwoMinuteWarning,
		OneMinuteWarning,
		ThirtySecondWarning,
		TenSecondWarning
	} m_clockState;

	MiniStatsManager m_miniStats;
};

//-----------------------------------------------------------------------------

class XuiTrophyText : public CXuiSceneImpl
{
public:

	XUI_IMPLEMENT_CLASS( XuiTrophyText, L"XuiTrophyText", XUI_CLASS_SCENE);

public:

	XuiTrophyText() {}
	virtual ~XuiTrophyText() {}

	HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);
	HRESULT OnDestroy();

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_DESTROY(OnDestroy)
	XUI_END_MSG_MAP()
};

