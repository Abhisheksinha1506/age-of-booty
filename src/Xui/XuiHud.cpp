//-----------------------------------------------------------------------------
// Implements the xui hookup between the game and the XuiHud screen
//
// Hud.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiHud.h"
#include "Player\Cargo.h"
#include "Facets\PlayerFacet.h"
#include "Player\PlayerManager.h"
#include "World\World.h"

//-----------------------------------------------------------------------------

// One list for everyone on the local box.
bool XuiHud::m_winAlert[ TeamId::MaxNumTeams ];

//-----------------------------------------------------------------------------
// HudMessageHandler
//-----------------------------------------------------------------------------

#include "UI\HudEvent.h"

#define MESSAGE_FULL_DURATION	4.0f
#define MESSAGE_QUICK_DURATION	2.0f

EventSourceType<HudMessage&> HudMessages;

void HudMessageHandler::Display(const HudMessageItem& item)
{
	m_currentTime = 0;

	MessageText.SetText( item.Text );

	struct FilePair
	{
		HudMessage::IconEnum Value;
		const WCHAR* Icon1;
		const WCHAR* Icon2;
	};

	static FilePair iconList[] =
	{
		{ HudMessage::CaptureTown, L"msg_town_attack.png", NULL },
		{ HudMessage::UpgradeTown, L"msg_town.png", NULL },
		{ HudMessage::UpgradeShip, L"msg_shipupgrade.png", NULL },
		{ HudMessage::CurseBomb, L"msg_bomb.png", NULL },
		{ HudMessage::CurseGhost, L"msg_ghost.png", NULL },
		{ HudMessage::CurseWhirlpool, L"msg_whirlpool.png", NULL },
		{ HudMessage::CurseGold, L"msg_goldcurse.png", NULL },
		{ HudMessage::CurseRum, L"msg_rumcurse.png", NULL },
		{ HudMessage::CurseWood, L"msg_woodcurse.png", NULL },
		{ HudMessage::FirstBlood, L"msg_town_underattack.png", L"LeftTrigger.png" },
	};

	const WCHAR* icon = NULL;
	const WCHAR* teamIcon = NULL;
	for (unsigned i=0; i<countof(iconList); ++i)
	{
		const FilePair& data = iconList[i];
		if (data.Value == item.Icon)
		{
			icon = data.Icon1;
			teamIcon = data.Icon2;
			break;
		}
	}

	if (teamIcon == NULL)
	{
		Team::TeamInfo * teamInfo = Team::GetTeamInfo( item.Team );
		teamIcon = (teamInfo != NULL) ? teamInfo->m_xuiFlagName.c_str() : NULL;
	}

	m_ltBuilding = item.Building;

	MessageIcon.ShowOptional( icon );
	MessageTeamIcon.ShowOptional( teamIcon );
}

//-----------------------------------------------------------------------------

void HudMessageHandler::RefreshHudMessage( Player* player )
{
	m_self = player;

	bool visible = false;

	bool empty = m_messageList.empty();

	if (m_currentTime >= 0)
	{
		float dt = Global.GetDT();
		m_currentTime += dt;

		float delay = empty ? MESSAGE_FULL_DURATION : MESSAGE_QUICK_DURATION;

		if (m_currentTime < delay)
		{
			visible = true;
		}
		else
		{
			Hide();
		}
	}

	if (!visible && !empty)
	{
		Audio.Instance.PlayCue( AudioCue::HudMessageSound );

		HudMessageItem& item = m_messageList.front();
		Display(item);
		visible = true;
		m_messageList.erase( m_messageList.begin() );
	}

	MessagePanel.SetVisible( visible );
}

//-----------------------------------------------------------------------------

// one or two parameters are optional depending on the format
static bool BuildString( WCHAR* original_buffer, size_t length, unsigned ids, const WCHAR* one, const WCHAR* two)
{
	const WCHAR* original_format = StringTable::Lookup( ids );
	if ((original_format != NULL) && (length > 0))
	{
		const WCHAR *substrings[10] = { L"", one, two, L"", L"", L"", L"", L"", L"", L"" };
		WCHAR* buffer = original_buffer;
		const WCHAR* format = original_format;
		int substring_index = 1;
		WCHAR *max = buffer + (length - 1);	// -1 to save room for null terminator
		while((buffer < max) && (*format))
		{
			if (*format == L'%')
			{
				format++;
				if (*format == L's')
				{
					format++;
					if ((*format >= L'0') && (*format <= L'9'))
					{
						substring_index = *format - L'0';
						format++;
					}
					ASSERT_MESSAGE( substring_index >= 1 && substring_index <= 2, "Format string index out of expected range" );
					const WCHAR *substr = substrings[substring_index];
					substring_index++;
					while ((buffer < max) && (*substr))
					{
						*buffer = *substr;
						buffer++;
						substr++;
					}
				}
				else
				{
					ERROR( "Unsupported format string '%%c'", (char)*format );
				}
			}
			else
			{
				*buffer = *format;
				buffer++;
				format++;
			}
		}
		*buffer = 0;
		
		return true;
	}
	return false;
}

static bool BuildPlayerString( WCHAR* buffer, size_t length, Player* player, unsigned ids, const WCHAR* optional)
{
	if (player != NULL)
	{
		const WCHAR* tag = player->GetGamerTag();
		return BuildString(buffer, length, ids, tag, optional);
	}
	return false;
}

//-----------------------------------------------------------------------------

