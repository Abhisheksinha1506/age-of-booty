#include "stdafx.h"
#include "HiddenStats.h"
#include "Network\NetSession.h"
#include "Live\Matchmaking.h"
#include "Player\Adventure.h"
#include "World\World.h"
#include "Network\SignIn.h"
#include "Xui\XuiMapEditorHud.h"
#include "Util\LicenseManager.h"

HiddenStatsClass HiddenStats;

//-----------------------------------------------------------------------------
// This array needs to match up with both HiddenStatsEnum and Pirates.spa.h
struct PropertyAndName
{
	DWORD prop;
	const char* description;
};
/*
PropertyAndName HiddenStatsToProperty[HiddenStat::NUM_STATS] = 
{
	{PROPERTY_STATSWRITES, "Times Stats Written"},

	{PROPERTY_STARTEDCHALLENGEFLAGS, "Started Challenge Flags"},
	{PROPERTY_COMPLETEDCHALLENGEFLAGS, "Completed Challenge Flags"},

	{PROPERTY_LOCALGAMESSTARTED, "Local Games"},
	{PROPERTY_SYSLINKGAMESSTARTED, "Sys-link Games"},
	{PROPERTY_LIVEPLAYERMATCHGAMESSTARTED, "Player Matches"},
	{PROPERTY_LIVEPRIVATEGAMESSTARTED, "Private Matches"},

	{PROPERTY_TWOWAYSPLITSCREENGAMESSTARTED, "2-Way Split Screen"},
	{PROPERTY_THREEWAYSPLITSCREENGAMESSTARTED, "3-Way Split Screen"},
	{PROPERTY_FOURWAYSPLITSCREENGAMESSTARTED, "4-Way Split Screen"},
	{PROPERTY_GAMESWITHAITEAMMATES, "Games w/AI Teammates"},
	{PROPERTY_GAMESWITHANYAI, "Games With Any AI"},

	{PROPERTY_GAMESWITHORIGINALMAPS, "Games on Shipped Maps"},
	{PROPERTY_GAMESWITHDLCMAPS, "Games on DLC Maps"},
	{PROPERTY_GAMESWITHCUSTOMMAPS, "Games on Custom Maps"},

	{PROPERTY_T_STARTEDCHALLENGEFLAGS, "T - Started Challenge Flags"},
	{PROPERTY_T_COMPLETEDCHALLENGEFLAGS, "T - Completed Challenge Flags"},

	{PROPERTY_T_LOCALGAMESSTARTED, "T - Local Games"},
	{PROPERTY_T_SYSLINKGAMESSTARTED, "T - Sys-link Games"},
	{PROPERTY_T_LIVEPLAYERMATCHGAMESSTARTED, "T - Player Matches"},
	{PROPERTY_T_LIVEPRIVATEGAMESSTARTED, "T - Private Matches"},
};
*/	
//-----------------------------------------------------------------------------

