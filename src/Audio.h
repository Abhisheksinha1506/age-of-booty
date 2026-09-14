#pragma once

// Todo: automatic way to bind cues to XACT header file?
#include "XactSounds.h"

#define AUDIO_POSITION_NONE Point::Invalid

namespace AudioCue
{
	enum Id
    {
        Invalid=255,

		Error = XACT_CUE_SOUND_BANK_ERROR,

		//In game
        CannonBallExplosionBuilding = XACT_CUE_SOUND_BANK_CANNONBALLEXPLOSIONBUILDING,
        CannonBallMissedBuilding = XACT_CUE_SOUND_BANK_CANNONBALLMISSEDBUILDING,
        CannonBallExplosion = XACT_CUE_SOUND_BANK_CANNONBALLEXPLOSION,
        CannonBallMissed = XACT_CUE_SOUND_BANK_CANNONBALLMISSED,
        BadWaypoint = XACT_CUE_SOUND_BANK_BADWAYPOINT,
        WaypointSet = XACT_CUE_SOUND_BANK_WAYPOINTSET,
        InvalidMenuSelection,
		WhirlpoolPlaced = XACT_CUE_SOUND_BANK_CUE_WHIRLPOOL_PLACED,
		EndGameGong = XACT_CUE_SOUND_BANK_CUE_ENDGAME_GONG,

		//combat
		FireCannonBall = XACT_CUE_SOUND_BANK_FIRECANNONBALL,
		TownAttackFrigate = XACT_CUE_SOUND_BANK_CUE_CANNONBALL_IMPACT_FROMTOWN,
		FrigateAttackTown = XACT_CUE_SOUND_BANK_CUE_CANNONBALL_IMPACT_FROMFRIGATE2,
		PlayerAttackTown = XACT_CUE_SOUND_BANK_CUE_CANNONBALL_IMPACT_FROMPLAYER2,
		PlayerAttackFrigate = XACT_CUE_SOUND_BANK_CUE_CANNONBALL_IMPACT_FROMPLAYER1,
		PlayerAttackVillage = XACT_CUE_SOUND_BANK_CUE_CANNONBALL_IMPACT_FROMPLAYER3,
		PlayerAttackPlayer = XACT_CUE_SOUND_BANK_CUE_CANNONBALL_IMPACT_FROMPLAYER1,
		TownAttackPlayer = XACT_CUE_SOUND_BANK_CUE_CANNONBALL_IMPACT_FROMTOWN,
		VillageAttackPlayer = XACT_CUE_SOUND_BANK_CUE_CANNONBALL_IMPACT_FROMFRIGATE1,
		FrigateAttackPlayer = XACT_CUE_SOUND_BANK_CUE_CANNONBALL_IMPACT_FROMFRIGATE1,

		MissWater = XACT_CUE_SOUND_BANK_CUE_CANNONBALL_SPLASH_PLAYER,
		MissLand = XACT_CUE_SOUND_BANK_CANNONBALLMISSEDBUILDING,

		BombPlaced = XACT_CUE_SOUND_BANK_CUE_BOMB_PLACED,
        BombExplosion = XACT_CUE_SOUND_BANK_CUE_BOMB_EXPLODES,
		GhostShipOn = XACT_CUE_SOUND_BANK_CUE_GHOSTSHIP_ON,
		GhostShipOff = XACT_CUE_SOUND_BANK_CUE_GHOSTSHIP_OFF,

        PickupRum = XACT_CUE_SOUND_BANK_PICKUPRUM,
        PickupGold = XACT_CUE_SOUND_BANK_PICKUPGOLD,
        PickupWood = XACT_CUE_SOUND_BANK_PICKUPWOOD,
        PickupCard = XACT_CUE_SOUND_BANK_PICKUPCARD,
		ResourceLost = XACT_CUE_SOUND_BANK_CUE_LOST_RESOURCE,

        CardActivate = XACT_CUE_SOUND_BANK_CARDACTIVATE,
        CardFizzle = XACT_CUE_SOUND_BANK_CARDFIZZLE,

