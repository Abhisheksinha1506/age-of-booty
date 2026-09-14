#include "stdafx.h"
#include "MatchmakingConfig.h"
#include "Util\Timing.h"
#include "Util\Parse.h"
#include "Live\Storage.h"
#include "Network\SignIn.h"

MatchmakingConfigClass MatchmakingConfig;
#define XC_LANGUAGE_NONE 0x00

struct InitStateEnum
{
	enum Enum
	{
		Uninitialized,
		ReadingFromStorage,
		InitComplete,
	};
};
typedef InitStateEnum::Enum InitState;

static InitState m_state = InitState::Uninitialized;

//-----------------------------------------------------------------------------

QuickmatchOptions::QuickmatchOptions()
{
	GameCountdownTimer = 10.9f;	// how long is the countdown to start after finding enough players
	DesperationTimer = 180.0f;	// search for 3 min before offering to expand search
	TryJoinTimeout = 1.0;	// wait a second for a join request response
	MinHostingTime = 150.0;	// Minimum amount of time to spend as host
	MaxHostingTime = 300.0;	// Maximum time to spend as host
	PartyWaitTime = 300.0f;	// Max time to spend waiting for party to follow me

	// Ignore condition if value is <= 0
	JoinFailuresBeforeHosting = 10;
	JoinTimeoutsBeforeHosting = 5;
	JoinRejectionsBeforeHosting = -1;

	ArbitrationConfirmationTimeout = 10.0f;	// how long server waits for response to SignalStartArbitration

	SelectingMapDelayWithNewPlayers = 2.0f;
	SelectingMapDelayForEstablishedGroup = 10.0f;

	MinTimeToDissolveRandomHost = 120;	// Dissolve 0% full host after this many seconds
	MaxTimeToDissolveRandomHost = 300;	// Dissolve 100% full host after this many seconds
}

//-----------------------------------------------------------------------------

PlaylistEntry::PlaylistEntry()
{
	m_mapId = MapId::Invalid;
	m_weight = 1.0f;
}

//-----------------------------------------------------------------------------

MatchmakingConfigClass::MatchmakingConfigClass()
{
	m_rawData = NULL;
	m_useLocalConfigFile = false;	// by default we use the file from live

	// Set up callback timer for initialization (reads config file from Xbox Live)
	Functor<MatchmakingConfigClass> func(this, &MatchmakingConfigClass::Update);
	Timing.FivePerSecond.Request( func );
}


MatchmakingConfigClass::~MatchmakingConfigClass()
{
}


QuickmatchOptions MatchmakingConfigClass::GetOptions()
{
	NatTypeEnum::Enum type = Network.GetNatType();
	return m_natToOptions[type];
}


PlaylistEntry MatchmakingConfigClass::GetNextPlaylistEntry( MatchType matchType, MapId mapToIgnore )
{
	ASSERT( m_state == InitState::InitComplete );
	if( m_state != InitState::InitComplete )
	{
		return PlaylistEntry();
	}

	float total_weight = 0.0f;
	Playlist &playlist = m_matchPlaylists[ matchType ];
	for( int i = 0; i < (int)playlist.m_entries.size(); i++ )
	{
		PlaylistEntry entry = playlist.m_entries[i];
		float effective_weight = 0.0f;
		// Only give weights to maps we have loaded
		// This prevents servers from selecting DLC maps they haven't downloaded yet
		if( (entry.m_mapId != mapToIgnore) && MapManager.Verify(entry.m_mapId) )
		{
			effective_weight = entry.m_weight;
		}
		total_weight += effective_weight;
	}
	float rand = Global.Random.NextFloat( total_weight );
	for( int i = 0; i < (int)playlist.m_entries.size(); i++ )
	{
		PlaylistEntry entry = playlist.m_entries[i];
		float effective_weight = 0.0f;
		// Only give weights to maps we have loaded
		// This prevents servers from selecting DLC maps they haven't downloaded yet
		if( (entry.m_mapId != mapToIgnore) && MapManager.Verify(entry.m_mapId) )
		{
			effective_weight = entry.m_weight;
		}
		rand -= effective_weight;
		if( rand <= 0.0f )
		{
			return playlist.m_entries[i];
		}
	}

	ERROR( "Error picking map" );
	PlaylistEntry fallback_entry;
	fallback_entry.m_mapId = MapManager.GetDefaultMap();
	fallback_entry.m_weight = 1.0f;
	if (!playlist.m_entries.empty())
	{
		fallback_entry = playlist.m_entries[0];
	}
	return fallback_entry;
}

