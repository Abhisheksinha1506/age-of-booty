#include "stdafx.h"
#include "Util\Parse.h"
#if defined(RUNTIME_TEXT_PARSER_ENABLED)
#include "Util\String.h"
#include "UI\StringTable.h"
#include "Player\PlayerManager.h"
#include "World\MapManager.h"
#include "World\MapFile.h"
#include "Network\NetSession.h"
#include "Live\Matchmaking.h"
#endif //RUNTIME_TEXT_PARSER_ENABLED

/* ---------- constants */

#if defined(RUNTIME_TEXT_PARSER_ENABLED)

#define INTERFACE_TEXT_PARSE_TAG_CHARACTER		L'#'
#define INTERFACE_TEXT_PARSE_TAG_STRING			L"#"

#endif //RUNTIME_TEXT_PARSER_ENABLED

/* ---------- structures */

#if defined(RUNTIME_TEXT_PARSER_ENABLED)

// parsedParameterToTextFunction prints some specific game data parameter into buffer, and returns the buffer
typedef WCHAR *(*parsedParameterToTextFunction)(WCHAR *buffer, long bufferChars);

struct TagParser
{
	const WCHAR *tagText;
	parsedParameterToTextFunction parser;
};

#endif //RUNTIME_TEXT_PARSER_ENABLED

/* ---------- macros */

#define INTERFACE_TEXT_PARSER(__value_string__, __parser__)	\
	{ INTERFACE_TEXT_PARSE_TAG_STRING __value_string__ , __parser__ }

/* ---------- private prototypes */

#if defined(RUNTIME_TEXT_PARSER_ENABLED)