void HudMessageHandler::OnHudMessage( HudMessage& msg )
{
	if (m_self == NULL)
	{
		WARNING("HudMessage failed?");
		return;
	}

	if (msg.m_teamId != TeamId::Invalid)
	{
		if (m_self->GetTeam() != msg.m_teamId)
		{
			return; // You do not see enemy messages.
		}
	}

	HudMessageItem item;
	item.Icon = msg.m_icon;
	item.Building = EntityId::Invalid;

	if (msg.m_icon == HudMessage::CaptureTown)
	{
		BaseEntity* person = EntityManager.FindEntity( msg.m_entity1 );
		if (person != NULL)
		{
			item.Team = person->GetTeam();
		}
	}
	else if (msg.m_icon == HudMessage::FirstBlood)
	{
		BaseEntity* entity = EntityManager.FindBuildingById( msg.m_entity2 );
		item.Building = entity->GetId();

		// Play cue for which ever player is shown the First Blood message
		Audio.Instance.PlayCue( AudioCue::UnderAttack );
	}

	BaseEntity* one = EntityManager.FindEntity( msg.m_entity1 );
	Player* player = ToPlayer( one );
	// Todo: player is NULL for bomb entity... translate owner?

	const WCHAR* first = L"";
	if (player != NULL)
	{
		first = player->GetGamerTag();
	}
	const WCHAR* second = StringTable::GetInvalidString();

	BaseEntity* two = EntityManager.FindEntity( msg.m_entity2 );
	if (two != NULL)
	{
		Player* play2 = ToPlayer(two);
		if (play2 != NULL)
		{
			second = play2->GetGamerTag();
		}
		else
		{
			BuildingFacet* bldg = two->GetFacet<BuildingFacet>();
			if (bldg != NULL)
			{
				second = bldg->GetName();
			}
		}
	}

	unsigned ids = msg.m_idsPlayer;

	if (player == m_self && (msg.m_idsYou != -1))
	{
		ids = msg.m_idsYou;
		first = second;
		second = StringTable::GetInvalidString();
	}

	// Skip invalid message (ex. You vs. Player hidden)
	if (ids >= 0) // invalid string? (-1)
	{
		WCHAR buffer[256];

		if (BuildString(buffer, countof(buffer), ids, first, second))
		{
			item.Text = buffer;
			m_messageList.push_back( item );
		}
	}
}

//-----------------------------------------------------------------------------
// XuiHud
//-----------------------------------------------------------------------------

void XuiHud::InitValues()
{
	Root = NULL;
	PlayerNameLabel = NULL;

	GoldCountText1 = NULL;
	Gold1Up = NULL;
	GoldTimer = NULL;
	GoldStatus = NULL; //play animations on
	GoldPilfer = NULL; //play animations on
	GoldProduction = NULL;
	GoldNoProduction = NULL;
	GoldRing = NULL;
	GoldCoins = NULL;

	WoodCountText1 = NULL;
	Wood1Up = NULL;
	WoodTimer = NULL;
	WoodStatus = NULL; //play animations on
	WoodPilfer = NULL; //play animations on
	WoodProduction = NULL;
	WoodNoProduction = NULL;
	WoodRing = NULL;
	WoodCoins = NULL;

	RumCountText1 = NULL;
	Rum1Up = NULL;
	RumTimer = NULL;
	RumStatus = NULL; //play animations on
	RumPilfer = NULL; //play animations on
	RumProduction = NULL;
	RumNoProduction = NULL;
	RumRing = NULL;
	RumCoins = NULL;

	TownUpgradeCountText = NULL;
	ShipUpgradeCountText = NULL;

	CurseCardScene = NULL;
	CurseCardImage = NULL;
	CurseCardCountText = NULL;

	TeamScoreText[0] = NULL;
	TeamScoreText[1] = NULL;
	TeamSkullImage[0] = NULL;
	TeamSkullImage[1] = NULL;

	TimeRemainingPanel = NULL;
	TownsToWinPanel = NULL;
	TownsToWinText = NULL;

	TimeText = NULL;

	CannonCountText = NULL;
	ArmorCountText = NULL;
	ResourceIcons.clear();

	for (unsigned i=0; i<countof(m_winAlert); ++i)
	{
		m_winAlert[i] = false;;
	}
}

//-----------------------------------------------------------------------------