		SpawnCrate = XACT_CUE_SOUND_BANK_CUE_WORLD_CRATE_APPEARS,
		SpawnCurseCrate = XACT_CUE_SOUND_BANK_CUE_WORLD_CURSE_APPEARS,

        UnderAttack = XACT_CUE_SOUND_BANK_UNDERATTACK, // one of Your cities is under attack
        PlayerUnderAttack = XACT_CUE_SOUND_BANK_PLAYERUNDERATTACK,  // player's ship is under attack
        TeammateUnderAttack,
        PlayerSinking = XACT_CUE_SOUND_BANK_PLAYERSINKING,
        FrigateSinking = XACT_CUE_SOUND_BANK_FRIGATESINKING,
        VillageDestroyed = XACT_CUE_SOUND_BANK_VILLAGEDESTROYED,
        TownDestroyed = XACT_CUE_SOUND_BANK_CITYDESTROYED,
		TownCaptured = XACT_CUE_SOUND_BANK_CUE_TOWN_CAPTURED,
		TownLost = XACT_CUE_SOUND_BANK_CUE_TOWN_LOST,
		TenSecondWarning = XACT_CUE_SOUND_BANK_CUE_UI_10SECONDS_REMAINING,

		//Dialog
		TwoMinuteWarning = XACT_CUE_SOUND_BANK_CUE_UI_2MINUTES_REMAINING, // Todo: When Martin adds a time warning cue set it here
		OneMinuteWarning = XACT_CUE_SOUND_BANK_CUE_UI_1MINUTE_REMAINING,
		ThirtySecondWarning = XACT_CUE_SOUND_BANK_CUE_UI_30SECONDS_REMAINING,
		OneTownToWin = XACT_CUE_SOUND_BANK_CUE_DX_1TOWN_TO_WIN,
		Plunder = XACT_CUE_SOUND_BANK_CUE_DX_PLUNDER,
		Victory = XACT_CUE_SOUND_BANK_CUE_DX_VICTORY,
		Stalematey = XACT_CUE_SOUND_BANK_CUE_DX_STALEMATEY,

        CanAffordNewItem = XACT_CUE_SOUND_BANK_CANAFFORDNEWITEM,   // let player know something can be purchased
        ShopPurchaseUnsuccessful = XACT_CUE_SOUND_BANK_CUE_UI_UPGRADE_FAIL,

		HudMessageSound = XACT_CUE_SOUND_BANK_CUE_UI_TOAST,
  
        UpgradeShipSpeed = XACT_CUE_SOUND_BANK_UPGRADESHIPARMOR,
        UpgradeShipArmor = XACT_CUE_SOUND_BANK_UPGRADESHIPSPEED,
        UpgradeShipCannon = XACT_CUE_SOUND_BANK_UPGRADESHIPCANNON,
        UpgradeTown = XACT_CUE_SOUND_BANK_UPGRADETOWN,
		
		//lobby
        PlayerLogin = XACT_CUE_SOUND_BANK_PLAYERLOGIN,
        PlayerLogout = XACT_CUE_SOUND_BANK_PLAYERLOGOUT,
        LoginFailed = XACT_CUE_SOUND_BANK_LOGINFAILED,
        PlayerRemoved = XACT_CUE_SOUND_BANK_PLAYERREMOVED,
        OptionClick = XACT_CUE_SOUND_BANK_OPTIONCLICK,
		TeamChange = XACT_CUE_SOUND_BANK_CUE_UI_TEAMCHANGE,
		GameStartCounter = XACT_CUE_SOUND_BANK_CUE_UI_GAMESTARTCOUNTER,

        InvalidClick = XACT_CUE_SOUND_BANK_BADWAYPOINT, // Todo: custom sound?

		//Music
        TitleMusic = XACT_CUE_SOUND_BANK_TITLEMUSIC,
		LobbyMusic = XACT_CUE_SOUND_BANK_CUE_MUSIC_LOBBY,
		NotWinMusic = XACT_CUE_SOUND_BANK_CUE_MUSIC_TIE,
		WinMusic = XACT_CUE_SOUND_BANK_CUE_MUSIC_WIN,
		InGameMusic = XACT_CUE_SOUND_BANK_CUE_MUSIC_INGAME,		

