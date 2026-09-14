#include "stdafx.h"
#include "Tutorial.h"
#include "UI\HudEvent.h"
#include "Util\Timing.h"
#include "World\World.h"
#include "Player\PlayerManager.h"
#include "Facets\RenderableFacet.h"
#include "Xui\XuiGameHint.h"

//-----------------------------------------------------------------------------
// BaseScript
//-----------------------------------------------------------------------------

BaseScript::BaseScript()
{
	Functor1<BaseScript,HudEvent&> func(this,&BaseScript::OnHudEvent);
	Game.Request( func );
}

BaseScript::~BaseScript()
{
	Functor1<BaseScript,HudEvent&> func(this,&BaseScript::OnHudEvent);
	Game.Cancel( func );
}

//-----------------------------------------------------------------------------

void FreeTutorial()
{
	if (Game.Tutorial != NULL)
	{
		delete (BaseScript*)Game.Tutorial;
		Game.Tutorial = NULL;
	}
}

//-----------------------------------------------------------------------------

void BaseScript::OnHudEvent(HudEvent& hev)
{
	// Check for Game End event so we can clean up the tutorial before
	// checking for game over and possibly short-circuting the rest of
	// this function
	if (hev.Message == HudEvent::GameEnd)
	{
		Shutdown();
		FreeTutorial();
	}

	// Ignore hints if the game is over
	if (Game.IsOver())
	{
		return;
	}

	Player* playerAttacker = ToPlayer( hev.Attacker );
	bool attackerCurrentPlayer = false;
	if( playerAttacker != NULL && playerAttacker->GetPlayerId() == m_playerId )
	{
		attackerCurrentPlayer = true;
	}

	Player* playerDefender = ToPlayer( hev.Defender );
	bool defenderCurrentPlayer = false;
	if( playerDefender != NULL && playerDefender->GetPlayerId() == m_playerId )
	{
		defenderCurrentPlayer = true;
	}

	switch (hev.Message)
	{
	case HudEvent::CrateSpawned:
		CrateSpawned(hev.Attacker);
		break;

	case HudEvent::CrateFound:
		if( attackerCurrentPlayer )
		{
			PickupCrate();
		}
		break;

	case HudEvent::FrigateDefeated:
		if( attackerCurrentPlayer )
		{
			FrigateDestroyed();
		}
		break;

	case HudEvent::VillageSpawned:
		if( attackerCurrentPlayer )
		{
			VillageSpawned(hev.Attacker);
		}
		break;

	case HudEvent::VillageDefeated:
		if( attackerCurrentPlayer )
		{
			VillageDestroyed();
		}
		break;

	case HudEvent::TownCaptured:
		if( attackerCurrentPlayer )
		{
			TownCaptured();
		}
		break;

	case HudEvent::TownAttacked:
		if( defenderCurrentPlayer )
		{
			TownAttacked();
		}
		break;

	case HudEvent::PlayerAttacked:
		if( defenderCurrentPlayer )
		{
			PlayerAttacked();
		}
		break;

	case HudEvent::GameBegin:
		Startup();
		break;
	}
}

//-----------------------------------------------------------------------------

GameHints::GameHints()
{
}

GameHints::~GameHints()
{

}

void GameHints::Startup()
{
	FireHint( Cursor_On_Pirate_Layer, IDS_TIPS_PIRATE_LAIR_TITLE, IDS_TIPS_PIRATE_LAIR, L"Tip_Pirate_Lair.png" );
}

void GameHints::Shutdown()
{

}

void GameHints::CrateSpawned( BaseEntity* )
{

}

void GameHints::PickupCrate()
{
	CheckForCurses();
	CheckForUpgrades();
}

void GameHints::FrigateDestroyed()
{
	FireHint( Plunder_Merchant, IDS_TIPS_MERCHANTS_TITLE, IDS_TIPS_MERCHANTS, L"Tip_Merchants.png" );
}

void GameHints::VillageSpawned( BaseEntity* )
{

}

void GameHints::VillageDestroyed()
{
	FireHint( Plunder_Village, IDS_TIPS_VILLAGES_TITLE, IDS_TIPS_VILLAGES, L"Tip_Villages.png" );
}

void GameHints::TownAttacked()
{
	FireHint( Players_Town_Under_Attack, IDS_TIPS_TOWNS_TITLE, IDS_TIPS_TOWNS, L"Tip_Towns.png" );
}

void GameHints::PlayerAttacked()
{
	Player* player = PlayerManager.FindPlayer( m_playerId );
	if( player != NULL )
	{
		FireHint( First_Shot_Fired, IDS_FIRST_SHOT_FIRED_TITLE, IDS_FIRST_SHOT_FIRED, L"Tip_Combat.png" );

		int health = player->GetHealth();
		int maxHealth = player->GetMaxHealth();

		if( health < ( maxHealth / 2 ) )
		{
			FireHint( Ship_Health_Below_Half, IDS_SHIP_HEALTH_BELOW_HALF_TITLE, IDS_SHIP_HEALTH_BELOW_HALF, L"Tip_Ship_Repair.png" );
		}
	}
}