void XuiHud::InitChildren()
{
	XuiClass::ItemRef items[] = 
	{
		{ &TownUpgradeDisplay, "TownUpgradeDisplay" },
		{ &ShipUpgradeDisplay, "ShipUpgradeDisplay" },
		{ &CanBuyShipUpgrade, "CanBuyShipUpgrade" },
		{ &CanBuyTownUpgrade, "CanBuyTownUpgrade" },
		{ &RumCountText1, "RumCountText1" },
		{ &GoldCountText1, "GoldCountText1" },
		{ &WoodCountText1, "WoodCountText1" },
		{ &CurseCardScene, "CurseCardScene" },
		{ &CurseCardImage, "CurseCardImage" },
		{ &CurseCardCountText, "CurseCardCountText" },
		{ &TimeRemainingPanel, "TimeRemainingPanel" },
		{ &TownsToWinText, "TownsToWinText" },
		{ &TownsToWinPanel, "TownsToWinPanel" },
		{ &CapturePercentOnesPlace, "CapturePercentOnesPlace" },
		{ &CapturePercentTensPlace, "CapturePercentTensPlace" },
		{ &TownControlMessage, "TownControlMessage" },
		{ &TimeText, "TimeText" },
		{ &Pointer, "Pointer" },
		{ &MessagePanel, "HudMessage" },
		{ &MessageIcon, "MessageIcon" },
		{ &MessageText, "MessageText" },
		{ &MessageTeamIcon, "TeamIcon" },

		//Gold
		{ &GoldCountText1,  "GoldCountText1"	},
		{ &Gold1Up,			"Gold_1up"			},
		{ &GoldTimer,		"Gold_Timer"		},
		{ &GoldStatus,		"GoldStatus"		}, //play animations on
		{ &GoldPilfer,		"Gold_Pilfer"		}, //play animations on
		{ &GoldProduction,	"GoldProduction"	},
		{ &GoldNoProduction,"GoldNoProduction"	},
		{ &GoldRing,		"GoldRing"			},
		{ &GoldCoins,		"Coins_Gold"		},

		//Wood
		{ &WoodCountText1,  "WoodCountText1"	},
		{ &Wood1Up,			"Wood_1up"			},
		{ &WoodTimer,		"Wood_Timer"		},
		{ &WoodStatus,		"WoodStatus"		}, //play animations on
		{ &WoodPilfer,		"Wood_Pilfer"		}, //play animations on
		{ &WoodProduction,	"WoodProduction"	},
		{ &WoodNoProduction,"WoodNoProduction"	},
		{ &WoodRing,		"WoodRing"			},
		{ &WoodCoins,		"Coins_Wood"		},

		//Rum
		{ &RumCountText1,  "RumCountText1"	},
		{ &Rum1Up,			"Rum_1up"			},
		{ &RumTimer,		"Rum_Timer"		},
		{ &RumStatus,		"RumStatus"		}, //play animations on
		{ &RumPilfer,		"Rum_Pilfer"	}, //play animations on
		{ &RumProduction,	"RumProduction"	},
		{ &RumNoProduction,"RumNoProduction"	},
		{ &RumRing,		"RumRing"			},
		{ &RumCoins,		"Coins_Rum"		},
	};
	Xui.FindChildren( Root, items, countof(items) );

	m_lastTownControlAnimationPlayed = NULL;
	MessagePanel.SetVisible( false ); // initial state
	m_clockState = Normal;
	if( Game.Settings.TimeLimit == 1 )
	{
		m_clockState = TwoMinuteWarning;
	}

	FindChildXuiObjects( Root );


	// need to set the ranges on the properties for the rotating objects so that they animate correctly
	GoldTimer.SetRange( 0, 100 );
	WoodTimer.SetRange( 0, 100 );
	RumTimer.SetRange( 0, 100 );
}

//-----------------------------------------------------------------------------

void XuiHud::FindChildXuiObjects( HXUIOBJ node )
{
	HRESULT hr;
	HXUIOBJ child = NULL;
	XuiElementGetFirstChild( node, &child );
	while( child != NULL )
	{
		LPCWSTR wide_name;
		hr = XuiElementGetId( child, &wide_name );
		if( SUCCEEDED(hr) )
		{
			char name[256];
			wcstombs( name, wide_name, countof(name) );

			if (wide_name[0] == L'I') // Icon?
			{
				const int strlen_Icon = 4;
				const int strlen_Gold = 4;
				const int strlen_Rum = 3;
				const int strlen_Wood = 4;

				// Special name format = "IconType2_Category"
				if( strncmp( name, "Icon", strlen_Icon ) == 0 )
				{
					char *parse = name + strlen_Icon;
					// name starts with "Icon"
					ResourceType res = ResourceType::None;
					if( strncmp( parse, "Gold", strlen_Gold ) == 0 )
					{
						res = ResourceType::Gold;
						parse += strlen_Gold;
					}
					else if( strncmp( parse, "Rum", strlen_Rum ) == 0 )
					{
						res = ResourceType::Rum;
						parse += strlen_Rum;
					}
					else if( strncmp( parse, "Wood", strlen_Wood ) == 0 )
					{
						res = ResourceType::Wood;
						parse += strlen_Wood;
					}
					if( res != ResourceType::None )
					{
						int count = atoi( parse );
						ResourceIcons[res][count].push_back( child );
					}
				}
			}
			else
			{
				const int strlen_Team = 4;
				const int strlen_ScoreText = 9;
				const int strlen_Skull = 5;
				const int strlen_Group = 5;

				if( strncmp( name, "Team", strlen_Team ) == 0 )
				{
					//TeamGroup# == The group that contains both team elements ( turn on/off depending on # of teams )
					//TeamScoreText# == The number which displays the teams scores
					//TeamSkull# == The teams image
					char *parse = name + strlen_Team;
					if( strncmp( parse, "ScoreText", strlen_ScoreText ) == 0 )
					{
						parse += strlen_ScoreText;
						int index = atoi(parse);
						ASSERT( index >= 0 && index < NUM_TEAMS_SHOWN );
						TeamScoreText[index] = child;
					}
					else if( strncmp( parse, "Skull", strlen_Skull ) == 0 )
					{
						parse += strlen_Skull;
						int index = atoi(parse);
						ASSERT( index >= 0 && index < NUM_TEAMS_SHOWN );
						TeamSkullImage[index] = child;
					}
					else if( strncmp( parse, "Group", strlen_Group ) == 0 )
					{
						parse += strlen_Group;
						int index = atoi(parse);
						ASSERT( index >= 0 && index < NUM_TEAMS_SHOWN );
						TeamGroup[index] = child;
					}
				}
			}
		}

		// Recursively look at all objects under the passed in node
		FindChildXuiObjects( child );

		XuiElementGetNext( child, &child );
	}
}

//-----------------------------------------------------------------------------

