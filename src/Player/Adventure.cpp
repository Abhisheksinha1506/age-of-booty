#include "stdafx.h"
#include "Adventure.h"
#include "Util\Parse.h"
#include "Util\FilePreloader.h"
#include "Player\AICharacter.h"
#include "Network\NetSession.h"
#include "UI\StringTable.h"
#include "UI\Tutorial.h"
#include "Network\Packets.h"
#include "Xui\XuiChooseAdventure.h"

// Singleton instance
AdventureClass Adventure;

struct PlayerSetup
{
	PlayerSetup()
	{
		m_aiProfileId = -1;
		m_speed = 0;
		m_armor = 0;
		m_cannon = 0;
	}
	int m_aiProfileId;	// -1 == player
	int m_speed;
	int m_armor;
	int m_cannon;
	Point m_pos;
};

struct VictoryCondition
{
	enum Condition
	{
		TAKE_SPECIFIC_CITY,
		HOLD_CITY_AT_END,
	};

	Condition m_condition;

	Point m_location;
};

struct TeamSetup
{
	std::vector<Point> m_ownedBuildings;
	std::vector<PlayerSetup*> m_players;
	std::vector<VictoryCondition> m_victoryConditons;
};

typedef std::map<int,AdventureSetup*> AdventureList;
AdventureList Adventures;

AdventureClass::AdventureClass()
{
	m_CurrentAdventure = -1;
	m_CurrentChallenge = -1;

	m_rawTextFile = NULL;
	m_rawTextFileSize = 0;
}

//=============================================================================

const wchar_t* ChallengeSetup::GetChallengeName() const
{
	if( m_challengename )
	{
		return m_challengename;
	}
	
	return L"";
}
const wchar_t* ChallengeSetup::GetDifficultyString() const
{
	if( m_difficultystring )
	{
		return m_difficultystring;
	}

	return L"";

}
const wchar_t* ChallengeSetup::GetDescription() const
{
	if( m_description )
	{
		return m_description;
	}

	return L"";
}
const WCHAR* ChallengeSetup::GetFlavorArtPath() const
{
	return m_flavorArt;
}
const WCHAR* ChallengeSetup::GetTrophyIconPath() const
{
	return m_trophyIcon;
}
const WCHAR* ChallengeSetup::GetEmptyTrophyIconPath() const
{
	return m_trophyIconEmpty;
}
const WCHAR* ChallengeSetup::GetLockedIconPath() const
{
	return m_lockedIcon;
}
const WCHAR* ChallengeSetup::GetStartScreenImagePath(unsigned index) const
{
	if( index < NUM_STARTSCREEN_ART )
	{
		return m_startScreenImgs[index];
	}

	return L"";
}

//-----------------------------------------------------------------------------

#define MAX_CHALLENGE_TEXT 1024 // the longest description is about 300 characters in english

const WCHAR* ChallengeSetup::GetStartScreenText(unsigned index) const
{
	static WCHAR buffer[ MAX_CHALLENGE_TEXT ]; // Todo: it's okay to be STATIC since return value is used immediately?

	if( index < NUM_STARTSCREEN_TXT )
	{
		const char* ids = m_startScreenTxts[index];
		const WCHAR* work = StringTable::LookupId( ids );
		const WCHAR* result = InterfaceStringBuildFromBuffer( buffer, countof(buffer), work );
		return result;
	}
	return L"";
}

//=============================================================================

unsigned AdventureClass::GetNumAdventures()
{
	return Adventures.size();
}

unsigned AdventureClass::GetNumChallenges( int adventureID )
{
	AdventureList::iterator adventure_it = Adventures.find( adventureID );
	if( adventure_it == Adventures.end() )
	{
		return 0;
	}

	AdventureSetup *adventure = adventure_it->second;

	return adventure->m_challenges.size();
}

int AdventureClass::GetCurrentAdventure()
{
	return m_CurrentAdventure;
}

int AdventureClass::GetCurrentChallenge()
{
	return m_CurrentChallenge;
}