void HiddenStatsClass::RecordGameStartingStats()
{
/*
	ASSERT_MESSAGE( HiddenStat::NUM_STATS <= 64, "Can have a max of 64 entries here" );

	// These are initialized to zero in the default c'tor
	HiddenStatsData delta;
	PlayerList players = PlayerManager.GetPlayerList();

	bool is_trial = LicenseManager.GameIsTrialVersion(NULL);

	if( !Game.IsAdventure() )
	{
		// What type of network are we playing on?  Local, syslink, Live private or Live matchmade?
		// LocalGamesStarted
		// SysLinkGamesStarted
		// LivePlayerMatchGamesStarted
		// LivePrivateGamesStarted
		if( Network.GetSession()->IsLocal() || (PlayerManager.NumRemotePlayers() == 0) )
		{
			delta.AddStat( is_trial
				? HiddenStat::T_LocalGamesStarted
				: HiddenStat::LocalGamesStarted );
		}
		else if( Network.GetSession()->IsSysLink() )
		{
			delta.AddStat( is_trial
				? HiddenStat::T_SysLinkGamesStarted
				: HiddenStat::SysLinkGamesStarted );
		}
		else if( Network.GetSession()->IsLive() )
		{
			if( Matchmaking.IsStarted() )
			{
				delta.AddStat( is_trial
					? HiddenStat::T_LivePlayerMatchGamesStarted
					: HiddenStat::LivePlayerMatchGamesStarted );
			}
			else
			{
				delta.AddStat( is_trial
					? HiddenStat::T_LivePrivateGamesStarted
					: HiddenStat::LivePrivateGamesStarted );
			}
		}

		// We don't track split screen, AI or map stats in trial games
		if (is_trial == false)
		{
			// How many total players, local players and ai players are in the game?
			// TwoWaySplitScreenGamesStarted
			// ThreeWaySplitScreenGamesStarted
			// FourWaySplitScreenGamesStarted
			// GamesWithAnyAi
			int num_local_human_players = 0;
			int num_ai_players = 0;
			std::map<TeamId,int> ai_teams;
			FOREACH( PlayerList, players, it )
			{
				Player *player = *it;
				if( player->IsAi() )
				{
					num_ai_players++;
					ai_teams[player->GetTeam()]++;
				}
				else if( player->IsLocal() )
				{
					num_local_human_players++;
				}
			}
			// See if any human has ai on their team
			FOREACH( PlayerList, players, it )
			{
				Player *player = *it;
				if( player->IsHuman() )
				{
					if( ai_teams[player->GetTeam()] > 0 )
					{
						delta.AddStat( HiddenStat::GamesWithAiTeammates );
						break;
					}
				}
			}
			switch( num_local_human_players )
			{
				case 2:delta.AddStat( HiddenStat::TwoWaySplitScreenGamesStarted ); break;
				case 3:delta.AddStat( HiddenStat::ThreeWaySplitScreenGamesStarted ); break;
				case 4:delta.AddStat( HiddenStat::FourWaySplitScreenGamesStarted ); break;
			}
			if( num_ai_players > 0 )
			{
				delta.AddStat( HiddenStat::GamesWithAnyAi );
			}

			// What type of map?  Original, DLC or Custom
			const MapInfo *info = MapManager.Find( World.Map.GetMapId() );
			if( info != NULL )
			{
				switch( info->GetSource() )
				{
					case MapInfo::MapSource::Original: delta.AddStat( HiddenStat::GamesWithOriginalMaps ); break;
					case MapInfo::MapSource::Download: delta.AddStat( HiddenStat::GamesWithDlcMaps ); break;
					default: delta.AddStat( HiddenStat::GamesWithCustomMaps ); break;
				}
			}
		}
	}

	FOREACH( PlayerList, players, it )
	{
		Player *player = *it;
		if( player->IsLocal() && player->IsHuman() )
		{
			UserData *user = UserManager.GetUser( player->GetControllerIndex() );
			if( user != NULL )
			{
				TitleProfileSettings *title = user->GetProfileSettings();
				if( title != NULL )
				{
					ProfileSettings *settings = const_cast<ProfileSettings*>(&title->GetProfileSettings());

					// Add all stats that get summed
					settings->m_hiddenStats.AddStats( delta );

					if (Game.IsAdventure())
					{
						settings->m_hiddenStats.StartedAdventure();
					}

					// We don't set the profile settings to dirty here even
					// though they are because we want to have a better chance
					// of them getting uploaded to the leaderboards later.
					// They only get uploaded if they can be reset and saved
					// at the same time and they can only be saved every 5 min
				}
			}
		}
	}
*/
}

//-----------------------------------------------------------------------------

DWORD HiddenStatsClass::GetLeaderboardPropertyFromStat( HiddenStat stat )
{
	DWORD property_value = 0xFFFFFFFF;
/*
	if( (stat >= 0) && (stat < HiddenStat::NUM_STATS) )
	{
		property_value = HiddenStatsToProperty[stat].prop;
	}
	else
	{
		ERROR( "Stat value out of range." );
	}
*/
	return property_value;
}

//-----------------------------------------------------------------------------

#define ROWS_PER_QUERY 100

static bool started = false;
static BYTE *buffer = NULL;
static XUID xuid = 0;
static XUSER_STATS_SPEC stats_spec;
static DWORD size = 0;
static DWORD rank = 1;
static HANDLE hEnum = NULL;
static XOVERLAPPED overlap;
static int total_entries = 0;
static int trial_entries = 0;
static int retail_entries = 0;
static int retail_and_trial_entries = 0;
static int rows_processed = 0;
static __int64 sum[HiddenStat::NUM_STATS] = {0};		// total sum of column
static __int64 entries[HiddenStat::NUM_STATS] = {0};	// count of non-zero entries
static __int64 started_challenge_sum[32] = {0};
static __int64 completed_challenge_sum[32] = {0};
static __int64 t_started_challenge_sum[32] = {0};	// trial challenge stats
static __int64 t_completed_challenge_sum[32] = {0};	// trial challenge stats