void GameHints::TownCaptured()
{
	FireHint( Town_Captured, IDS_TIPS_TOWN_CAPTURED_TITLE, IDS_TIPS_TOWN_CAPTURED, L"Tip_Towns.png" );
}

void GameHints::Signal( BaseSignal &sig )
{
	if( sig.GetClassId() == Signal::CargoChanged::StaticClassId() )
	{
		CheckForCurses();
		CheckForUpgrades();
	}
}

TitleProfileSettings* GameHints::GetProfile()
{
	Player* player = PlayerManager.FindPlayer( m_playerId );
	if( player != NULL )
	{
		TitleProfileSettings* profile = player->GetProfileSettings();
		if( profile != NULL )
		{
			return profile;
		}
	}

	return NULL;
}

void GameHints::CheckForCurses()
{
	Player* player = PlayerManager.FindPlayer( m_playerId );
	if( player!= NULL )
	{
		int hintId = -1;
		int gameHintMessage = -1;
		int gameHintTitle = -1;
		const WCHAR* gameHintImage = 0;

		CurseCard card = player->GetCard();
		switch( card.Type )
		{
		case CardTypeEnum::StealGold:
		case CardTypeEnum::StealRum:
		case CardTypeEnum::StealWood:
			hintId = Get_Pilfer_Curse;
			gameHintTitle = IDS_TIPS_PILFER_CURSE_TITLE;
			gameHintMessage = IDS_TIPS_PILFER_CURSE;
			gameHintImage = L"Tip_Pilfer.png";
			break;

		case CardTypeEnum::GhostShip:
			hintId = Get_Ghostship_Curse;
			gameHintTitle = IDS_TIPS_GHOSTSHIP_CURSE_TITLE;
			gameHintMessage = IDS_TIPS_GHOSTSHIP_CURSE;
			gameHintImage = L"Tip_Ghost_Ship.png";
			break;

		case CardTypeEnum::PowderKeg:
			hintId = Get_Bomb_Curse;
			gameHintTitle = IDS_TIPS_BOMB_CURSE_TITLE;
			gameHintMessage = IDS_TIPS_BOMB_CURSE;
			gameHintImage = L"Tip_Bomb.png";
			break;

		case CardTypeEnum::Whirlpool:
			hintId = Get_Whirlpool_Curse;
			gameHintTitle = IDS_TIPS_WHIRLPOOL_CURSE_TITLE;
			gameHintMessage = IDS_TIPS_WHIRLPOOL_CURSE;
			gameHintImage = L"Tip_Whirlpool.png";
			break;
		}

		if( (hintId != -1) && (gameHintMessage != -1) && (gameHintTitle != -1) && (gameHintImage != 0) )
		{
			FireHint( hintId, gameHintTitle, gameHintMessage, gameHintImage );
		}
	}
}

void GameHints::CheckForUpgrades()
{
	Player* player = PlayerManager.FindPlayer( m_playerId );
	if( player != NULL )
	{
		if( player->CanAfford( Good::ShipArmor ) 
			|| player->CanAfford( Good::ShipCannon ) 
			|| player->CanAfford( Good::ShipSpeed ) )
		{
			FireHint( Enough_Resources_For_Ship_Upgrade, IDS_TIPS_SHIP_UPGRADE_TITLE, IDS_TIPS_SHIP_UPGRADE, L"Tip_Ship_Upgrade.png" );
		}
		
		if( player->CanAfford( Good::TownUpgrade ) )
		{
			FireHint( Enough_Resources_For_Town_Upgrade, IDS_TIPS_TOWN_UPGRADE_TITLE, IDS_TIPS_TOWN_UPGRADE, L"Tip_Town_Upgrade.png" );
		}
	}
}

void GameHints::FireHint( unsigned int hintId, unsigned int titleId, unsigned int messageId, const WCHAR* image )
{
	if (Game.IsOver())
	{
		return; // don't generate hints after game is over
	}
	Player *player = PlayerManager.FindPlayer( m_playerId );
	if( player != NULL )
	{
		if( !Xui.IsLocked( player->GetControllerIndex() ) )
		{
			TitleProfileSettings* profile = GetProfile();
			if( profile != NULL )
			{
				if( !profile->GetTutorialBit( hintId ) )
				{
					profile->SetTutorialBit( hintId );
					Xui.Signal( Signal::GameHint( m_playerId, titleId, messageId, image ) );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

void SetTutorialEnabled( bool enabled, PlayerId playerId, bool saveToProfile )
{
	FreeTutorial();

	if( enabled )
	{
		// We want to assume there is one player.
		if (PlayerManager.NumPlayers() != 1)
		{
			ERROR("Tutorial should be single player.\n");
			return;
		}

		GameHints* script = new GameHints();

		script->m_playerId = playerId;

		if (script != NULL)
		{
			Game.Tutorial = script;
		}
	}

	if( saveToProfile && !enabled )
	{
		Player* player = PlayerManager.FindPlayer( playerId );
		if( player != NULL )
		{
			TitleProfileSettings* profile = player->GetProfileSettings();
			if( profile != NULL )
			{
				profile->SetTutorialBit( Tutorials_Enabled );
			}
		}
	}
}