ChallengeSetup* AdventureClass::GetChallengeSetup( int adventureID, int challengeID )
{
	AdventureSetup *adventure = GetAdventureSetup( adventureID );
	if( adventure )
	{
		ChallengeList::iterator challenge_it = adventure->m_challenges.find(challengeID);
		if( challenge_it != adventure->m_challenges.end() )
		{	
			ChallengeSetup *challenge = challenge_it->second;
			if( challenge )
			{
				return challenge;
			}
		}
	}

	return NULL;
}

AdventureSetup* AdventureClass::GetAdventureSetup( int adventureID )
{
	AdventureList::iterator adventure_it = Adventures.find( adventureID );
	if( adventure_it != Adventures.end() )
	{
		AdventureSetup *adventure = adventure_it->second;
		if( adventure )
		{
			return adventure;
		}
	}
	
	return NULL;
}

TeamId AdventureClass::GetChallengePlayerTeam( int adventureID, int challengeID )
{
 ChallengeSetup * challenge = GetChallengeSetup(adventureID, challengeID);

	if( challenge )
	{
		std::map<TeamId,TeamSetup*>::iterator teamIter = challenge->m_teams.begin();
		while( teamIter != challenge->m_teams.end() )
		{
			TeamId team_id = teamIter->first;
			TeamSetup *team_setup = teamIter->second;
			std::vector<PlayerSetup*>::iterator playerIter = team_setup->m_players.begin();
			while( playerIter != team_setup->m_players.end() )
			{
				if( (*playerIter)->m_aiProfileId == -1 )
				{
					return team_id;
				}
				++playerIter;
			}
			++teamIter;
		}
	}

	return TeamId::Invalid;
}

//slotID is just a way to say the team X in the list without a player
TeamId AdventureClass::GetChallengeEnemyTeam( int adventureID, int challengeID, int slotID )
{
	ChallengeSetup * challenge = GetChallengeSetup( adventureID, challengeID );

	int currentSlotID = 0;

	std::map<TeamId,TeamSetup*>::iterator teamIter = challenge->m_teams.begin();
	while( teamIter != challenge->m_teams.end() )
	{
		TeamId team_id = teamIter->first;
		TeamSetup *team_setup = teamIter->second;
		bool bHasPlayer = false;
		bool bHasAI = false;
		std::vector<PlayerSetup*>::iterator playerIter = team_setup->m_players.begin();
		while( playerIter != team_setup->m_players.end() )
		{
			if( (*playerIter)->m_aiProfileId == -1 )
			{
				bHasPlayer = true;
			}
			else
			{
				bHasAI = true;
			}
			++playerIter;
		}
		if(	( ! bHasPlayer ) && bHasAI)
		{
			if( currentSlotID == slotID )
			{
				return team_id;
			}
			++currentSlotID;
		}
		++teamIter;
	}
	return TeamId::Invalid;
}

bool AdventureClass::GetCompleted( int userIndex, int adventureID, int challengeID )
{
	UserData* user = UserManager.GetUser( userIndex );
	if (user != NULL)
	{
		if(adventureID != -1 && challengeID != -1 )
		{
			ChallengeSetup * challenge = GetChallengeSetup( adventureID, challengeID );
			if( challenge )
			{
				TitleProfileSettings* prof = user->GetProfileSettings();
				if (prof != NULL)
				{
					return prof->GetAdventureBit( challenge->GetChallengeIndex() );
				}
			}
		}
	}
	return false;
}