void XuiHud::Refresh(Player* player)
{
	ASSERT(player != NULL && player->IsActive());
	{
		RefreshCargoDisplay( player );
		RefreshCombatDisplay( player );
		RefreshCurseCardDisplay( player );
		RefreshTeamScore( player );
		RefreshTimeRemaining( player );
		RefreshShopDisplay( player );
		RefreshTownControlMessage( player );
		RefreshHudMessage( player );

		m_miniStats.RefreshDisplay( player, NULL );
	}
}

//-----------------------------------------------------------------------------

EntityId XuiHud::GetActiveHudMessageBuilding()
{
	EntityId building = EntityId::Invalid;

	if( m_currentTime > 0 )
	{
		building = m_ltBuilding;
	}

	return building;
}

//-----------------------------------------------------------------------------

void XuiHud::RefreshShopDisplay(Player* player)
{
	PlayerFacet* playerFacet = player->GetShip()->GetFacet<PlayerFacet>();
	ShopFacet *shopFacet = playerFacet->GetCurrentShop();
	bool ship = false;
	bool town = false;
	if( shopFacet != NULL )
	{
		XuiStateObject currentShop;

		const char* sname = shopFacet->GetXuiSceneName();
		if (stricmp(sname,"TownUpgrade.xur") == 0)
		{
			town = true;
			currentShop = TownUpgradeDisplay;
		}
		else if (stricmp(sname,"ShipUpgrade.xur") == 0)
		{
			ship = true;
			currentShop = ShipUpgradeDisplay;
		}

		if (currentShop.IsValid())
		{
			bool new_shop = false;
			ShopObjects& shop = player->GetShopObjects();
			if (currentShop != shop.ShopObject)
			{
				shop.ShopObject = currentShop;
				shop.FindChildXuiObjects( shop.ShopObject );
				new_shop = true;
			}

			Point cursor = playerFacet->GetCursorHexPosition();
			Vector4 ent_pos = World.Map.WorldPosFromTile( cursor );
#ifndef NDEBUG
DisableFPUExceptions();
#endif
			Vector2 screenPos = playerFacet->GetCamera()->ProjectToViewport( ent_pos );
#ifndef NDEBUG
EnableFPUExceptions();
#endif

			// Move shop to correct position
			Vector3 pivot;
			if( SUCCEEDED(XuiElementGetPivot( currentShop, &pivot )))
			{
				Vector2 pos = Xui.ScreenToXui( Vector2(screenPos.x, screenPos.y ) );
				XuiElementSetPosition( currentShop, &Vector3(pos.x - pivot.x, pos.y - pivot.y, 0) );
			}

			// Update the shop buttons with new state
			ShopState player_state = playerFacet->GetCurrentShopState();
			int numUpgrades = 0;

			bool can_buy_something = false;
			bool can_afford_something = false;
			TeamId team = player->GetTeam();
			Cargo *cargo = Team::GetCargo(team);

			for( int i = 0; i < NUM_SHOP_GOODS; i++ )
			{
				ShopState::GoodState& playerGood = player_state.Good[i];
				ShopItem& shopItem = shop.ShopItems[i];
				numUpgrades += playerGood.NumOwned;

				if (cargo != NULL)
				{
					Good good = shopFacet->GetGood(i);
					if (good.GetType() != Good::None)
					{
						can_afford_something |= cargo->CanAfford(good.GetCost());
					}
				}
				can_buy_something |= playerGood.CanBuy;

				if( new_shop )
				{
					// If shop is being set up for the first time, set animation to On or Off
					Xui.PlayAnimation( shopItem.ItemButton, playerGood.CanBuy ? L"On" : L"Off" );
				}
				else if( playerGood.CanBuy != shop.State.Good[i].CanBuy )
				{
					// If shop was already up, play OnToOff or OffToOn transition
					Xui.PlayAnimation( shopItem.ItemButton, playerGood.CanBuy ? L"OffToOn" : L"OnToOff" );
				}
				
				for( int j = 0; j < (int)shopItem.ItemCount.size(); j++ )
				{
					bool player_on = (playerGood.NumOwned >= j);
					bool shop_on = (shop.State.Good[i].NumOwned >= j);
					if( new_shop )
					{
						Xui.PlayAnimation( shopItem.ItemCount[j], player_on ? L"On" : L"Off" );
					}
					else if( player_on != shop_on )
					{
						Xui.PlayAnimation( shopItem.ItemCount[j], player_on ? L"OffToOn" : L"OnToOff" );
					}
				}
			}

			// Set shop display text
			if (shop.m_canUpgradeDisplay != NULL)
			{
				shop.State = player_state;
				int maxUpgrade = 0;
				if( town )
				{	
					maxUpgrade = Game.Settings.MaxTownUpgrades;
				}
				else if ( ship )
				{
					maxUpgrade = Game.Settings.MaxShipUpgrades;
				}

				int tab_index = 0;
				if (numUpgrades >= maxUpgrade)
				{
					tab_index = 4;
				}
				else if (can_buy_something)
				{
					tab_index = 1;
				}
				else if (can_afford_something == false)
				{
					tab_index = 2;
				}
				else // can afford, but not in port
				{
					tab_index = 3;
				}
				ASSERT( tab_index >= 1 && tab_index <= 4 );
				HRESULT hr = XuiTabSceneGoto(shop.m_canUpgradeDisplay, tab_index - 1, false);
				ASSERT(hr == 0);
			}
		}
	}
	ShipUpgradeDisplay.SetVisible( ship );
	TownUpgradeDisplay.SetVisible( town );
}

//-----------------------------------------------------------------------------

