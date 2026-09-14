#pragma once

//-----------------------------------------------------------------------------

struct AchievementEnum
{
	enum Enum
	{
		Cartographer		=  1 - 1, // Create and save a user map.
		Plunder				=  2 - 1, // Capture a town. 
// aka "Bombs Away"
		Assault				=  3 - 1, // Destroy a neutral or enemy town with a bomb
// aka "Flushed Away"
		FarewellMeBucko		=  4 - 1, // Use a whirlpool curse to teleport an enemy that is attacking your town.
		CherryPicker		=  5 - 1, // Capture a neutral town after the enemy has destroyed its defenses.
// aka "Boom Boom"
		ShiverYeTimbers		=  6 - 1, // Sink 2 or more ships with a single bomb.
// aka "Landlubber"
		ChestOfRubies		=  7 - 1, // Beat all easy challenges.
// aka "On the Account"
		PileOfEmeralds		=  8 - 1, // Beat all medium challenges. 
// aka "Freebooter"
		DiamondCollector	=  9 - 1, // Beat all hard challenges.
// aka "King's Pardon"
		FamilyJewels		= 10 - 1, // Beat every challenge in the game.
// aka "Sea Legs"
		SaltyDawg			= 11 - 1, // Win a game in Player Match. 
		OldSalt				= 12 - 1, // Win 10 games in Player Match. 

		MAX					= 12
	};
};
typedef AchievementEnum::Enum Achievement;

//-----------------------------------------------------------------------------

// Note: UserIndex and ControllerIndex are synonymous.
void AwardAchievement(UserIndex userIndex, Achievement achievement);