void AdventureClass::LoadAdventures()
{
	if( !Adventures.empty() )
	{
		// Early out if Adventure.txt file was already parsed
		return;
	}

	if( FilePreloader.GetFileInfo( ADVENTURE_TXT_FILE, &m_rawTextFile, &m_rawTextFileSize ) == false )
	{
		Global.DirtyDiscError();
	}

	int numAdventures = 0;
	AdventureSetup *adventure = NULL;
	ChallengeSetup *challenge = NULL;
	TeamSetup *team = NULL;
	PlayerSetup *player = NULL;

	char *char_text_file = (char*)m_rawTextFile;
	DWORD text_file_index = 0;
	char buffer[256] = "//";
	while( text_file_index < m_rawTextFileSize )
	{
		// equivalent of fgets...
		int buffer_index = 0;
		char c = ' ';
		while( (text_file_index < m_rawTextFileSize) && (c != 0) )
		{
			c = char_text_file[text_file_index++];
			if( c != '\r' )		// ignore carriage return
			{
				buffer[buffer_index++] = c;
				if( (c == '\n') || (buffer_index >= (countof(buffer) - 1)) )
				{
					c = 0;	// null terminate string
					buffer[buffer_index] = c;
				}
			}
		}

		// process line we just read
		char line[256];
		StripWhitespace(line,sizeof(line),buffer);

		if (line[0])
		{
			if (line[0] == '/' && line[1] == '/')
			{
				continue; // ignore comment lines
			}

			Parse::StrList words = Parse::Split(line, 256, " \t,");

			Parse::StrList::iterator it = words.begin();
			if( it != words.end() )
			{
				const char* cmd = *it;
				++it;

				const char* arg = (it != words.end()) ? *it++ : "";

				// skip equal symbols
				if (arg[0] == '=')
				{
					if( arg[1] == '\0' )
					{
						arg = *it++;
					}
					else
					{
						arg++;
					}
				}

				//adventure
				if( stricmp(cmd,"Adventure")==0 )
				{
					adventure = new AdventureSetup();
					int num = atoi(arg);
					Adventures[num] = adventure;
				}
				else if( stricmp(cmd,"MapName")==0 )
				{
					adventure->m_mapname = StringTable::LookupId( arg );
				}
				else if (stricmp(cmd, "AvailableInTrialVersion")==0)
				{
					adventure->m_availableInTrialVersion = Convert::ToBoolean( arg );
				}

				//Challenge
				if( stricmp(cmd,"Challenge")==0 )
				{
					challenge = new ChallengeSetup();
					int num = atoi(arg);
					adventure->m_challenges[num] = challenge;
				}
				else if( stricmp(cmd,"Map")==0 )
				{
					const MapInfo *info = MapManager.FindByName( arg );
					ASSERT( info != NULL );
					challenge->m_mapId = (info != NULL) ? info->GetId() : MapId::Invalid;
				}
				else if( stricmp(cmd,"ChallengeName")==0 )
				{
					challenge->m_challengename = StringTable::LookupId( arg );
				}
				else if( stricmp(cmd,"ChallengeID")==0 )
				{
					challenge->m_challengeIndex = atoi( arg );
				}
				else if( stricmp(cmd,"Difficulty")==0 )
				{
					challenge->m_difficultystring = StringTable::LookupId( arg );
				}
				else if( stricmp(cmd,"Description")==0 )
				{
					challenge->m_description = StringTable::LookupId( arg );
				}
				else if( stricmp(cmd,"TrophyIcon")==0 )
				{
					challenge->m_trophyIcon.Set(arg);
				}
				else if( stricmp(cmd,"TrophyIconEmpty")==0 )
				{
					challenge->m_trophyIconEmpty.Set(arg);
				}
				else if( stricmp(cmd,"TrophyIconLocked")==0 )
				{
					challenge->m_lockedIcon.Set(arg);
				}
				else if( stricmp(cmd, "FlavorArt")==0 )
				{
					challenge->m_flavorArt.Set(arg);
				}
				else if( strstr(cmd, "Image") == cmd )
				{
					int INDEXPOS = 5; //countof("Image")
					int index = atoi( cmd+INDEXPOS );
					if( index >= 0 && index < NUM_STARTSCREEN_ART )
					{
						challenge->m_startScreenImgs[index].Set( arg );
					}
					else
					{
						ERROR("Adventure StartScreen Art index invalid.");
					}
				}
				else if( strstr(cmd, "Text") == cmd )
				{
					int INDEXPOS = 4; //countof("Text")
					int index = atoi( cmd+INDEXPOS );
					if( index >= 0 && index < NUM_STARTSCREEN_TXT )
					{
						challenge->m_startScreenTxts[index] = arg; // store raw ID string
					}
					else
					{
						ERROR("Adventure StartScreen text index invalid.");
					}
				}
				else if( stricmp(cmd,"UseAltRules")==0 )
				{
					challenge->m_bUseAltRules = Convert::ToBoolean( arg );
				}
				//team
				else if( stricmp(cmd,"Team")==0 )
				{
					int num = atoi(arg);
					TeamId id = TeamId::FromInt(num);
					team = new TeamSetup();
					challenge->m_teams[id] = team;
				}
				else if( stricmp(cmd,"Building")==0 )
				{
					int x = atoi(arg);
					arg = *it++;
					int y = atoi(arg);
					team->m_ownedBuildings.push_back( Point(x,y) );
				}
				//VictoryCondition
				else if( stricmp( cmd, "VicCondTakeTown" ) == 0 )
				{
					VictoryCondition cond;
					cond.m_condition = VictoryCondition::TAKE_SPECIFIC_CITY;
					cond.m_location.X = atoi(arg);
					arg = *it++;
					cond.m_location.Y = atoi(arg);
					team->m_victoryConditons.push_back( cond );
				}
				else if( stricmp( cmd, "VicCondHoldTown" ) == 0 )
				{
					VictoryCondition cond;
					cond.m_condition = VictoryCondition::HOLD_CITY_AT_END;
					cond.m_location.X = atoi(arg);
					arg = *it++;
					cond.m_location.Y = atoi(arg);
					team->m_victoryConditons.push_back( cond );
				}
				//player/AI
				else if( stricmp(cmd,"Player")==0 )
				{
					player = new PlayerSetup();
					// TODO: Better way to identity human player slots from AI slots?
					player->m_aiProfileId = -1;
					team->m_players.push_back( player );
				}
				else if( stricmp(cmd,"AI")==0 )
				{
					int id = atoi(arg);
					if( id >= 0 && id < AICharacterManager::GetCharacterCount() )
					{
						player = new PlayerSetup();
						player->m_aiProfileId = id;
						team->m_players.push_back( player );
					}
					else
					{
						ERROR( "AI character id out of range" );
					}
				}
				else if( stricmp(cmd,"Speed")==0 )
				{
					player->m_speed = atoi(arg);
				}
				else if( stricmp(cmd,"Armor")==0 )
				{
					player->m_armor = atoi(arg);
				}
				else if( stricmp(cmd,"Cannon")==0 )
				{
					player->m_cannon = atoi(arg);
				}
				else if( stricmp(cmd,"Pos")==0 )
				{
					int x = atoi(arg);
					arg = *it++;
					int y = atoi(arg);
					player->m_pos = Point(x,y);
				}
			}
		}
	}
}

