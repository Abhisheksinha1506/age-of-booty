#pragma once
#include "Util\Reflect.h"
#include "World\ResourceType.h"

// Singleton
extern class ConfigClass Config;

//-----------------------------------------------------------------------------

class ConfigClass : public ReflectBase
{
	REFLECT_MEMBER_LIST();

public: // constructor is private for singleton

	ConfigClass();

	virtual bool Load (const char* fname)
	{
		bool success = ReflectBase::Load( fname );

		// TODO: Reflect Vector4 values?
		DefaultAmbientVector = Vector4(
			((DefaultAmbient >> 16) & 0xff) / 256.0f,
			((DefaultAmbient >> 8) & 0xff) / 256.0f,
			((DefaultAmbient >> 0) & 0xff) / 256.0f, 1.0f );
		TintedAmbientVector = Vector4(
			((TintedAmbient >> 16) & 0xff) / 256.0f,
			((TintedAmbient >> 8) & 0xff) / 256.0f,
			((TintedAmbient >> 0) & 0xff) / 256.0f, 1.0f );

		return success;
	}

private:

	void Parse (const char* line)
	{
		const int prefix = 7; // strlen("Config.")
		if (strncmp(line,"Config.",prefix)==0)
		{
			const char* parm = line+prefix;
			const char* eq = strchr(parm,'=');
			if (eq != NULL)
			{
				char name[128];
				char value[128];
				strncpy_s(name, sizeof(name), parm, eq-parm);
				StripWhitespace(name, sizeof(name), name);
				StripWhitespace(value, sizeof(value), eq+1);
				SetValue(name,value);
			}
		}
	}

public:

	//static ConfigClass Singleton; // aka single Instance

	// Insert data members
//	#include "Config.def"

	//---- Trial ----//
	REFLECT(0)		char TrialMap[32];

	// TODO: Where should user options go and how are they saved off?
	REFLECT(0)		int TitleSafeWidthPercent;
	REFLECT(0)		int TitleSafeHeightPercent;

	//---- UI ----//
	REFLECT(0.2f)	float ToastExpireTime;

	//---- Camera ----//
	REFLECT(0.2f)	float CursorMoveRate;
	REFLECT(5000)	float MaxCameraSpeed;
	REFLECT(1200)	float ViewRange_16x9;
	REFLECT(1697)	float ViewRange_8x9;
	REFLECT(1386)	float ViewRange_4x3;
	REFLECT(1960)	float ViewRange_2x3;
	REFLECT(500)	float MinViewRange;
	REFLECT(38.0)	float MinViewAngle;
	REFLECT(71.0)	float MaxViewAngle;


	// Time that it takes each worker in a Building to generate resources.
	REFLECT(15)		float BuildTime;

	//---- Visual ----//
	REFLECT(60.0f)	float CannonShotAngle;
	REFLECT(3.0f)	float CannonSecondsPerShot;

	//---- Player Ship Combat ----//
	REFLECT(8.0f)	float ShipRespawnTime;				// seconds before dead ship respawns
	REFLECT(2.0f)	float ShipSinkTime;					// seconds before dead ship's hex is free
	REFLECT(1.0f)	float ShipRespawnHealthPercent;		// seconds before dead ship respawns
	REFLECT(1.0f)	float ShipInitialMoveRate;			// seconds to move 1 hex
	REFLECT(2.0f)	float ShipMaxMoveRate;
	REFLECT(0)		float ShipSpeedDecreasePerCannon;	// Speed decrease per cannon
	REFLECT(1)		int ShipInitialHealth;
	REFLECT(5)		int ShipMaxHealth;
	REFLECT(2)		int ShipInitialCannons;
	REFLECT(5)		int ShipMaxCannons;
	REFLECT(5)		int ShipMaxUpgradePerArea;
	REFLECT(FALSE)	bool ShipsCanOverlap;
	REFLECT(1)		int ShipCargoLoss;					// number of items to drop (zero = no crate)
	REFLECT(8)		int MaxCargo;						// Max cargo each team can earn

	//---- Town Control ----//
	REFLECT(1)		int TownHealthAfterPlayerCapture;
	REFLECT(5.0f)	float TownTimeBeforeAutoHeal;	// How long after a town exits combat before it starts auto-healing
	REFLECT(5.0f)	float TownCaptureTime;		// How long player has to sit in port to take a town
	REFLECT(1.0f)	float TownCaptureAdditionalPlayerBonus;	// Percentage speed increase additional players add to town capture
	REFLECT(5.0f)	float TownCaptureAbandonedFallTime; // How long it takes a partially owned town to go neutral if abandoned
	REFLECT(0.5f)	float TownCaptureRivalTeamFallTime; // How long it takes a partially owned town to go neutral if a rival team is in port

	//---- Town Combat ----//
	REFLECT(1)		int TownMaxWorkersPerResource;
	REFLECT(1.0f)	float TownBuildHealthTime;
	REFLECT(0)		int TownCaptureRewardPerWorker;

	//---- Pirate Base Combat ----//
	REFLECT(360)	float PirateBaseFiringAngle;

	//---- Curse ----//
	REFLECT(5)		int CurseSteal;
	REFLECT(30.0f)	float GhostTime;
	REFLECT(1.0f)	float GhostCombatAmnesty;

	REFLECT(FALSE)	bool UseGenericShipUpgrades;

	//---- Lighting ----//
	// TODO: REFLECT( Vector4? )
	REFLECT(0x404040)	int DefaultAmbient;
	REFLECT(0x808080)	int TintedAmbient;
	Vector4	DefaultAmbientVector;
	Vector4 TintedAmbientVector;

	// Todo: REFLECT( ResourceValues? )
	ResourceValues<int> CursesAvailable;
	ResourceValues<int> ShipUpgradeCost;
	ResourceValues<int> TownUpgradeCost;
};

