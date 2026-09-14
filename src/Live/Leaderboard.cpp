#include "stdafx.h"
#include "Leaderboard.h"
//#include "Pirates.spa.h"

#include <Gamespy/ghttp/ghttp.h>
#include <Gamespy/webservices/AuthService.h>
#include <Gamespy/sc/sc.h>
#include <Gamespy/sake/sake.h>


void GamespyWSLoginCallback( GHTTPResult httpResult, WSLoginResponse * loginResponse, void* userData )
{
	if ( httpResult == GHTTPSuccess )
	{
		if ( loginResponse->mLoginResult == WSLogin_Success )
		{
			loginResponse->mCertificate;
			loginResponse->mPrivateData;
			loginResponse->mResponseCode;
			loginResponse->mUserData;

		}
	}
	else
	{

	}
}

void GamespyLeaderboard()
{
#if 0
	gsCoreInitialize();

	SCInterfacePtr scPtr;
	int gameID;
	scInitialize(gameID, &scPtr);

	const gsi_char * profile;
	const gsi_char * email;
	const gsi_char * password;
	const gsi_char * cdkeyhash;
	void * userData;

	wsLoginProfile(WSLogin_PARTNERCODE_GAMESPY, WSLogin_NAMESPACE_SHARED_NONUNIQUE, profile, email, password, cdkeyhash, GamespyWSLoginCallback, userData );

	scCreateSession(scPtr, loginCertificate, privateData, GSCreateSessionCallback, timeoutMS, userData );
	scGetSessionId();
	scSetReportIntention();
	scCreateReport();
	scReportBeginPlayerData();
	FOREACH (player)
	{	
		scReportBeginNewPlayer();
		scReportSetPlayerData();
	}
	scReportEnd();

	scSubmitReport();

	scThink();
	gsCoreThink();

	scShutdown();
#endif
}

#if 0

	static const struct _LEADERBOARD
    {
        WCHAR* m_wchName;
        DWORD  m_dwIndex;
        DWORD  m_dwSkillIndex;            // index of the associated TrueSkill(TM)
                                          // skill leaderboard -- if 0, then no skill
                                          // leaderboard is taken
	} m_aLeaderboards[LeaderboardType::NUM_LEADERBOARDS] =
	{{ L"Player Match", STATS_VIEW_PLAYER_MATCH, 0 },
	 { L"Player Match Monthly", STATS_VIEW_PLAYER_MATCH_MONTHLY, 0 },
	 { L"Ranked Match", STATS_VIEW_RANKED_MATCH, 0 },
	 { L"User Stats", STATS_VIEW_STATS, 0 }
	};

    static const DWORD  m_nMaxLeaderboardRows = 20;

	PXUSER_STATS_READ_RESULTS m_pStats = NULL;       // Leaderboard data
    XUSER_STATS_SPEC          m_Spec;         // Stats specification
    UINT                      m_nNextSelectedRank = 0;    // Rank of user to attempt to select
    XUID                      m_xuidNextSelectedXuid = 0; // XUID of user to attempt to select

    // Overlapped IO
    XOVERLAPPED m_Overlapped;


//--------------------------------------------------------------------------------------
// Name: ReadLeaderboard()
// Desc: Read data from the leaderboard
//--------------------------------------------------------------------------------------
PXUSER_STATS_READ_RESULTS ReadLeaderboard( LeaderboardType leaderboard, INT idx, XUID xuid )
{
    // Throw away old results
    if( m_pStats )
    {
        delete[] m_pStats;
        m_pStats = NULL;
    }

	unsigned int board_index = (unsigned int)leaderboard;
	if( board_index >= LeaderboardType::NUM_LEADERBOARDS )
	{
		ERROR( "Requested leaderboard out of range" );
		return NULL;
	}

    // decide if the TrueSkill(TM) skills should be read, too
    if( m_aLeaderboards[ board_index ].m_dwSkillIndex )
    {
        // Populate the stats spec
        m_Spec.dwViewId = m_aLeaderboards[ board_index ].m_dwSkillIndex;
        m_Spec.dwNumColumnIds = 3;
        m_Spec.rgwColumnIds[ 0 ] = X_STATS_COLUMN_SKILL_MU;
        m_Spec.rgwColumnIds[ 1 ] = X_STATS_COLUMN_SKILL_SIGMA;
        m_Spec.rgwColumnIds[ 2 ] = X_STATS_COLUMN_SKILL_GAMESPLAYED;
    }
    else
    {
        // Populate the stats spec
        m_Spec.dwViewId = m_aLeaderboards[ board_index ].m_dwIndex;
        m_Spec.dwNumColumnIds = 2;
        m_Spec.rgwColumnIds[ 0 ] = STATS_COLUMN_PLAYER_MATCH_GAMES_TIED;
        m_Spec.rgwColumnIds[ 1 ] = STATS_COLUMN_PLAYER_MATCH_GAMES_LOST;
    }

    HANDLE hEnumerator;
    DWORD  cbResults;
    DWORD  ret;

    // Calculate the required buffer size
    if( idx != 0 )
    {
        // Nonzero index means enumerate by rank
        ret = XUserCreateStatsEnumeratorByRank(
            0,                       // Current title ID
            idx,                     // Index to start enumerating from
            m_nMaxLeaderboardRows,   // Number of rows to retrieve
            1,                       // One stats spec
            &m_Spec,                 // Stats spec,
            &cbResults,              // Size of buffer
            &hEnumerator );          // Enumeration handle
    }
    else
    {
        // Zero index means enumerate by XUID
        ret = XUserCreateStatsEnumeratorByXuid(
            0,                       // Current title ID
            xuid,                    // XUID to pivot on
            m_nMaxLeaderboardRows,   // Number of rows to retrieve
            1,                       // One stats spec
            &m_Spec,                 // Stats spec,
            &cbResults,              // Size of buffer
            &hEnumerator );          // Enumeration handle
    }

    if( ret != ERROR_SUCCESS )
    {
        ATG::FatalError(
            "XUserCreateStatsEnumerator...() failed with error %d", ret );
    }

    // Allocate the buffer
    m_pStats = ( PXUSER_STATS_READ_RESULTS ) new BYTE[ cbResults ];

    // Enumerate
    ZeroMemory( &m_Overlapped, sizeof( m_Overlapped ) );

	DWORD num_returned = 0;
    ret = XEnumerate(
        hEnumerator,           // Enumeration handle
        m_pStats,              // Buffer
        cbResults,             // Size of buffer
        &num_returned,         // Number of rows returned
        NULL );       // Overlapped structure
            
    if( ret != ERROR_SUCCESS )
    {
		// TODO: Prevent players who aren't signed in to xbox live from viewing leaderboard?
		ZeroMemory( m_pStats, cbResults );
        WARNING( "XEnumerate() failed with error %d", ret );
    }

	return m_pStats;
}

#endif