void XuiHud::RefreshTownControlMessage( Player *player )
{
	BaseEntity *town_capturing = player->GetTownCapturing();
	if (town_capturing == NULL)
	{
		TownControlMessage.SetVisible( false );
	}
	else
	{
		BuildingFacet *building = town_capturing->GetFacet<BuildingFacet>();
		if (building != NULL)
		{
			TownControlMessage.SetVisible( true );
			const WCHAR *desired_anim = NULL;
			desired_anim = building->IsCaptureContested() ? L"Contested" : L"Capturing";
			if (m_lastTownControlAnimationPlayed != desired_anim)
			{
				Xui.PlayAnimation( TownControlMessage, desired_anim );
				m_lastTownControlAnimationPlayed = desired_anim;
			}
			int capture_percent = Math::Clamp((int)(building->GetCapturePercent() * 100.0f), 0, 99);
			WCHAR number[4] = L"";
			swprintf_s(number, L"%d", capture_percent % 10);
			CapturePercentOnesPlace.SetText(number);
			if (capture_percent >= 10)
			{
				swprintf_s(number, L"%d", capture_percent / 10);
				CapturePercentTensPlace.SetText(number);
			}
			else
			{
				CapturePercentTensPlace.SetText(L"");
			}
		}
		else
		{
			ERROR( "Why is there no building facet here?" );
			TownControlMessage.SetVisible( false );
		}
	}
}

//-----------------------------------------------------------------------------

static void SetProduction( XuiStateObject &timer, XuiStateObject &productionIcon, XuiStateObject &noProductionIcon, bool inProduction, float progress )
{
	const int progressMultiplier = 100;
	timer.SetVisible( inProduction );
	if( inProduction )
	{
		int val = (int)(progress * progressMultiplier);
		timer.SetValue( val );
	}
	productionIcon.SetVisible( inProduction );
	noProductionIcon.SetVisible( !inProduction );
}

void XuiHud::RefreshCargoDisplay( Player *player )
{
	// Update resource counts
	Cargo *cargo = Team::GetCargo( player->GetTeam() );
	int numGold = cargo->GetCount( ResourceType::Gold );
	int numWood = cargo->GetCount( ResourceType::Wood );
	int numRum = cargo->GetCount( ResourceType::Rum );

	//set the resource amount portion of the cargo hud
	GoldCountText1.SetText( numGold );
	WoodCountText1.SetText( numWood );
	RumCountText1.SetText( numRum );
	
	//progress meters:
	TeamCargo *teamCargo = Team::GetTeamCargo( player->GetTeam() );
	if( teamCargo )
	{
		ResourceValues<float> progress = teamCargo->GetProductionProgress();
		//these values are from 0.0f to 1.0f
		float goldProgress = progress.Get(ResourceType::Gold);
		float rumProgress = progress.Get(ResourceType::Rum);
		float woodProgress = progress.Get(ResourceType::Wood);
		
		SetProduction( GoldTimer, GoldProduction, GoldNoProduction, teamCargo->IsInProduction( ResourceType::Gold ), goldProgress );
		SetProduction( WoodTimer, WoodProduction, WoodNoProduction, teamCargo->IsInProduction( ResourceType::Wood ), woodProgress );
		SetProduction( RumTimer, RumProduction, RumNoProduction, teamCargo->IsInProduction( ResourceType::Rum ), rumProgress );

		Xui.UpdateAnimation( GoldCoins, numGold >= Config.MaxCargo ? L"MaxResources" : L"Normal", true );
		Xui.UpdateAnimation( WoodCoins, numWood >= Config.MaxCargo ? L"MaxResources" : L"Normal", true );
		Xui.UpdateAnimation( RumCoins,  numRum  >= Config.MaxCargo ? L"MaxResources" : L"Normal", true );
	}
	else
	{
		ERROR("Invalid team cargo?\n");
	}


	// Update cost panel highlight bars
	bool canAffordShipUpgrade = player->CanAfford( Good::ShipArmor );
	bool canUseShipUpgrade = false; //is someone on your team able to use this upgrade?
	if( canAffordShipUpgrade )
	{
		PlayerList players = PlayerManager.GetPlayerList();
		for( unsigned i=0; i<players.size(); ++i )
		{
			Player *otherPlayer = players[i];
			if( (otherPlayer->GetTeam() == player->GetTeam()) && (otherPlayer->GetNumUpgrades() < Game.Settings.MaxShipUpgrades) )
			{
				canUseShipUpgrade = true;
				break;
			}
		}
	}

	//can the player afford and can someone on the team use the town upgrade?
	bool canAffordTownUpgrade = player->CanAfford( Good::TownUpgrade );
	bool canUseTownUpgrade = false; //can one of the buildings you own use this upgrade?
	if( canAffordTownUpgrade )
	{
		canUseTownUpgrade = player->CanUpgrade( Good::TownUpgrade );
	}

	//play the little "can use upgrade" flashy animation.
	CanBuyShipUpgrade.SetState( canAffordShipUpgrade && canUseShipUpgrade );
	CanBuyTownUpgrade.SetState( canAffordTownUpgrade && canUseTownUpgrade );

	
#if 0
	//This is for setting the number of available upgrades, which is in the spec but
	//missing from the HUD layout?
	int numShipUpgrades = 0;
	int numTownUpgrades = 0;
	if( canAffordShipUpgrade || canAffordTownUpgrade )
	{
		numShipUpgrades = MAX_SHIP_UPGRADES;
		numTownUpgrades = MAX_TOWN_UPGRADES;
		Cargo *playerCargo = Team::GetCargo( player->GetTeam() );
		Cargo shipUpgradeCost = Good::CostOf( Good::ShipArmor );
		Cargo townUpgradeCost = Good::CostOf( Good::TownUpgrade );
		for(int res =0; res < ResourceType::MAX; res++ )
		{
			ResourceType resource = (ResourceType)res;
			int playerCargoCount = playerCargo->GetCount(resource);

			int shipResCost = shipUpgradeCost.GetCount(resource);
			int shipAffordCount = (shipResCost==0) ? numShipUpgrades : playerCargoCount / shipResCost;
			numShipUpgrades = Math::Min<int>(numShipUpgrades, shipAffordCount);

			int townResCost = townUpgradeCost.GetCount(resource);
			int townAffordCount = (townResCost==0) ? numTownUpgrades : playerCargoCount / townResCost;
			numTownUpgrades = Math::Min<int>(numTownUpgrades, townAffordCount);
		}
	}

	hud.TownUpgradeCountText.SetText( numTownUpgrades );
	hud.ShipUpgradeCountText.SetText( numShipUpgrades );
#endif

	// Update the cost panel icons
	std::map<ResourceType, std::map<int, std::vector<XuiStateObject>>>::iterator it;
	for( it = ResourceIcons.begin(); it != ResourceIcons.end(); it++ )
	{
		std::map<int, std::vector<XuiStateObject>>::iterator it2;
		for( it2 = it->second.begin(); it2 != it->second.end(); it2++ )
		{
			float opacity = (cargo->GetCount( it->first ) >= it2->first) ? 1.0f : 0.0f;
			for( int i = 0; i < (int)it2->second.size(); i++ )
			{
				XuiElementSetOpacity( it2->second[i], opacity );
			}
		}
	}
}