void HiddenStatsClass::Start()
{
/*
	if( started )
	{
		return;
	}

	started = true;
	xuid = 0;
	for( int i = 0; i < XUSER_MAX_COUNT; i++ )
	{
		if( SignIn.IsSignedInToLive(i) )
		{
			XUserGetXUID( i, &xuid );
			break;
		}
	}

	if( xuid != 0 )
	{
		stats_spec.dwViewId = STATS_VIEW_STATS;
		stats_spec.dwNumColumnIds = HiddenStat::NUM_STATS;
		for( int i = 0; i < HiddenStat::NUM_STATS; i++ )
		{
			// Grab all columns from leaderboard starting with STATS_COLUMN_STATS_STARTEDCHALLENGE_00
			stats_spec.rgwColumnIds[i] = i + 1;
		}

		total_entries = 0;
		trial_entries = 0;
		retail_entries = 0;
		retail_and_trial_entries = 0;
		rows_processed = 0;
		ZeroMemory( sum, sizeof(sum) );
		ZeroMemory( entries, sizeof(entries) );
		ZeroMemory( started_challenge_sum, sizeof(started_challenge_sum) );
		ZeroMemory( completed_challenge_sum, sizeof(completed_challenge_sum) );
		ZeroMemory( t_started_challenge_sum, sizeof(t_started_challenge_sum) );
		ZeroMemory( t_completed_challenge_sum, sizeof(t_completed_challenge_sum) );
		rank = 1;
		HRESULT hr = XUserCreateStatsEnumeratorByRank(
			0,
			rank,
			ROWS_PER_QUERY,
			1, &stats_spec,
			&size,
			&hEnum );

		if( SUCCEEDED(hr) )
		{
			if( buffer != NULL )
			{
				delete buffer;
			}
			buffer = new BYTE[size];

			ZeroMemory( &overlap, sizeof(overlap) );
			hr = XEnumerate(hEnum, buffer, size, NULL, &overlap);

			if( hr == ERROR_IO_PENDING )
			{
				Functor<HiddenStatsClass> func( this, &HiddenStatsClass::Update );
				Timing.PerFrame.Request( func );
			}
		}
	}
*/
}

void HiddenStatsClass::Update()
{
/*
	if( XHasOverlappedIoCompleted( &overlap ) )
	{
		bool done;
		DWORD result = S_OK;
		HRESULT hr = XGetOverlappedResult( &overlap, &result, false );
		done = (hr != S_OK) || (result != S_OK);
		if( !done )
		{
			PXUSER_STATS_READ_RESULTS stats = (PXUSER_STATS_READ_RESULTS)buffer;
			if( stats->dwNumViews == 1 )
			{
				XUSER_STATS_VIEW &view = stats->pViews[0];

				total_entries = view.dwTotalViewRows;
				ProcessStats( view );
				RefreshDisplay();

				rank += ROWS_PER_QUERY;
				if( rank <= view.dwTotalViewRows )
				{
					DWORD new_size = 0;
					HRESULT hr = XUserCreateStatsEnumeratorByRank(
						0,
						rank,
						ROWS_PER_QUERY,
						1, &stats_spec,
						&new_size,
						&hEnum );
					ASSERT( new_size == size );
					if( new_size == size )
					{
						ZeroMemory( &overlap, sizeof(overlap) );
						hr = XEnumerate(hEnum, buffer, size, NULL, &overlap);
					}
				}
				else
				{
					done = true;
				}
			}
		}

		if( done )
		{
			started = false;
			if( buffer != NULL )
			{
				delete buffer;
				buffer = NULL;
			}
			Functor<HiddenStatsClass> func( this, &HiddenStatsClass::Update );
			Timing.PerFrame.Cancel( func );
		}
	}
*/
}

//-----------------------------------------------------------------------------