static WCHAR *ParseGameStartStatusString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseGameStartCountdownTimerString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMatchTypeString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMatchmakingPlaylistNameString(WCHAR *buffer, long bufferSize);
static WCHAR *ParsePartyLeaderNameString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMapNameString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMapWidthTilesString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMapHeightTilesString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMapPirateLairCountString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMapStartingRumResourceCountString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMapStartingWoodResourceCountString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMapStartingGoldResourceCountString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMapTownCountString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseWinConditionTownCaptureCountString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseGameTimeLimitString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseGameTimeLimitMinutesString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseGameAccessModeString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseLobbySelectedPlayerName(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMapStartingShipCannon(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMapStartingShipArmor(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMapStartingShipSpeed(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMapStartingCrateCountString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMapStartingVillageCountString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMapStartingMerchantCountString(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMaximumShipUpgradeCount(WCHAR *buffer, long bufferSize);
static WCHAR *ParseMaximumTownUpgradeCount(WCHAR *buffer, long bufferSize);
static WCHAR *ParseGhostShipsEnabled(WCHAR *buffer, long bufferSize);
static WCHAR *ParsePilferyEnabled(WCHAR *buffer, long bufferSize);
static WCHAR *ParsePowderKegEnabled(WCHAR *buffer, long bufferSize);
static WCHAR *ParseWhirlpoolEnabled(WCHAR *buffer, long bufferSize);
static WCHAR *ParseSkyIndex(WCHAR *buffer, long bufferSize);
static WCHAR *ParseEOL(WCHAR *buffer, long bufferSize);

#endif //RUNTIME_TEXT_PARSER_ENABLED

/* ---------- globals */

#if defined(RUNTIME_TEXT_PARSER_ENABLED)

static const TagParser gInterfaceTagParser[]=
{
	INTERFACE_TEXT_PARSER(L"GameStartStatus", ParseGameStartStatusString),
	INTERFACE_TEXT_PARSER(L"CountdownTimer", ParseGameStartCountdownTimerString),
	INTERFACE_TEXT_PARSER(L"MatchType", ParseMatchTypeString),
	INTERFACE_TEXT_PARSER(L"PlaylistName", ParseMatchmakingPlaylistNameString),
	INTERFACE_TEXT_PARSER(L"PartyLeaderName", ParsePartyLeaderNameString),
	INTERFACE_TEXT_PARSER(L"MapName", ParseMapNameString),
	INTERFACE_TEXT_PARSER(L"MapWidth", ParseMapWidthTilesString),
	INTERFACE_TEXT_PARSER(L"MapHeight", ParseMapHeightTilesString),
	INTERFACE_TEXT_PARSER(L"PirateLairCount", ParseMapPirateLairCountString),
	INTERFACE_TEXT_PARSER(L"StartingRumCount", ParseMapStartingRumResourceCountString),
	INTERFACE_TEXT_PARSER(L"StartingWoodCount", ParseMapStartingWoodResourceCountString),
	INTERFACE_TEXT_PARSER(L"StartingGoldCount", ParseMapStartingGoldResourceCountString),
	INTERFACE_TEXT_PARSER(L"TownCount", ParseMapTownCountString),
	INTERFACE_TEXT_PARSER(L"WinConditionTownCaptureCount", ParseWinConditionTownCaptureCountString),
	INTERFACE_TEXT_PARSER(L"GameTimeLimitMinutes", ParseGameTimeLimitMinutesString), // must come before "GameTimeLimit"
	INTERFACE_TEXT_PARSER(L"GameTimeLimit", ParseGameTimeLimitString),
	INTERFACE_TEXT_PARSER(L"GameAccessSetting", ParseGameAccessModeString),
	INTERFACE_TEXT_PARSER(L"LobbySelectedPlayerName", ParseLobbySelectedPlayerName),
	INTERFACE_TEXT_PARSER(L"StartingShipCannon", ParseMapStartingShipCannon),
	INTERFACE_TEXT_PARSER(L"StartingShipArmor", ParseMapStartingShipArmor),
	INTERFACE_TEXT_PARSER(L"StartingShipSpeed", ParseMapStartingShipSpeed),
	INTERFACE_TEXT_PARSER(L"StartingCrateCount", ParseMapStartingCrateCountString),
	INTERFACE_TEXT_PARSER(L"StartingVillageCount", ParseMapStartingVillageCountString),
	INTERFACE_TEXT_PARSER(L"StartingMerchantCount", ParseMapStartingMerchantCountString),
	INTERFACE_TEXT_PARSER(L"MaximumShipUpgradeCount", ParseMaximumShipUpgradeCount),
	INTERFACE_TEXT_PARSER(L"MaximumTownUpgradeCount", ParseMaximumTownUpgradeCount),
	INTERFACE_TEXT_PARSER(L"GhostShipsEnabled", ParseGhostShipsEnabled),
	INTERFACE_TEXT_PARSER(L"PilferyEnabled", ParsePilferyEnabled),
	INTERFACE_TEXT_PARSER(L"PowderKegEnabled", ParsePowderKegEnabled),
	INTERFACE_TEXT_PARSER(L"WhirlpoolEnabled", ParseWhirlpoolEnabled),
	INTERFACE_TEXT_PARSER(L"SkyIndex", ParseSkyIndex),
	INTERFACE_TEXT_PARSER(L"EOL", ParseEOL),
};

#endif //RUNTIME_TEXT_PARSER_ENABLED

/* ---------- public code */

#if defined(RUNTIME_TEXT_PARSER_ENABLED)

// buffer == string to run through the parser
// bufferChars == maximum # of characters (not bytes) in buffer, including terminating null character
// returns: buffer
WCHAR *ParseInterfaceText(
	WCHAR *buffer,
	long bufferChars)
{
	assert(buffer!=NULL);
	assert(bufferChars>0);
	
	const WCHAR *parseStart= wcschr(buffer, INTERFACE_TEXT_PARSE_TAG_CHARACTER);
	long parserIndex= 0;
	
	// while this is a potentially parseable string, run this string through all the available text parsers
	while (parserIndex<countof(gInterfaceTagParser) && parseStart!=NULL)
	{
		WCHAR parserResultString[128];
		parserResultString[0]= L'\0';
		const WCHAR *searchString= gInterfaceTagParser[parserIndex].tagText;
		const WCHAR *replaceString= gInterfaceTagParser[parserIndex].parser(parserResultString, countof(parserResultString));
		long occurrences= StringSearchAndReplace(buffer, bufferChars, searchString, replaceString);
		
		parseStart= wcschr(parseStart, INTERFACE_TEXT_PARSE_TAG_CHARACTER);
		// if we parsed a tag, we may have inserted an earlier tag, so iterate over the list of parsers from the beginning
		parserIndex= (occurrences>0) ? 0 : parserIndex+1;
	}
	
	return buffer;
}

#endif //RUNTIME_TEXT_PARSER_ENABLED

//-----------------------------------------------------------------------------

namespace Parse
{
	StrList Split (char* line, int length, const char* spaces)
	{
		StrList words;
		if (line != NULL && spaces != NULL && *spaces != 0)
		{
			char* end = line+length;
			char* ptr = line;
			while (ptr < end)
			{
				while (*ptr)
				{
					if (strchr(spaces,*ptr) == NULL)
					{
						char* start = ptr;
						char* stop = strpbrk(start,spaces);
						int length = (stop != NULL) ? int(stop-start) : (int)strlen(start);
						start[length] = 0;
						words.push_back(start);
						ptr = start + length + 1;
						break;
					}
					++ptr;
				}
				if (*ptr == 0)
				{
					ptr = end;
				}
			}
		}
		return words;
	}

//-----------------------------------------------------------------------------

	void Replace(char* text, char old, char newValue)
	{
		if (text)
		{
			for(char* ptr = text; *ptr; ++ptr)
			{
				if (*ptr == old)
				{
					*ptr = newValue;
				}
			}
		}
	}
};

//-----------------------------------------------------------------------------

/* ---------- private code */

#if defined(RUNTIME_TEXT_PARSER_ENABLED)

static WCHAR *ParseGameStartStatusString(
	WCHAR *buffer,
	long bufferChars)
{
	GameLobby &lobby= GameLobby::Get();
	GameStartStatus status;
	bool readyToStart= lobby.GameCanStart(status);
	DWORD stringId= IDS_UNKNOWN;
	const WCHAR *formatString;
	
	switch (status)
	{
		case GameStartStatus::StartStatusOK: // the game can start
			if (Network.GetSession()->IsLive())
				stringId= IDS_GAME_START_STATUS_OK;
			else
				stringId= IDS_GAME_START_STATUS_OK_LOCAL;
			break;

		// these map directly to matchmaking status codes ---------------------
		case GameStartStatus::StartStatusMatchmakingNotStarted						:
		case GameStartStatus::StartStatusMatchmakingStarted							:
		case GameStartStatus::StartStatusMatchmakingSearch							:
		case GameStartStatus::StartStatusMatchmakingSearching						:
		case GameStartStatus::StartStatusMatchmakingJoin							:
		case GameStartStatus::StartStatusMatchmakingJoining							:
		case GameStartStatus::StartStatusMatchmakingCreatingClientSession			:
		case GameStartStatus::StartStatusMatchmakingJoinFailed						:
		case GameStartStatus::StartStatusMatchmakingHost							:
		case GameStartStatus::StartStatusMatchmakingHostGathering					:
		case GameStartStatus::StartStatusMatchmakingFailed							:
		case GameStartStatus::StartStatusErrorNoPlayers								:
			stringId = IDS_GAME_START_STATUS_LOOKING_FOR_MORE_PLAYERS;
			break;

		case GameStartStatus::StartStatusMatchmakingJoinSucceeded					:
		case GameStartStatus::StartStatusMatchmakingHostFull						:
			if( Matchmaking.IsGameFull() )
			{
				stringId = IDS_GAME_START_STATUS_SELECTING_MAP;
			}
			else
			{
				stringId = IDS_GAME_START_STATUS_LOOKING_FOR_MORE_PLAYERS;
			}
			break;

		case GameStartStatus::StartStatusMatchmakingHostWaitForArbitrationResponse	:
		case GameStartStatus::StartStatusMatchmakingHostWaitForArbitration			:
		case GameStartStatus::StartStatusMatchmakingHostCountdown					:
		case GameStartStatus::StartStatusMatchmakingStartArbitration				:
		case GameStartStatus::StartStatusMatchmakingWaitForArbitration				:
		case GameStartStatus::StartStatusMatchmakingWaitForGameStart				:
		case GameStartStatus::StartStatusMatchmakingClientInGame					:
		case GameStartStatus::StartStatusMatchmakingHostingGame						:
			stringId = IDS_GAME_START_STATUS_GETTING_READY_TO_START;
			break;

		case GameStartStatus::StartStatusMatchmakingFromPrivate						:
		case GameStartStatus::StartStatusMatchmakingMigrateParty					:
		case GameStartStatus::StartStatusMatchmakingSwitchSession					:
		case GameStartStatus::StartStatusMatchmakingSwitchSessionPart2				:
		case GameStartStatus::StartStatusMatchmakingWaitForParty					:
			stringId = IDS_GAME_START_STATUS_WAITING_FOR_MIGRATE;
			break;
		//---------------------------------------------------------------------

		case GameStartStatus::StartStatusErrorUnkown: stringId= IDS_GAME_START_STATUS_ERROR_UNKNOWN; break; // generic error starting the game
		case GameStartStatus::StartStatusErrorInvalidMap: stringId= IDS_GAME_START_STATUS_ERROR_INVALID_MAP; break; // bad map
		case GameStartStatus::StartStatusErrorInvalidTeams: stringId= IDS_GAME_START_STATUS_ERROR_INVALID_TEAMS; break; // bad team configuration
		case GameStartStatus::StartStatusWaitingForLeader: stringId= IDS_GAME_START_STATUS_WAITING_FOR_LEADER; break; // the local box is not the session leader, you're waiting on him
		default: WARNING("unhandled game start status code"); break;
	}
	
	formatString= StringTable::Lookup(stringId);
	if (formatString!=NULL)
	{
		wcsncpy_s(buffer, bufferChars, formatString, _TRUNCATE);
	}
	
	return buffer;
}

static WCHAR *ParseGameStartCountdownTimerString(
	WCHAR *buffer,
	long bufferSize)
{
	if (Matchmaking.IsStarted())
	{
		const WCHAR *formatString= StringTable::Lookup(IDS_MATCHMAKING_COUNTDOWN_TIMER_FORMAT);
		long seconds= Matchmaking.GetCountdownTimerSeconds();
		
		if (formatString!=NULL)
		{
			wsnzprintf(buffer, bufferSize, formatString, seconds);
		}
	}
	
	return buffer;
}

static WCHAR *ParseMatchTypeString(
	WCHAR *buffer,
	long bufferSize)
{
	NetSession *session= Network.GetSession();
	DWORD stringId= IDS_UNKNOWN;
	const WCHAR *formatString;
	
	if (session!=NULL)
	{
		if (session->IsLocal())
		{
			stringId= IDS_MATCH_TYPE_LOCAL;
		}
		else if (session->IsSysLink())
		{
			stringId= IDS_MATCH_TYPE_SYSTEM_LINK;
		}
		else if (Matchmaking.IsStarted())
		{
			if (Matchmaking.IsRanked())
			{
				stringId= IDS_MATCH_TYPE_LIVE_RANKED_MATCH;
			}
			else
			{
				stringId= IDS_MATCH_TYPE_LIVE_UNRANKED_MATCH;
			}
		}
		else if (session->IsLive())
		{
			stringId= IDS_MATCH_TYPE_LIVE_PRIVATE_MATCH;
		}
		else
		{
			WARNING( "Unknown match type!" );
		}
	}
	
	formatString= StringTable::Lookup(stringId);
	if (formatString!=NULL)
	{
		wcsncpy_s(buffer, bufferSize, formatString, _TRUNCATE);
	}
	
	return buffer;
}

static WCHAR *ParseMatchmakingPlaylistNameString(
	WCHAR *buffer,
	long bufferSize)
{
	MatchType playlistType= Matchmaking.GetRequestedMatchType();
	const WCHAR *formatString;
	DWORD stringId;
	
	switch (playlistType)
	{
		case MatchType::None: stringId= IDS_UNKNOWN; break;
		case MatchType::Any: stringId= IDS_MenuItemLabelQuickMatch; break;
		case MatchType::_2v2: stringId= IDS_MenuItemLabel2v2; break;
		case MatchType::_3v3: stringId= IDS_MenuItemLabel3v3; break;
		case MatchType::_4v4: stringId= IDS_MenuItemLabel4v4; break;
		case MatchType::_2v2v2v2: stringId= IDS_MenuItemLabel2v2v2v2; break;
		default: stringId= IDS_UNKNOWN; break;
	}
	
	formatString= StringTable::Lookup(stringId);
	
	if (formatString!=NULL)
	{
		wcsncpy_s(buffer, bufferSize, formatString, _TRUNCATE);
	}
	
	return buffer;
}

static WCHAR *ParsePartyLeaderNameString(
	WCHAR *buffer,
	long bufferSize)
{
	PlayerList playerList= PlayerManager.GetPlayerList();
	GameLobby &lobby= GameLobby::Get();
	
	FOREACH(PlayerList, playerList, iterator)
    {
		Player *player= *iterator;
		PlayerId pid= player->GetPlayerId();
		
		if (lobby.PlayerIsHost(pid))
		{
			wcsncpy_s(buffer, bufferSize, player->GetGamerTag(), _TRUNCATE);
			break;
		}
    }
	
	return buffer;
}

static WCHAR *ParseMapNameString(
	WCHAR *buffer,
	long bufferSize)
{
	const MapInfo *mapInfo= MapManager.Find(Game.Settings.Map);
	
	if (mapInfo!=NULL)
	{
		wcsncpy_s(buffer, bufferSize, mapInfo->GetName(), _TRUNCATE);
	}
	
	return buffer;
}

static WCHAR *ParseMapWidthTilesString(
	WCHAR *buffer,
	long bufferChars)
{
	const MapInfo *mapInfo= MapManager.Find(Game.Settings.Map);
	if (mapInfo!=NULL)
	{
		const MapFile &mapFile= mapInfo->GetMapFile();
		_itow_s( mapFile.m_header.Width(), buffer, bufferChars, 10 );
	}
	return buffer;
}

static WCHAR *ParseMapHeightTilesString(
	WCHAR *buffer,
	long bufferChars)
{
	const MapInfo *mapInfo= MapManager.Find(Game.Settings.Map);
	if (mapInfo!=NULL)
	{
		const MapFile &mapFile= mapInfo->GetMapFile();
		_itow_s( mapFile.m_header.Height(), buffer, bufferChars, 10 );
	}
	return buffer;
}

static WCHAR *ParseMapPirateLairCountString(
	WCHAR *buffer,
	long bufferChars)
{
	const MapInfo *mapInfo= MapManager.Find(Game.Settings.Map);
	if (mapInfo!=NULL)
	{
		const MapFile &mapFile= mapInfo->GetMapFile();
		_itow_s( mapFile.m_header.NumLairs(), buffer, bufferChars, 10 );
	}
	return buffer;
}

static WCHAR *ParseMapStartingRumResourceCountString(
	WCHAR *buffer,
	long bufferChars)
{
	GameSettings &settings= Game.Settings;
	_itow_s( settings.Rum, buffer, bufferChars, 10 );
	return buffer;
}

static WCHAR *ParseMapStartingWoodResourceCountString(
	WCHAR *buffer,
	long bufferChars)
{
	GameSettings &settings= Game.Settings;
	_itow_s( settings.Wood, buffer, bufferChars, 10 );
	return buffer;
}

static WCHAR *ParseMapStartingGoldResourceCountString(
	WCHAR *buffer,
	long bufferChars)
{
	GameSettings &settings= Game.Settings;
	_itow_s( settings.Gold, buffer, bufferChars, 10 );
	return buffer;
}

static WCHAR *ParseMapTownCountString(
	WCHAR *buffer,
	long bufferChars)
{
	const MapInfo *mapInfo= MapManager.Find(Game.Settings.Map);
	if (mapInfo!=NULL)
	{
		const MapFile &mapFile= mapInfo->GetMapFile();
		_itow_s( mapFile.m_header.NumTowns(), buffer, bufferChars, 10 );
	}
	return buffer;
}

static WCHAR *ParseWinConditionTownCaptureCountString(
	WCHAR *buffer,
	long bufferChars)
{
	GameSettings &settings= Game.Settings;
	_itow_s( settings.TownPoints, buffer, bufferChars, 10 );
	return buffer;
}

static WCHAR *ParseGameTimeLimitString(
	WCHAR *buffer,
	long bufferChars)
{
	GameSettings &settings= Game.Settings;
	DWORD stringId= (settings.TimeLimit>0) ? IDS_GAME_TIME_LIMIT_FORMAT : IDS_GAME_TIME_UNLIMITED_FORMAT;
	const WCHAR *formatString= StringTable::Lookup(stringId);
	
	if (formatString!=NULL)
	{
		wcsncpy_s(buffer, bufferChars, formatString, _TRUNCATE);
	}
	
	return buffer;
}

static WCHAR *ParseGameTimeLimitMinutesString(
	WCHAR *buffer,
	long bufferChars)
{
	GameSettings &settings= Game.Settings;
	_itow_s( settings.TimeLimit, buffer, bufferChars, 10 );
	return buffer;
}

static WCHAR *ParseGameAccessModeString(
	WCHAR *buffer,
	long bufferChars)
{
	NetSession *session= Network.GetSession();
	DWORD stringId= IDS_UNKNOWN;
	const WCHAR *formatString;
	
	if (session!=NULL)
	{
		switch (session->GetAccess())
		{
			case SessionAccess::OPEN: stringId= IDS_ACCESS_OPEN; break;
			case SessionAccess::FRIENDS_ONLY: stringId= IDS_ACCESS_FRIENDS_ONLY; break;
			case SessionAccess::INVITE_ONLY: stringId= IDS_ACCESS_INVITE_ONLY; break;
			case SessionAccess::CLOSED: stringId= IDS_ACCESS_CLOSED; break;
		}
	}
	
	formatString= StringTable::Lookup(stringId);
	if (formatString!=NULL)
	{
		wcsncpy_s(buffer, bufferChars, formatString, _TRUNCATE);
	}
	
	return buffer;
}

static WCHAR *ParseLobbySelectedPlayerName(
	WCHAR *buffer,
	long bufferChars)
{
	PlayerId pid= GameLobby::Get().GetSelectedPlayer();
	Player *player= PlayerManager.FindPlayer(pid);
	
	if (player!=NULL)
	{
		wcsncpy_s(buffer, bufferChars, player->GetGamerTag(), _TRUNCATE);
	}
	
	return buffer;
}

static WCHAR *ParseMapStartingShipCannon(
	WCHAR *buffer,
	long bufferSize)
{
	GameSettings &settings= Game.Settings;
	
	_itow_s(settings.InitialCannons, buffer, bufferSize, 10 );
	
	return buffer;
}

static WCHAR *ParseMapStartingShipArmor(
	WCHAR *buffer,
	long bufferSize)
{
	GameSettings &settings= Game.Settings;
	
	_itow_s(settings.InitialArmor, buffer, bufferSize, 10 );
	
	return buffer;
}

static WCHAR *ParseMapStartingShipSpeed(
	WCHAR *buffer,
	long bufferSize)
{
	GameSettings &settings= Game.Settings;
	
	_itow_s(settings.InitialSpeed, buffer, bufferSize, 10 );
	
	return buffer;
}

static WCHAR *ParseMapStartingCrateCountString(
	WCHAR *buffer,
	long bufferSize)
{
	GameSettings &settings= Game.Settings;
	
	_itow_s(settings.SpawnCrates, buffer, bufferSize, 10 );
	
	return buffer;
}

static WCHAR *ParseMapStartingVillageCountString(
	WCHAR *buffer,
	long bufferSize)
{
	GameSettings &settings= Game.Settings;
	
	_itow_s(settings.SpawnVillages, buffer, bufferSize, 10 );
	
	return buffer;
}

static WCHAR *ParseMapStartingMerchantCountString(
	WCHAR *buffer,
	long bufferSize)
{
	GameSettings &settings= Game.Settings;
	
	_itow_s(settings.SpawnFrigates, buffer, bufferSize, 10 );
	
	return buffer;
}

static WCHAR *ParseMaximumShipUpgradeCount(
	WCHAR *buffer,
	long bufferSize)
{
	GameSettings &settings= Game.Settings;
	
	_itow_s(settings.MaxShipUpgrades, buffer, bufferSize, 10 );
	
	return buffer;
}

static WCHAR *ParseMaximumTownUpgradeCount(
	WCHAR *buffer,
	long bufferSize)
{
	GameSettings &settings= Game.Settings;
	
	_itow_s(settings.MaxTownUpgrades, buffer, bufferSize, 10 );
	
	return buffer;
}

static WCHAR *ParseGhostShipsEnabled(
	WCHAR *buffer,
	long bufferSize)
{
	GameSettings &settings= Game.Settings;
	const WCHAR *formatString;
	
	if (settings.GhostShip)
	{
		formatString= StringTable::Lookup(IDS_ON);
	}
	else
	{
		formatString= StringTable::Lookup(IDS_OFF);
	}
	
	if (formatString!=NULL)
	{
		wcsncpy_s(buffer, bufferSize, formatString, _TRUNCATE);
	}
	
	return buffer;
}

static WCHAR *ParsePilferyEnabled(
	WCHAR *buffer,
	long bufferSize)
{
	GameSettings &settings= Game.Settings;
	const WCHAR *formatString;
	
	if (settings.Pilfery)
	{
		formatString= StringTable::Lookup(IDS_ON);
	}
	else
	{
		formatString= StringTable::Lookup(IDS_OFF);
	}
	
	if (formatString!=NULL)
	{
		wcsncpy_s(buffer, bufferSize, formatString, _TRUNCATE);
	}
	
	return buffer;
}

static WCHAR *ParsePowderKegEnabled(
	WCHAR *buffer,
	long bufferSize)
{
	GameSettings &settings= Game.Settings;
	const WCHAR *formatString;
	
	if (settings.PowderKeg)
	{
		formatString= StringTable::Lookup(IDS_ON);
	}
	else
	{
		formatString= StringTable::Lookup(IDS_OFF);
	}
	
	if (formatString!=NULL)
	{
		wcsncpy_s(buffer, bufferSize, formatString, _TRUNCATE);
	}
	
	return buffer;
}

static WCHAR *ParseWhirlpoolEnabled(
	WCHAR *buffer,
	long bufferSize)
{
	GameSettings &settings= Game.Settings;
	const WCHAR *formatString;
	
	if (settings.Whirlpool)
	{
		formatString= StringTable::Lookup(IDS_ON);
	}
	else
	{
		formatString= StringTable::Lookup(IDS_OFF);
	}
	
	if (formatString!=NULL)
	{
		wcsncpy_s(buffer, bufferSize, formatString, _TRUNCATE);
	}
	
	return buffer;
}

static WCHAR *ParseSkyIndex(
	WCHAR *buffer,
	long bufferSize)
{
	GameSettings &settings= Game.Settings;
	
	_itow_s(settings.SkyIndex, buffer, bufferSize, 10 );
	
	return buffer;
}

static WCHAR *ParseEOL(
	WCHAR *buffer,
	long bufferSize)
{
	wcsncpy_s(buffer, bufferSize, L"\r\n", _TRUNCATE);
	
	return buffer;
}

#endif //RUNTIME_TEXT_PARSER_ENABLED