bool AdventureClass::StartAdventure( int adventureIndex, int challengeIndex, int player_controller_index )
{
	bool bSuccess = false;
	ChallengeSetup * challenge = GetChallengeSetup( adventureIndex, challengeIndex );
	if( challenge == NULL )
	{
		return false;
	}

	//Purge All players from the game
	PlayerManager.Cleanup();

	// Start a single player session
	Game.SetStatus( GameClass::Lobby );
	Game.SetIsAdventure( true );
	Network.GetSession()->HostLocalGame();

	// Load the map
	MapId mapId = challenge->m_mapId;
	Router.ChangeMap( mapId );
	ASSERT( MapManager.IsLoaded(mapId) );
	const MapInfo *map_info = MapManager.Find(mapId);
	if (map_info == NULL)
	{
		return false;
	}
	Game.Settings.Initialize( mapId, map_info->GetMapFile() );
	Router.GameStart();

	// Create the human and AI players
	std::map<TeamId,TeamSetup*>::iterator team_it = challenge->m_teams.begin();
	for( ; team_it != challenge->m_teams.end(); team_it++ )
	{
		TeamId team_id = team_it->first;
		TeamSetup *team_setup = team_it->second;

		for( int i = 0; i < (int)team_setup->m_players.size(); i++ )
		{
			PlayerSetup *player_setup = team_setup->m_players[i];
			Player *player = NULL;
			int ai_profile = player_setup->m_aiProfileId;
			if( (ai_profile >= 0) && (ai_profile < AICharacterManager::GetCharacterCount() ) )
			{
				player = PlayerManager.NewPlayerAI( ai_profile, team_id );
			}
			else if( ai_profile == -1 )
			{
				// -1 ai profile means this is the human player slot
				PlayerController *controller = PlayerManager.GetController( player_controller_index );
				player = PlayerManager.NewPlayer( controller, team_id );
				ASSERT( player != NULL );
				ASSERT( PlayerManager.NumHumanPlayers() == 1 );

				TitleProfileSettings* profile = player->GetProfileSettings();
				bool tutorialEnabled = ( profile != NULL ) && ( !profile->GetTutorialBit( Tutorials_Enabled ) );
				SetTutorialEnabled( tutorialEnabled, player->GetPlayerId() );

				// Setting the lobby owner overwrites Game.Settings.  We don't
				// want that to happen in adventures, so we save off the
				// adventure settings before setting the lobby owner and
				// restore them after
				GameSettings adventure_settings = Game.Settings;
				Game.SetLobbyOwner( player->GetPlayerId() );
				Game.Settings = adventure_settings;
			}
			else
			{
				ERROR( "Invalid AI profile ID!" );
			}

			if( player != NULL )
			{
				// Players need to be activated before their upgrades can be set
				player->Activate();

				int speed = player_setup->m_speed;
				int cannon = player_setup->m_cannon;
				int armor = player_setup->m_armor;
				player->SetInitialUpgrades( speed, cannon, armor );
			}
		}

		for( int i = 0; i < (int)team_setup->m_ownedBuildings.size(); i++ )
		{
			Point pos = team_setup->m_ownedBuildings[i];
			BuildingFacet *building = EntityManager.FindBuilding( pos );
			if( building != NULL )
			{
				building->GetParent()->SetTeam( team_id );
			}
			else
			{
				ERROR( "No building at location (%d, %d)", pos.X, pos.Y );
			}
		}
	}

	if ( PlayerManager.NumHumanPlayers() < 1 )
	{
		ERROR( "No human player?" );
		return false;
	}

	// Add the players to the map
	PlayerList players = PlayerManager.GetPlayerList();
	FOREACH( PlayerList, players, it )
	{
		Player *player = *it;
		player->JoinMap();
	}

	Game.InitializeTeamCargo();

	m_CurrentAdventure = adventureIndex;
	m_CurrentChallenge = challengeIndex;

	return true;
}