void HiddenStatsClass::ProcessStats( const XUSER_STATS_VIEW &view )
{
/*
	for( DWORD r = 0; r < view.dwNumRows; r++ )
	{
		const XUSER_STATS_ROW &row = view.pRows[r];

		// First column is handled differently from the others
		sum[0] += row.i64Rating;
		entries[0] += 1;

		bool has_trial_data = false;
		bool has_retail_data = false;

		for( DWORD col = 0; col < row.dwNumColumns; col++ )
		{
			const XUSER_STATS_COLUMN &column = row.pColumns[col];
			if( column.wColumnId <= countof(sum) )
			{
				__int64 value = 0;
				switch( column.Value.type )
				{
					case XUSER_DATA_TYPE_INT32: value = column.Value.nData; break;
					case XUSER_DATA_TYPE_INT64: value = column.Value.i64Data; break;
				}
				if( value != 0 )
				{
					// Check if this entry has trial_data
					switch((HiddenStat)column.wColumnId)
					{
						case HiddenStat::T_StartedChallengeFlags:
						case HiddenStat::T_LocalGamesStarted:
						case HiddenStat::T_SysLinkGamesStarted:
						case HiddenStat::T_LivePlayerMatchGamesStarted:
						case HiddenStat::T_LivePrivateGamesStarted:
							has_trial_data = true;
							break;
						case HiddenStat::StartedChallengeFlags:
						case HiddenStat::LocalGamesStarted:
						case HiddenStat::SysLinkGamesStarted:
						case HiddenStat::LivePlayerMatchGamesStarted:
						case HiddenStat::LivePrivateGamesStarted:
							has_retail_data = true;
							break;
					}

					// Special case stats that aren't simple sums
					if ((HiddenStat)column.wColumnId == HiddenStat::StartedChallengeFlags)
					{
						for (int i = 0; i < 32; i++)
						{
							if ((value & ((__int64)1 << i)) != 0)
							{
								started_challenge_sum[i]++;
							}
						}
					}
					else if ((HiddenStat)column.wColumnId == HiddenStat::CompletedChallengeFlags)
					{
						for (int i = 0; i < 32; i++)
						{
							if ((value & ((__int64)1 << i)) != 0)
							{
								completed_challenge_sum[i]++;
							}
						}
					}
					else if ((HiddenStat)column.wColumnId == HiddenStat::T_StartedChallengeFlags)
					{
						for (int i = 0; i < 32; i++)
						{
							if ((value & ((__int64)1 << i)) != 0)
							{
								t_started_challenge_sum[i]++;
							}
						}
					}
					else if ((HiddenStat)column.wColumnId == HiddenStat::T_CompletedChallengeFlags)
					{
						for (int i = 0; i < 32; i++)
						{
							if ((value & ((__int64)1 << i)) != 0)
							{
								t_completed_challenge_sum[i]++;
							}
						}
					}
					else
					{
						sum[column.wColumnId] += value;
						entries[column.wColumnId] += 1;
					}
				}
			}
			else
			{
				ERROR( "Sum needs to be bigger" );
			}
		}

		if (has_trial_data)
		{
			trial_entries++;
		}
		if (has_retail_data)
		{
			retail_entries++;
		}
		if (has_trial_data && has_retail_data)
		{
			retail_and_trial_entries++;
		}
	}
	rows_processed += view.dwNumRows;
*/
}

//-----------------------------------------------------------------------------

