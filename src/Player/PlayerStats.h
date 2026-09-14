#pragma once

#include "Util\BaseSignal.h"

struct StatTypeEnum
{
	enum Enum
	{
		ShipShots,       // number times your ship fired its cannons
		TownShots,       // number times your towns fired their cannons
		ShipRepairs,     // points of health your ship repaired by sitting in port
		TownsPlundered,  // number of towns you plundered
		TownsCaptured,   // number of towns you captured, regardless who plundered them
		FrigatesSunk,    // number of frigates you sunk
		TimesSunk,       // times your ship was sunk
		CursesUsed,		 // number of curses you have used.
		//TimesCursed,     // number of times you were cursed by other players
		//ShipKills,       // number of ships that you sunk
		//VillageKills,    // number of villages that you plundered
		//TownLosses,      // number times cities you owner were defeated
		//TownDefends,     // number of ships that you cities sunk
		//TreasureChests,  // number of crates that you picked up
		//TravelDistance,  // total num hexes the boat moved
		//BuyShipUpgrades, // number of ship upgrades
		BuyTownUpgrades, // number of town upgrades

		//// Total loot gained from battles, workers, chests
		//GoldGained,
		//WoodGained,
		//RumGained,
		//CardsGained,       // how many cards this player found

		//Waste,           // loot you gained but could not store

		NUM_STATS
	};
};
typedef StatTypeEnum::Enum StatType;

//-----------------------------------------------------------------------------

struct PlayerStats
{
public:

	PlayerStats();

	// Resets all stats to zero.  Should only be done at the beginning of a new game.
	void Reset();

	int GetStat( StatType stat );
	void HandlePacket(const class UpdateStatsPacket& packet);
	void DebugSpew();

private:

	int m_stats[ StatType::NUM_STATS ];
};