bool AdventureClass::UseAltRules()
{
	int adventureID = GetCurrentAdventure();
	int challengeID = GetCurrentChallenge();
	ChallengeSetup * challenge = GetChallengeSetup( adventureID, challengeID );
	if( challenge )
	{
		return challenge->m_bUseAltRules;
	}

	return false;
}

bool AdventureClass::UpdateRules()
{

	int adventureID = GetCurrentAdventure();
	int challengeID = GetCurrentChallenge();
	ChallengeSetup * challenge = GetChallengeSetup( adventureID, challengeID );

	if( challenge )
	{
		if( challenge->m_bUseAltRules )
		{
			//loop over each team and see if they have won or lost.
			std::map<TeamId,TeamSetup*>::iterator teamIter = challenge->m_teams.begin();
			while( teamIter != challenge->m_teams.end() )
			{
				TeamId team_id = teamIter->first;
				TeamSetup *team_setup = teamIter->second;

				if( team_setup->m_victoryConditons.size() )
				{
					std::vector<VictoryCondition>::iterator victoryIter = team_setup->m_victoryConditons.begin();
					while( victoryIter != team_setup->m_victoryConditons.end() )
					{
						if( TestVictoryCondtion( team_id, team_setup, *victoryIter ) )
						{
							return true;
						}
						++victoryIter;
					}
				}
				++teamIter;
			}
		}
	}

	return false;// usual victory rules apply.
}

