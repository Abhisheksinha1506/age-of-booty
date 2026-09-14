#include "stdafx.h"
#include "Config.h"

// Singleton
ConfigClass Config;

// define MemberList[] array
#include "Config.inc"	// Auto-generated file


ConfigClass::ConfigClass()
:CursesAvailable(0),
ShipUpgradeCost(0),
TownUpgradeCost(0)
{
	ASSERT( this == &Config ); // Enforce Singleton instance!

	REFLECT_INITIALIZE();

	CursesAvailable.Set( ResourceType::Gold, 1 );
	CursesAvailable.Set( ResourceType::Rum, 1 );
	CursesAvailable.Set( ResourceType::Wood, 1 );

	ShipUpgradeCost.Set( ResourceType::Wood, 2 );
	ShipUpgradeCost.Set( ResourceType::Rum, 4 );

	TownUpgradeCost.Set( ResourceType::Wood, 2 );
	TownUpgradeCost.Set( ResourceType::Gold, 4 );
}