//-----------------------------------------------------------------------------

void XuiHud::RefreshCombatDisplay( Player *player )
{
	ASSERT( player != NULL );
	CombatFacet *combat = player->GetCombatFacet();
	if( combat != NULL )
	{
		CannonCountText.SetText( combat->GetCannons() );
		ArmorCountText.SetText( combat->GetHealth() );
		XuiTextElementSetText( PlayerNameLabel, player->GetGamerTag() );
	}
}

//-----------------------------------------------------------------------------

void XuiHud::RefreshCurseCardDisplay( Player *player )
{
    CurseCard card = player->GetCard();
	CurseCardScene.SetState( card.Type != CardType::None );

	if( card.Type != CardType::None )
	{
		int num_to_steal = card.GetExpectedReward( player );

		WCHAR num_string[64];
		const WCHAR* prefix = (num_to_steal >= 0) ? StringTable::Lookup(IDS_PLUS_SYMBOL) : L"";
		swprintf_s( num_string, L"%s%d", prefix, num_to_steal );
		CurseCardCountText.SetText( num_string );

		switch( card.Type )
		{
		case CardType::StealGold:
			XuiImageElementSetImagePath( CurseCardImage, L"card_gold.png" );
			break;
		case CardType::StealRum:
			XuiImageElementSetImagePath( CurseCardImage, L"card_rum.png" );
			break;
		case CardType::StealWood:
			XuiImageElementSetImagePath( CurseCardImage, L"card_wood.png" );
			break;
		case CardType::PowderKeg:
			XuiImageElementSetImagePath( CurseCardImage, L"card_bomb.png" );
			CurseCardCountText.SetText( L"" );
			break;
		case CardType::GhostShip:
			XuiImageElementSetImagePath( CurseCardImage, L"card_ghost.png" );
			CurseCardCountText.SetText( L"" );
			break;
		case CardType::Whirlpool:
			XuiImageElementSetImagePath( CurseCardImage, L"card_whirlpool.png" );
			CurseCardCountText.SetText( L"" );
			break;
		}
	}
}

//-----------------------------------------------------------------------------

static int GetRank( const TeamId &teamId, const TeamRankList &rankList )
{
	for( unsigned i=0; i<rankList.size(); ++i )
	{
		TeamRank rank = rankList[i];
		if( rank.m_teamId == teamId )
		{
			return rank.m_rank;
		}
	}

	return -1;
}

//-----------------------------------------------------------------------------

// Set (TRUE) to use console to debug score panel transitions.
#define TEST_HARNESS defined(DEBUG_BUILD)

#if TEST_HARNESS

#if !defined(RETAIL_BUILD)
static TeamRankList s_debugRanks;
#endif

#include "Util\DebugChannel.h"

VOID RCmdSetRanks( int argc, char* argv[] )
{
	s_debugRanks.clear();

	if (argc < 1)
	{
		DebugChannel.Printf("Debug ranks cleared.\n");
		return;
	}

	DebugChannel.Printf("Set %d rank/score pairs.\n", argc-1);

	// Format = "A1 B2 C3" = series of rank/score pairs
	for (int i=1; i<argc; ++i)
	{
		const char* arg = argv[i];

		// Item Format = "A12" = (letter + number)
		char ch = toupper(arg[0]);
		// 'A' = Rank #1
		int rank = 1; // default
		if (ch >= 'A' && ch <= 'H')
		{
			rank = (1+ch-'A');
		}
		else
		{
			DebugChannel.Printf("Invalid rank/score (%s)... should be A-H followed by score.", arg);
		}

		// '1' = Number of towns owned
		int score = atoi( arg+1 );

		int teamIndex = i-1;
		if (unsigned(teamIndex) >= 8)
		{
			DebugChannel.Printf("ERROR: More than 8 teams?");
			break;
		}

		TeamRank r;
		r.m_rank = rank;
		r.m_score = score;
		r.m_teamId = TeamId::FromInt( teamIndex );

		s_debugRanks.push_back( r );
	}

	// ASSUME: GetTeamRanks() returns rank values sorted low to high
	bool sort = true;
	while (sort)
	{
		sort = false;
		for (unsigned i=1; i<s_debugRanks.size(); ++i)
		{
			TeamRank a = s_debugRanks[i-1];
			TeamRank b = s_debugRanks[i+0];
			if (a.m_rank > b.m_rank)
			{
				// Swap
				s_debugRanks[i-1] = b;
				s_debugRanks[i+0] = a;
				sort = true;
				break;
			}
		}
	}
}