//-----------------------------------------------------------------------------

MatchType MatchmakingConfigClass::GetMatchTypeToHostForGroup( int groupSize )
{
	ASSERT( m_state == InitState::InitComplete );
	if( m_state != InitState::InitComplete )
	{
		return MatchType::None;
	}

	float total_weight = 0.0f;
	{
		FOREACH( MatchPlaylists, m_matchPlaylists, it )
		{
			Playlist &playlist = it->second;
			total_weight += playlist.m_groupHostWeight[ groupSize ];
		}
	}
	float rand = Global.Random.NextFloat( total_weight );
	{
		FOREACH( MatchPlaylists, m_matchPlaylists, it )
		{
			Playlist &playlist = it->second;
			float weight = playlist.m_groupHostWeight[ groupSize ];
			rand -= weight;
			if( rand <= 0.0f )
			{
				return it->first;
			}
		}
	}
	ERROR( "Unable to find a match type from group weights" );
	return MatchType::None;
}

//-----------------------------------------------------------------------------

MatchTypeVector MatchmakingConfigClass::GetSupportedMatchTypes()
{
	MatchTypeVector supported;
	supported.push_back( MatchType::Any );

//#ifndef GAMESPY_BETA_BUILD
	FOREACH( MatchPlaylists, m_matchPlaylists, it )
	{
		supported.push_back( it->first );
	}
//#endif

	return supported;
}

float MatchmakingConfigClass::GetBreakApartTimeForPercentFull( float gamePercentFull )
{
	ASSERT( gamePercentFull >= 0.0f && gamePercentFull <= 1.0f );
	gamePercentFull = Math::Clamp(gamePercentFull, 0.0f, 1.0f);

	QuickmatchOptions options = GetOptions();
	float min_wait = options.MinTimeToDissolveRandomHost;
	float max_wait = options.MaxTimeToDissolveRandomHost;
	return Math::Lerp( min_wait, max_wait, gamePercentFull );
}

bool MatchmakingConfigClass::IsInitComplete()
{
	return (m_state == InitState::InitComplete);
}

//-----------------------------------------------------------------------------
// private functions
//-----------------------------------------------------------------------------

void MatchmakingConfigClass::Update()
{
	switch( m_state )
	{
		case InitState::Uninitialized:
		{
			// TODO: Replace this temp method of checking if MapManager is done
			//       loading maps with a more proper way once the new loading
			//       code is checked in
			if (MapManager.NumMaps() == 0)
			{
				break;
			}

			bool all_loaded = true;
			MapInfoList all_maps = MapManager.GetMaps();
			FOREACH( MapInfoList, all_maps, it )
			{
				MapInfo *info = *it;
				if(!info->IsValid())
				{
					all_loaded = false;
					break;
				}
			}
			if (all_loaded == false)
			{
				break;
			}

			// If m_rawData is null here, we haven't read the local config
			if (m_rawData == NULL)
			{
				// Parse the local MatchmakingConfig.txt and use it
				// until we download a newer version from LIVE
				DWORD size = 0;
				if( FilePreloader.GetFileInfo( MATCHMAKING_CONFIG_FILE, &m_rawData, &size ) == false )
				{
					Global.DirtyDiscError();
				}
				ProcessFile( m_rawData, size );
			}
			m_state = InitState::ReadingFromStorage;

			// We can only perform Storage operations if GetProgress returns 1.0f
			if( Storage.GetProgress() == 1.0f )
			{
				// Find a LIVE enabled profile that is not a guest
				// Guests are not allowed to read title storage files
				DWORD user = UserManager.FirstLiveNonGuest();
				if( user < XUSER_MAX_COUNT )
				{
					if( Storage.AreTitleStorageFileSizesLoaded() )
					{
						XSTORAGE_DOWNLOAD_TO_MEMORY_RESULTS results = Storage.GetReadResults();
						// We've already looked at title storage for file sizes, we can now read files
						XSTORAGE_FILE_INFO file_info;
						HRESULT hr = Storage.GetTitleStorageFileInfo( user, L"MatchmakingConfig.txt", &file_info );
						int size = file_info.dwInstalledSize;
						if( hr == S_OK && size > 0 )
						{
							ASSERT( m_rawData != NULL );
							if (m_rawData != NULL)
							{
								delete m_rawData;
							}
							m_rawData = new char[size];
							hr = Storage.ReadFromTitleStorage( user, L"MatchmakingConfig.txt", size, (BYTE*)m_rawData );
							ASSERT( hr == ERROR_IO_PENDING );
							m_state = InitState::ReadingFromStorage;
						}
						else
						{
							ERROR( "Problem getting file size from server" );
						}
					}
					else
					{
						// Enumerate title storage to see what files are there
						HRESULT hr = Storage.LoadFileSizesFromTitleStorage( user );
						ASSERT( hr == ERROR_IO_PENDING );
					}
				}
			}
			break;
		}

		case InitState::ReadingFromStorage:
		{
			if( Storage.GetProgress() == 1.0f )
			{
				XSTORAGE_DOWNLOAD_TO_MEMORY_RESULTS results = Storage.GetReadResults();
				DWORD size = results.dwBytesTotal;

			// HACK, we've already processed it
				if( 0 )//m_useLocalConfigFile == false )
				{
					// Parse the config file we pulled down from Live
					ProcessFile( m_rawData, size );
				}

				delete m_rawData;
				m_rawData = NULL;


				Debug::Print( "MatchmakingConfig.txt processed\n" );
				Functor<MatchmakingConfigClass> func(this, &MatchmakingConfigClass::Update);
				Timing.FivePerSecond.Cancel( func );

				m_state = InitState::InitComplete;
			}
			break;
		}

		case InitState::InitComplete:
		{
			break;
		}
	}
}