void HiddenStatsClass::RefreshDisplay()
{
/*
	XuiMapEditorHud *hud = XuiMapEditorHud::Instance;
	if( hud == NULL )
	{
		// Early out if there's no map editor hud instance
		return;
	}

	String<8192> output;

	if( total_entries > 0 )
	{
		char str[512];
		sprintf( str, "Stats for %d out of %d entries\n", rows_processed, total_entries );
		output.Append( str );
		sprintf( str, "Retail Only (%d)  Retail and Trial(%d)  Trial Only (%d) \n", retail_entries - retail_and_trial_entries, trial_entries - retail_and_trial_entries, retail_and_trial_entries );
		output.Append( str );
		output.Append( "      sum,    average, non zero, average of non zero \n" );
		for( int i = 0; i < countof(sum); i++ )
		{
			HiddenStat current_stat = (HiddenStat)(i);
			// Challenge started and completed flags are displayed differently
			if (current_stat == HiddenStat::StartedChallengeFlags)
			{
				// no-op
			}
			else if (current_stat == HiddenStat::CompletedChallengeFlags)
			{
				for (int num = 0; num < 7; num++)
				{
					__int64 started[3];
					__int64 completed[3];
					for (int difficulty = 0; difficulty < 3; difficulty++)
					{
						started[difficulty] = started_challenge_sum[num * 3 + difficulty];
						completed[difficulty] = completed_challenge_sum[num * 3 + difficulty];
					}
					sprintf( str, "Challenge %d - easy( %I64d / %I64d )  medium( %I64d / %I64d )  hard( %I64d / %I64d )\n",
						num + 1,
						completed[0], started[0],
						completed[1], started[1],
						completed[2], started[2]);
					output.Append( str );
				}
			}
			else if (current_stat == HiddenStat::T_StartedChallengeFlags)
			{
				// no-op
			}
			else if (current_stat == HiddenStat::T_CompletedChallengeFlags)
			{
				for (int num = 0; num < 3; num++)
				{
					__int64 started[3];
					__int64 completed[3];
					for (int difficulty = 0; difficulty < 3; difficulty++)
					{
						started[difficulty] = t_started_challenge_sum[num * 3 + difficulty];
						completed[difficulty] = t_completed_challenge_sum[num * 3 + difficulty];
					}
					sprintf( str, "T - Challenge %d - easy( %I64d / %I64d )  medium( %I64d / %I64d )  hard( %I64d / %I64d )\n",
						num + 1,
						completed[0], started[0],
						completed[1], started[1],
						completed[2], started[2]);
					output.Append( str );
				}
			}
			else
			{
				const char* description = HiddenStatsToProperty[i].description;
				float avg = (float)((double)sum[i] / (double)total_entries);
				float avg_non_zero = (float)((entries[i] > 0) ? ((double)sum[i] / (double)entries[i]) : 0.0);
				sprintf( str, "%8I64d, %6.2f, %8I64d, %6.2f -- %s\n", sum[i], avg, entries[i], avg_non_zero, description );
				output.Append( str );
			}
		}
	}

	hud->ShowDebugText( output );
*/
}

//-----------------------------------------------------------------------------

void HiddenStatsData::AddStats( const HiddenStatsData &stats )
{
/*
	for( int i = 0; i < countof(m_allStats); i++ )
	{
		m_allStats[i] += stats.m_allStats[i];
	}
*/
}

//-----------------------------------------------------------------------------

void HiddenStatsData::AddStat( HiddenStat stat, int delta )
{
/*
	if( (stat >= 0) && (stat < HiddenStat::NUM_STATS) )
	{
		m_allStats[stat] += delta;
	}
	else
	{
		ERROR( "Stat value out of range." );
	}
*/
}

//-----------------------------------------------------------------------------

void HiddenStatsData::SetStat( HiddenStat stat, int value )
{
/*
	if( (stat >= 0) && (stat < HiddenStat::NUM_STATS) )
	{
		m_allStats[stat] = value;
	}
	else
	{
		ERROR( "Stat value out of range." );
	}
*/
}

//-----------------------------------------------------------------------------

int HiddenStatsData::GetStat( HiddenStat stat ) const
{
	int value = 0;
/*
	if( (stat >= 0) && (stat < HiddenStat::NUM_STATS) )
	{
		value = m_allStats[stat];
	}
	else
	{
		ERROR( "Stat value out of range." );
	}
*/
	return value;
}

//-----------------------------------------------------------------------------

static int CurrentAdventureIndex()
{
	int adventure = Adventure.GetCurrentAdventure();
	int challenge = Adventure.GetCurrentChallenge();
	int index = (adventure * 3) + challenge;
	index = Math::Clamp( index, 0, 31 );
	return index;
}

void HiddenStatsData::StartedAdventure()
{
	// Turn on the bit saying that the current adventure was started
	int started_adventure_flag = (1 << CurrentAdventureIndex());

	HiddenStat stat_enum = LicenseManager.GameIsFullVersion()
		? HiddenStat::StartedChallengeFlags
		: HiddenStat::T_StartedChallengeFlags;

	started_adventure_flag = started_adventure_flag | GetStat(stat_enum);
	SetStat(stat_enum, started_adventure_flag);
}

void HiddenStatsData::BeatAdventure()
{
	// Turn on the bit saying that the current adventure was started
	int completed_adventure_flag = (1 << CurrentAdventureIndex());

	HiddenStat stat_enum = LicenseManager.GameIsFullVersion()
		? HiddenStat::CompletedChallengeFlags
		: HiddenStat::T_CompletedChallengeFlags;

	completed_adventure_flag = completed_adventure_flag | GetStat(stat_enum);
	SetStat(stat_enum, completed_adventure_flag);
}

//-----------------------------------------------------------------------------