CONSOLE("Ranks", RCmdSetRanks, "set ranks for score panel");

#endif

//-----------------------------------------------------------------------------

void XuiHud::RefreshTeamScore( Player *player )
{
	//get all the teams in ranked order, position 0 being first place to position n which is n+1th place
	TeamRankList ranks;
	Game.GetTeamRanks(ranks);	

#if TEST_HARNESS
	if (!s_debugRanks.empty())
	{
		ranks = s_debugRanks;
	}
#endif

	int townsToWin = Game.Settings.TownPoints;

	bool newAlert = false;
	bool gamePoint = false;
	for (unsigned i=0; i<ranks.size(); ++i)
	{
		const TeamRank& rank = ranks[i];
		int index = rank.m_teamId.Id;
		ASSERT( unsigned(index) < countof(m_winAlert) );
		bool play = (rank.m_score == townsToWin-1);
		gamePoint |= play;
		if (m_winAlert[ index ] != play)
		{
			newAlert |= play;
			m_winAlert[ index ] = play;
		}
		Xui.UpdateAnimation( TeamGroup[i], L"WarningFlash", play );	
	}

	// Don't play "One Town To Win!" cue if the game is to one
	if (newAlert && (townsToWin > 1))
	{
		Audio.Instance.PlayInteractiveCue( AudioCue::OneTownToWin );
	}
	Xui.UpdateAnimation( TownsToWinPanel, L"WarningFlash", gamePoint );

	bool modified = false;
	unsigned numTeams = ranks.size();
	for( unsigned i=0; i<NUM_TEAMS_SHOWN; ++i )
	{
		//if it's an active team
		if( i < numTeams )
		{
			TeamRank &rank = ranks[i];
			if( CachedRankList.size() == numTeams )
			{
				if( rank == CachedRankList[i] )
				{
					continue;
				}
			}

			modified = true;

			TeamGroup[i].SetVisible(true);
			TeamScoreText[i].SetText( rank.m_score );

			TownsToWinText.SetText( townsToWin );

			//the only time we have to worry about ensuring players are ordered incorrectly
			//is if the person below us is in a tie, and we have a lower team Id
			if( i < numTeams-1 && !CachedRankList.empty() )
			{
				TeamRank &belowRank = ranks[i+1]; //the guy below us on the list
				TeamId belowTeamId = belowRank.m_teamId;
				int belowTeamRank = belowRank.m_rank;
				if( rank.m_rank == belowRank.m_rank && 
					rank.m_teamId < belowTeamId ) //we are in a tie and we have a lower teamId
				{
					int lastBelowTeamRank = GetRank( belowTeamId, CachedRankList );
					if( lastBelowTeamRank == belowTeamRank ) //if they were here last time they should be above us.
					{
						TeamRank tempRank = ranks[i];
						ranks[i] = belowRank;
						belowRank = tempRank; //swap!
					}
				}
			}

			Team::TeamInfo *info = Team::GetTeamInfo( rank.m_teamId );
			if( info )
			{
				const WCHAR* teamImagePath = info->m_hudScoreTexture.c_str();
				XuiImageElementSetImagePath( TeamSkullImage[i], teamImagePath );
			}

			if( player != NULL )
			{
				if( player->GetTeam() == rank.m_teamId )
				{
					float width,height = 0.0f;
					XuiElementGetBounds( Pointer, &width, &height );
					D3DXVECTOR3 oldPosition;
					D3DXVECTOR3 newPosition;
					XuiElementGetPosition( TeamGroup[0], &newPosition );
					XuiElementGetPosition( Pointer, &oldPosition );
					newPosition.x = oldPosition.x;
					newPosition.y += i * height;
					XuiElementSetPosition( Pointer, &newPosition );
				}
			}
		}
		else
		{
			TeamGroup[i].SetVisible(false);
		}
	}

	if( modified )
	{
		CachedRankList = ranks;
	}
}

//-----------------------------------------------------------------------------

