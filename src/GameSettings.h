#pragma once

#include "World\MapId.h"

struct GameSettings
{
	// NOTE: if you change this structure update the Version of ProfileSettings!
	MapId Map;

	// Victory Conditions
	int TownPoints;
	int TimeLimit;		// minutes
	bool AllowTies;		// on/off
	// Starting Ship
	int InitialSpeed;
	int InitialArmor;
	int InitialCannons;
	// Starting Resources
	int Gold;
	int Rum;
	int Wood;
	// Random Resources
	int Curses;			// (0..100) percentage that a crate will contain a card
	int SpawnCrates;
	int SpawnVillages;
	int SpawnFrigates;
	// Limits
	int MaxShipUpgrades;	// maximum upgrades for a player ship (0..9)
	int MaxTownUpgrades;	// (0..2)
	// Powerups
	bool GhostShip;		//allow ghost ship curse
	bool PowderKeg;		//allow powder keg curse
	bool Whirlpool;		//allow whirlpool curse
	bool Pilfery;		//allow resource stealing curses
	int SkyIndex;

	void SetDefaults();

	void ChangeMap( MapId newMap );

	void Validate();

	void HandlePacket(const class GameSettingsPacket& packet);

	void Initialize(MapId mapId, const class MapFile& file);
	void Write(class MapFile& file);
	bool operator == (const GameSettings &other) const
	{
		return memcmp(this, &other, sizeof(GameSettings)) == 0;
	}
	inline bool operator != (const GameSettings &other) const
	{
		return !(*this == other);
	}
};