bool AdventureClass::TestVictoryCondtion( TeamId team_id, TeamSetup * team_setup, VictoryCondition & condition )
{
	switch( condition.m_condition )
	{
	case VictoryCondition::TAKE_SPECIFIC_CITY:
		{
			BuildingFacet *building = EntityManager.FindBuilding( condition.m_location );
			if( building != NULL )
			{
				if( building->GetParent()->GetTeam() == team_id )
				{
					//victory
					SetVictoryForTeam( team_id );
					return true;
				}
			}
			else
			{
				ERROR( "No building at location (%d, %d)", condition.m_location.X, condition.m_location.Y );
			}
		}
		break;
	case VictoryCondition::HOLD_CITY_AT_END:
		{
			if( ( Game.Settings.TimeLimit > 0 ) && ( Global.GetElapsedGameTime() >= Game.Settings.TimeLimit * 60 ) )
			{
				BuildingFacet *building = EntityManager.FindBuilding( condition.m_location );
				if( building != NULL )
				{
					if( building->GetParent()->GetTeam() == team_id )
					{
						//victory
						SetVictoryForTeam( team_id );
						return true;
					}
				}
				else
				{
					ERROR( "No building at location (%d, %d)", condition.m_location.X, condition.m_location.Y );
				}
			}
		}
	}
	return false;
}

void AdventureClass::SetVictoryForTeam( TeamId team_id )
{
	Router.SetWinner( team_id );
}

void SaveAdventureBit()
{
}

void AdventureClass::EndAdventure( Player * player, bool bVictorious )
{
	if( player != NULL && m_CurrentAdventure != -1 && m_CurrentChallenge != -1 )
	{
		if( bVictorious )
		{
			ChallengeSetup * challenge = GetChallengeSetup( m_CurrentAdventure, m_CurrentChallenge );
			TitleProfileSettings* prof = player->GetProfileSettings();
			if (prof != NULL)
			{
				// TCR #126 = Trial Version is not allowed to complete/save challenges.
				if (LicenseManager.GameIsFullVersion())
				{
					if (prof->GetAdventureBit(challenge->m_challengeIndex) == false)
					{
						XuiChooseAdventure::s_PlayEarnedAnimation = true;

						prof->SetAdventureBit( challenge->m_challengeIndex );
					}
				}

				ProfileSettings &settings = prof->GetProfileSettings();
				settings.m_hiddenStats.BeatAdventure();
			}

			//test for All easy beaten
			//test for all medium beaten
			//test for all easy to hard in adventure beaten.
			bool bAllEasyBeaten = true;
			bool bAllMediumBeaten = true;
			bool bAllHardBeaten = true;
			AdventureList::iterator advIt = Adventures.begin();
			while( advIt != Adventures.end() )
			{
				ChallengeList::iterator chalengeIt = advIt->second->m_challenges.begin();
				while( chalengeIt != advIt->second->m_challenges.end() )
				{
					if( chalengeIt->second->IsEasy() && ( ! prof->GetAdventureBit( chalengeIt->second->m_challengeIndex ) ) )
					{
						bAllEasyBeaten = false;
					}
					if( chalengeIt->second->IsMedium() && ( ! prof->GetAdventureBit( chalengeIt->second->m_challengeIndex ) ) )
					{
						bAllMediumBeaten = false;
					}
					if( chalengeIt->second->IsHard() && ( ! prof->GetAdventureBit( chalengeIt->second->m_challengeIndex ) ) )
					{
						bAllHardBeaten = false;
					}
					++chalengeIt;
				}
				++advIt;
			}
			if( bAllEasyBeaten )
			{
				player->AwardAchievement( Achievement::ChestOfRubies );
			}
			if( bAllMediumBeaten )
			{
				player->AwardAchievement( Achievement::PileOfEmeralds );
			}
			if( bAllHardBeaten )
			{
				player->AwardAchievement( Achievement::DiamondCollector );
			}
			if( bAllEasyBeaten && bAllMediumBeaten && bAllHardBeaten )
			{
				player->AwardAchievement( Achievement::FamilyJewels );
			}
		}
	}
}

void AdventureClass::CleanUp()
{
	m_CurrentAdventure = -1;
	m_CurrentChallenge = -1;
	Game.SetIsAdventure( false );
}