		//map editor Cues
		EditorMusic		= XACT_CUE_SOUND_BANK_CUE_MUSIC_MAPEDITOR,
		UICannotPlaceTile = XACT_CUE_SOUND_BANK_CUE_UI_REJECT_BY_GAME,
		UISwitchLeft	= XACT_CUE_SOUND_BANK_CUE_UI_TILESWITCH_LEFT,
		UISwitchRight	= XACT_CUE_SOUND_BANK_CUE_UI_TILESWITCH_RIGHT,
		UIPlaceTile		= XACT_CUE_SOUND_BANK_CUE_UI_TILEPLACE_GRASS,
		UIClear			= XACT_CUE_SOUND_BANK_CUE_UI_TILECLEAR,
		UIValueRaise	= XACT_CUE_SOUND_BANK_CUE_UI_VALUE_RAISE,
		UIValueLower	= XACT_CUE_SOUND_BANK_CUE_UI_VALUE_LOWER,
		UIRotateTileLeft = XACT_CUE_SOUND_BANK_CUE_UI_TILEROTATE_LEFT,
		UIRotateTileRight = XACT_CUE_SOUND_BANK_CUE_UI_TILEROTATE_RIGHT,
		UIEyedropTile	= XACT_CUE_SOUND_BANK_CUE_UI_TILEPICK,
		UICameraJump	= XACT_CUE_SOUND_BANK_CUE_UI_CAMERAJUMP,
		UICameraJumpCenter = XACT_CUE_SOUND_BANK_CUE_UI_CAMERAJUMP,
		UIButtonPress	= XACT_CUE_SOUND_BANK_CUE_UI_BUTTONPRESS,
		UIClick			= XACT_CUE_SOUND_BANK_OPTIONCLICK,
    };
};

//-----------------------------------------------------------------------------

// Trying not to include <xact.h> in public header
struct IXACTCue;
typedef WORD XACTINDEX;

class SoundCue3D;

//-----------------------------------------------------------------------------

class AudioClass
{
public:

	static bool Enable;
	static bool AllowEnable;	// if Enable is set to false via command line, never re-enable it.

	AudioClass()
	{
		Enable = true;
		m_profileVolumeSet = false;
		m_currentSong = AudioCue::Invalid;
	}

	~AudioClass();

	void Initialize();

	// 2d sound
	void PlayCue(AudioCue::Id cue);
	void PlayCueForTeam( AudioCue::Id cue, TeamId team );
	void PlayInteractiveCue( AudioCue::Id cue ); //plays in a special way for interactive cues
	// "team" will restrict this sound to playing only for people on the given team.
	//TeamId::Invalid will play for all teams.
	void PlayCue3d(AudioCue::Id cue, Vector4 spot, TeamId team);
	void PlayMusic( AudioCue::Id cue );
	
	//This will clear all active 3d cues and Interactive cues.
	void Reset();

	bool IsProfileVolumeSet() { return m_profileVolumeSet; }
	void SetVolume( int volume ); //0 -> 100
	void SetVolume( float volume ); //0.0 -> 1.0f
	bool SetProfileVolume( float volume );
	float GetVolume();

	// the sound engine needs to be updated regularly
	void Update();

	void HandlePacket(const class SoundCuePacket& msg);

	//Activated by the debug console
	void ActivateDebug() { m_debug = true; }
	void DeactivateDebug() { m_debug = false; }
	bool GetDebug() { return m_debug; }
	
private:
	HRESULT Initialize3DAudio();
	float m_volume;
	bool m_debug;
	bool m_profileVolumeSet;
	AudioCue::Id m_currentSong; //the ID for the currently playing music.
};

//-----------------------------------------------------------------------------

// Todo: maintain Audio.Instance.xxx access convention from C# app?
struct AudioWrapper
{
	AudioClass Instance;
};

extern AudioWrapper Audio;