//-----------------------------------------------------------------------------

const WCHAR* MatchmakingConfigClass::GetMessageOfTheDay()
{
	const WCHAR *message = NULL;
	DWORD lang = XGetLanguage();
	if( m_dailyMessages.find(lang) == m_dailyMessages.end() )
	{
		lang = XC_LANGUAGE_ENGLISH;
	}
	message = m_dailyMessages[lang].message;
	return message;
}

//-----------------------------------------------------------------------------

void MatchmakingConfigClass::ProcessFile( const char* data, int dataSize )
{
	m_natToOptions.clear();
	m_matchPlaylists.clear();
	m_dailyMessages.clear();

	QuickmatchOptions *options = NULL;
	Playlist *playlist = NULL;
	PlaylistEntry *playlist_entry = NULL;
	MatchType match_type = MatchType::None;
	DWORD message_language = XC_LANGUAGE_NONE;

	int index = 0;
	const int LEN = 1024;
	char line[LEN];
	char raw_line[LEN];
	while( index < dataSize )
	{
		int i = 0;
		while( (i < LEN - 2) && (index < dataSize) && (data[index] != '\r') && (data[index] != '\n') )
		{	// copy one line of text into 'line'
			line[i++] = data[index++];
		}
		while( (index < dataSize) && ((data[index] == '\r') || (data[index] == '\n')) )
		{	// move index to beginning of next line
			index++;
		}
		line[i] = 0;	// add null terminator to line

		StripWhitespace( line, sizeof(line), line );
		strcpy( raw_line, line );
		if (line[0])
		{
			if (line[0] == '/' && line[1] == '/')
			{
				continue; // ignore comment lines
			}

			Parse::StrList words = Parse::Split(line, LEN, " \t,");

			Parse::StrList::iterator it = words.begin();
			if( it != words.end() )
			{
				const char* cmd = *it;
				++it;

				const char* arg = (it != words.end()) ? *it++ : "";

				// skip equal symbols
				if (arg[0] == '=')
				{
					arg = *it++;
				}

				if( stricmp(cmd,"UseLocalConfigFile")==0 )
				{
					if( stricmp(arg,"true")==0 )
					{
						m_useLocalConfigFile = true;
					}
				}
				else if( stricmp(cmd,"QuickmatchOptions")==0 )
				{
					NatTypeEnum::Enum nat = NatTypeEnum::Enum::Invalid;
					if( stricmp(arg,"OpenNat")==0 )
						nat = NatTypeEnum::Enum::Open;
					else if( stricmp(arg,"ModerateNat")==0 )
						nat = NatTypeEnum::Enum::Moderate;
					else if( stricmp(arg,"StrictNat")==0 )
						nat = NatTypeEnum::Enum::Strict;

					ASSERT( nat != NatTypeEnum::Enum::Invalid );
					
					options = &m_natToOptions[ nat ];
				}
				else if( stricmp(cmd,"GameCountdownTimer")==0 )
				{
					options->GameCountdownTimer = Convert::ToFloat( arg );
				}
				else if( stricmp(cmd,"DesperationTimer")==0 )
				{
					options->DesperationTimer = Convert::ToFloat( arg );
				}
				else if( stricmp(cmd,"TryJoinTimeout")==0 )
				{
					options->TryJoinTimeout = Convert::ToFloat( arg );// * 10.0f;	// HACK
				}
				else if( stricmp(cmd,"MinHostingTime")==0 )
				{
					options->MinHostingTime = Convert::ToFloat( arg );// * 10.0f;	// HACK
				}
				else if( stricmp(cmd,"MaxHostingTime")==0 )
				{
					options->MaxHostingTime = Convert::ToFloat( arg );// * 10.0f;	// HACK
				}
				else if( stricmp(cmd,"PartyWaitTime")==0 )
				{
					options->PartyWaitTime = Convert::ToFloat( arg );// * 10.0f;	// HACK
				}
				else if( stricmp(cmd,"JoinFailuresBeforeHosting")==0 )
				{
					options->JoinFailuresBeforeHosting = Convert::ToInt( arg );
				}
				else if( stricmp(cmd,"JoinTimeoutsBeforeHosting")==0 )
				{
					options->JoinTimeoutsBeforeHosting = Convert::ToInt( arg );
				}
				else if( stricmp(cmd,"JoinRejectionsBeforeHosting")==0 )
				{
					options->JoinRejectionsBeforeHosting = Convert::ToInt( arg );
				}
				else if( stricmp(cmd,"ArbitrationConfirmationTimeout")==0 )
				{
					options->ArbitrationConfirmationTimeout = Convert::ToFloat( arg );
				}
				else if( stricmp(cmd,"SelectingMapDelayWithNewPlayers")==0 )
				{
					options->SelectingMapDelayWithNewPlayers = Convert::ToFloat( arg );
				}
				else if( stricmp(cmd,"SelectingMapDelayForEstablishedGroup")==0 )
				{
					options->SelectingMapDelayForEstablishedGroup = Convert::ToFloat( arg );
				}
				else if( stricmp(cmd,"MinTimeToDissolveRandomHost")==0 )
				{
					options->MinTimeToDissolveRandomHost = Convert::ToFloat( arg );
				}
				else if( stricmp(cmd,"MaxTimeToDissolveRandomHost")==0 )
				{
					options->MaxTimeToDissolveRandomHost = Convert::ToFloat( arg );
				}
				else if( stricmp(cmd,"Playlist")==0 )
				{
					if( stricmp(arg,"2v2")==0 )
						match_type = MatchType::_2v2;
					else if( stricmp(arg,"3v3")==0 )
						match_type = MatchType::_3v3;
					else if( stricmp(arg,"4v4")==0 )
						match_type = MatchType::_4v4;
					else if( stricmp(arg,"2v2v2v2")==0 )
						match_type = MatchType::_2v2v2v2;

					ASSERT( match_type != MatchType::None );
					if( match_type != MatchType::None )
					{
						playlist = &m_matchPlaylists[ match_type ];
					}
				}
				else if( stricmp(cmd,"Enabled")==0 )
				{
					if( stricmp(arg,"true")==0 )
					{
						// Do nothing if Enabled is set to true
					}
					else
					{
						ASSERT_MESSAGE( stricmp(arg,"false")==0, "true and false are the only values we should see here" );
						m_matchPlaylists.erase( match_type );
						playlist = NULL;
					}
				}
				else if( stricmp(cmd,"GroupHostWeight")==0 )
				{
					if( playlist != NULL )
					{
						int group_size = Convert::ToInt( arg );
						arg = *it++;
						float weight = Convert::ToFloat( arg );
						playlist->m_groupHostWeight[ group_size ] = weight;
					}
				}
				else if( stricmp(cmd,"Map")==0 )
				{
					if( playlist != NULL )
					{
						MapId id = MapId::Invalid;

						const MapInfo *info = NULL;
						if (!id.IsValid())
						{
							// If MapId in file is invalid, search for filename
							arg = *it++;
							info = MapManager.FindByName( arg ); // only finds official maps
							if (info != NULL)
							{
								id = info->GetId();
							}
						}

						if( MapManager.Find(id) == NULL )
						{
							// If we couldn't find the map show error message
							ERROR( "Map (%s) is in playlist but can't be found!", arg );
							playlist_entry = NULL;
						}
						else
						{
							playlist->m_entries.push_back( PlaylistEntry() );
							playlist_entry = &playlist->m_entries.back();

							playlist_entry->m_mapId = id;
						}
					}
				}
				else if( stricmp(cmd,"Weight")==0 )
				{
					if( playlist_entry != NULL )
					{
						playlist_entry->m_weight = Convert::ToFloat( arg );
					}
				}
				else if( stricmp(cmd,"Language")==0 )
				{
					if( stricmp(arg,"en-en")==0 )
					{
						message_language = XC_LANGUAGE_ENGLISH;
					}
					else if( stricmp(arg,"de-de")==0 )
					{
						message_language = XC_LANGUAGE_GERMAN;
					}
					else if( stricmp(arg,"fr-fr")==0 )
					{
						message_language = XC_LANGUAGE_FRENCH;
					}
					else if( stricmp(arg,"es-es")==0 )
					{
						message_language = XC_LANGUAGE_SPANISH;
					}
					else if( stricmp(arg,"it-it")==0 )
					{
						message_language = XC_LANGUAGE_ITALIAN;
					}
					else
					{
						ERROR( "Unknown language (%s) in matchmaking config file", arg );
						message_language = XC_LANGUAGE_NONE;
					}
				}
				else if( stricmp(cmd,"Message")==0 )
				{
					SYSTEMTIME sys_time_now;
					GetLocalTime( &sys_time_now );
					FILETIME file_time_now;
					SystemTimeToFileTime( &sys_time_now, &file_time_now );
					ULARGE_INTEGER now;
					now.HighPart = file_time_now.dwHighDateTime;
					now.LowPart = file_time_now.dwLowDateTime;

					SYSTEMTIME time;
					ZeroMemory( &time, sizeof(time) );
					time.wYear = 2000;
					time.wMonth = 1;
					time.wDay = 1;

					if( arg[0] != '"' )
					{
						time.wYear = Convert::ToInt(arg);
						arg = *it++;
					}
					if( arg[0] != '"' )
					{
						time.wMonth = Convert::ToInt(arg);
						arg = *it++;
					}
					if( arg[0] != '"' )
					{
						time.wDay = Convert::ToInt(arg);
						arg = *it++;
					}
					if( arg[0] != '"' )
					{
						time.wHour = Convert::ToInt(arg);
						arg = *it++;
					}
					if( arg[0] != '"' )
					{
						time.wMinute = Convert::ToInt(arg);
						arg = *it++;
					}
					if( arg[0] != '"' )
					{
						time.wSecond = Convert::ToInt(arg);
						arg = *it++;
					}

					FILETIME message_file_time;
					BOOL okay = SystemTimeToFileTime(&time, &message_file_time);
					ASSERT_MESSAGE( okay == TRUE, "Error converting time value" );
					ULARGE_INTEGER message_time;
					message_time.HighPart = message_file_time.dwHighDateTime;
					message_time.LowPart = message_file_time.dwLowDateTime;

					// Only keep the most recent message
					if( (message_time.QuadPart < now.QuadPart) &&
						(message_time.QuadPart > m_dailyMessages[message_language].time.QuadPart) )
					if( arg[0] == '"' )
					{
						const char *open_quote = strstr( raw_line, "\"" );
						if( open_quote != NULL )
						{
							char msg[LEN];
							strcpy( msg, open_quote + 1 );
							char *close_quote = strstr( msg, "\"" );
							if( close_quote != NULL )
							{
								close_quote[0] = 0;	// replace closing quote with null

								char *new_line = NULL;
								do
								{
									new_line = strstr( msg, "\\n" );
									if( new_line != NULL )
									{
										new_line[0] = '\n';
										new_line[1] = '\r';
									}
								}
								while( new_line != NULL );

								m_dailyMessages[message_language].message = msg;
							}
						}
					}
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