void XuiHud::RefreshTimeRemaining( Player *player )
{
	if( Game.Settings.TimeLimit <= 0 )
	{
		TimeRemainingPanel.SetVisible( false );
	}
	else if (!Game.IsOver())	// Stop updating the time remaining if the game is over
	{
		TimeRemainingPanel.SetVisible( true );

		int seconds_left = Game.Settings.TimeLimit * 60 - (int)Math::Floor(Global.GetElapsedGameTime());
		seconds_left = Math::Max( 0, seconds_left );
		char time[64];
		int min = seconds_left / 60;
		int sec = seconds_left % 60;
		if( min > 0 )
		{
			sprintf( time, "%d:%02d", min, sec );
		}
		else
		{
			sprintf( time, ":%02d", sec );
		}

		TimeText.SetText( time );

		String<255> anim;
		bool animate = false;
		AudioCue::Id cue = AudioCue::Invalid;
		int startTime = Game.Settings.TimeLimit;

		switch( m_clockState )
		{
		case Normal:
			{
				if( seconds_left <= 120 )
				{
					m_clockState = TwoMinuteWarning;
					animate = true;
					anim.Set( "2minWarning" );
					if( startTime > 2 )
					{
						cue = AudioCue::TwoMinuteWarning;
					}
				}
				break;
			}
		case TwoMinuteWarning:
			{
				if( seconds_left <= 60 )
				{
					m_clockState = OneMinuteWarning;
					animate = true;
					anim.Set( "WarningPulse" );
					if( startTime > 1 )
					{
						cue = AudioCue::OneMinuteWarning;
					}
				}
				break;
			}
		case OneMinuteWarning:
			{
				if( seconds_left <= 30 )
				{
					m_clockState = ThirtySecondWarning;
					animate = true;
					anim.Set( "WarningPulse" );
					cue = AudioCue::ThirtySecondWarning;
				}
				break;
			}
		case ThirtySecondWarning:
			{
				if( seconds_left <= 10 )
				{
					m_clockState = TenSecondWarning;
					animate = true;
					anim.Set("TenSeconds" );
					cue = AudioCue::TenSecondWarning;
				}
				break;
			}
		}

		if( animate )
		{
			if( anim.Length() > 0 )
			{
				if( !Xui.IsAnimationPlaying( TimeRemainingPanel, anim ) )
				{
					Xui.PlayAnimation( TimeRemainingPanel, anim );
					Audio.Instance.PlayInteractiveCue( cue );
				}
			}
			else
			{
				ERROR("Invalid animation.\n");
			}
		}
	}
}

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------
XuiHud::XuiHud()
{
	InitializeMembers();
}


XuiHud::~XuiHud()
{
	// d'tor doesn't have anything to do
}

//-----------------------------------------------------------------------------

XuiHud* XuiHud::FromObject(HXUIOBJ hObj)
{
	void *ptr = NULL;
	XuiElementGetUserData(hObj, &ptr);
	return (XuiHud*)ptr;
}

//-----------------------------------------------------------------------------

void XuiHud::Signal( BaseSignal &signal )
{
	if( signal.GetClassId() == Signal::CargoChanged::StaticClassId() )
	{
		Signal::CargoChanged &sig = (Signal::CargoChanged&)signal;
		PlayerList players = PlayerManager.FindPlayers( sig.Team );
		for( unsigned i=0; i<players.size(); ++i )
		{
			Player *player = players[i];
			Cargo *cargo = Team::GetCargo( sig.Team );
			if( player->IsLocal() && player->IsHuman() )
			{				
				XuiHud *hud = player->GetHudInstance();
				if( hud )
				{
					if( sig.GoldChange > 0 )
					{
						Xui.UpdateAnimation( hud->Gold1Up, L"oneup", true );
					}
					else if( sig.GoldChange < 0 )
					{
						Xui.UpdateAnimation( hud->GoldStatus, L"one_down", true );
					}
					if( sig.WoodChange > 0 )
					{
						Xui.UpdateAnimation( hud->Wood1Up, L"oneup", true );						
					}
					else if( sig.WoodChange < 0 )
					{
						Xui.UpdateAnimation( hud->WoodStatus, L"one_down", true );
					}
					if( sig.RumChange > 0 )
					{
						Xui.UpdateAnimation( hud->Rum1Up, L"oneup", true );
					}
					else if( sig.RumChange < 0 )
					{
						Xui.UpdateAnimation( hud->RumStatus, L"one_down", true );
					}
				}
			}
		}
	}
	else if( signal.GetClassId() == Signal::CargoStolen::StaticClassId())
	{
		Signal::CargoStolen &sig = (Signal::CargoStolen&)signal;
		PlayerList local_players = PlayerManager.GetLocalPlayers();
		FOREACH( PlayerList, local_players, it )
		{
			Player *player = *it;
			XuiHud *hud = player->GetHudInstance();
			if( (player->GetTeam() == sig.Team) && (hud != NULL) )
			{
				XuiStateObject pilfer_obj = NULL;
				switch( sig.ResourceStolen)
				{
					case ResourceType::Gold:
						pilfer_obj = hud->GoldPilfer;
						break;
					case ResourceType::Wood:
						pilfer_obj = hud->WoodPilfer;
						break;
					case ResourceType::Rum:
						pilfer_obj = hud->RumPilfer;
						break;
				}
				if( pilfer_obj != NULL)
				{
					WCHAR anim_name[32];
					swprintf_s( anim_name, L"Pilfer%d", sig.NumStolen );
					Xui.UpdateAnimation( pilfer_obj, anim_name, true);
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

HRESULT XuiHud::OnInit( XUIMessageInit *pInitData, BOOL &bHandled )
{
	InitValues();

	Root = m_hObj;
	InitChildren();
	XuiElementSetUserData( m_hObj, this );

	HudMessageHandler::Enable();

	return S_OK;
}

HRESULT XuiHud::OnDestroy()
{
	HudMessageHandler::Disable();

	return S_OK;
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------
void XuiHud::InitializeMembers()
{
	CachedRankList.clear();
	m_clockState = Normal;
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

HRESULT XuiTrophyText::OnInit(XUIMessageInit *pInitData, BOOL& bHandled)
{
	XuiStateObject text = Xui.FindChild(m_hObj, L"TownsToWinText");
	if (Game.Settings.TownPoints > 0)
	{
		text.SetText( Game.Settings.TownPoints );
	}
	else
	{
		text.SetText( L"" );
	}
	return S_OK;
}
HRESULT XuiTrophyText::OnDestroy()
{
	return S_OK;
}
