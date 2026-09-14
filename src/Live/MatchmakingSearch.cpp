#include "stdafx.h"
#include "MatchmakingSearch.h"
#include "Network\NetSession.h"

//#include "Pirates.spa.h"

//-----------------------------------------------------------------------------

void MatchmakingSearch::GSListingGamesCallback( PEER peer, PEERBool success, const gsi_char * name, SBServer server, PEERBool staging, int msg, int progress, void * param )
{
	if ( !success )
	{
		return;
	}

	MatchmakingSearch * ms = (MatchmakingSearch *) param;

	switch ( msg )
	{
	case PEER_CLEAR:
		ms->mGSSearchResults.clear();
		break;
	case PEER_ADD:
		{
			bool addServer = true;

		// don't try to connect to ourself...
			unsigned int serverPublicAddr = SBServerGetPublicInetAddress( server );
			unsigned int clientPublicAddr = peerGetPublicIP( peer );
			if ( SBServerHasPrivateAddress( server ) )
			{
				if ( serverPublicAddr == clientPublicAddr )
				{
					unsigned int serverPrivateAddr = SBServerGetPrivateInetAddress( server );
					unsigned int clientPrivateAddr = peerGetPrivateIP( peer );
					if ( serverPrivateAddr == clientPrivateAddr )
					{
						addServer = false;
					}
				}
			}
			else if ( serverPublicAddr == clientPublicAddr )
			{
				addServer = false;
			}

			if ( addServer )
			{
				std::wstring gName( (const wchar_t*) name );
				std::string gameName( gName.begin(), gName.end() );
				Debug::Print( "MP matchmaking found game: %s\n", gameName.c_str() );
				GSSearchResult gs;
				gs.mName	= (wchar_t*) name;
				gs.mServer	= server;
				gs.mStaging	= !!staging;
				gs.mPing	= SBServerGetPing( server );
				ms->mGSSearchResults.push_back( gs );
			}
		}
		break;
	case PEER_UPDATE:
		{
			std::vector<GSSearchResult>::iterator it = ms->mGSSearchResults.begin();
			for ( ; it != ms->mGSSearchResults.end(); ++it )
			{
				GSSearchResult & gs = *it;
				if ( gs.mServer == server )
				{
					gs.mName	= (wchar_t*) name;
					gs.mStaging = !!staging;
					gs.mPing	= SBServerGetPing( server );
					break;
				}
			}
		}
		break;
	case PEER_REMOVE:
		{
			std::wstring gName( (const wchar_t*) name );
			std::string gameName( gName.begin(), gName.end() );
			Debug::Print( "MP matchmaking removing game %s.\n", gameName.c_str() );

			std::vector<GSSearchResult>::iterator it = ms->mGSSearchResults.begin();
			for ( ; it != ms->mGSSearchResults.end(); ++it )
			{
				GSSearchResult & gs = *it;
				if ( gs.mServer == server )
				{
					ms->mGSSearchResults.erase( it );
					break;
				}
			}
		}
		break;
	case PEER_COMPLETE:
		//Debug::Print( "MP matchmaking done - %d games found.\n", ms->mGSSearchResults.size() );
		//ms->m_Status = SearchStatus::Finished;
		break;
	}
/*
	NetworkClass * network = (NetworkClass *) param;

	Debug::Print( " GS game list name: %s staging: %d msg: %d progress: %d\n", name, (int) staging, msg, progress );
	switch ( msg )
	{
	case PEER_CLEAR:
		network->RemoveAllGSGames();
		break;
	case PEER_ADD:
		network->AddGSGame( name, server, staging );
		break;
	case PEER_UPDATE:
		network->UpdateGSGame( name, server, staging );
		break;
	case PEER_REMOVE:
		network->RemoveGSGame( name );
		break;
	case PEER_COMPLETE:
		break;
	}
*/
}

MatchmakingSearch::MatchmakingSearch( BYTE user_index, MatchType type, int players )
{
	m_Status = SearchStatus::Searching;
	m_SearchOwnerIndex = user_index;
	m_matchType = type;
	m_numPlayers = players;
	m_SearchResults = NULL;

	Timing.PerFrame.Request( GetUpdateFunctor() );
	m_isUpdating = true;

	m_ListingGames = false;

	m_timeSpentSearching = 0.0f;
	m_searchTime = 10.0f;
}

MatchmakingSearch::~MatchmakingSearch()
{
	ASSERT_MESSAGE( m_Status != SearchStatus::Searching, "Deleting a matchmaking search before it has completed!  This object is likely still expecting a callback." );

	if( m_SearchResults != NULL )
	{
		delete m_SearchResults;
		m_SearchResults = NULL;
	}

	if( m_isUpdating )
	{
		Timing.PerFrame.Cancel( GetUpdateFunctor() );
		m_isUpdating = false;
	}
}

SBServer MatchmakingSearch::GetGSSearchResult( int index )
{
	assert( index >= 0 && index < mGSSearchResults.size() );
	return mGSSearchResults[index].mServer;
}


SearchStatus MatchmakingSearch::GetStatus()
{
	return m_Status;
}


int MatchmakingSearch::GetNumResults()
{
	int num_results = 0;

	if( GetStatus() == SearchStatus::Finished )
	{
		//num_results = (int)m_SearchResults->dwSearchResults;
		num_results = (int) mGSSearchResults.size();
	}

	return num_results;
}


PXSESSION_SEARCHRESULT MatchmakingSearch::GetSearchResult( int index )
{
	PXSESSION_SEARCHRESULT result = NULL;

	if( GetStatus() == SearchStatus::Finished )
	{
	/*
		if( index >= 0 && index < (int)m_SearchResults->dwSearchResults )
		{
			result = &m_SearchResults->pResults[ index ];
		}
	*/
	}

	return result;
}

//-----------------------------------------------------------------------------

BaseFunctor MatchmakingSearch::GetUpdateFunctor()
{
	return Functor<MatchmakingSearch>(this, &MatchmakingSearch::Update );
}

//-----------------------------------------------------------------------------

void MatchmakingSearch::StartSearching()
{
	if ( !m_ListingGames )
	{
		ASSERT( !Network.GetSession()->IsWaitingOnOverlap() );
		PEER peer = Network.GetSession()->GetGSPeerByUser( 0 );
		const unsigned char keys[] =
		{
			GAMEVER_KEY,
			HOSTNAME_KEY,
			NUMPLAYERS_KEY,
			MAXPLAYERS_KEY,
			HOSTPORT_KEY,
			GAMETYPE_KEY,		// 
			GAMEMODE_KEY,		// 
			HOST_PROFILE_KEY,	// Network.mGPProfile
			LOBBY_PRIVACY_KEY	// SessionAccessEnum
		};

extern unsigned gGameVersion;

	// gamemode will be 0 for full or started games, 1 if it's okay to join
	// lobbyprivacy needs to be OPEN or FRIENDS_ONLY - we have to do the friend check manually
		wchar_t filter[256];
		swprintf( filter, L"gamemode = 1 and (lobbyprivacy = 0 or lobbyprivacy = 1) and gamever=%d", gGameVersion );
		if ( m_matchType != MatchType::Any )
		{
			wchar_t f[256];
			swprintf( f, L" and gametype = %d and numplayers = %d", (int) m_matchType, m_numPlayers );
			wcscat( filter, f );
		}
		peerStartListingGames( peer, keys, sizeof(keys)/sizeof(keys[0]), (gsi_char*) filter, GSListingGamesCallback, this );
		peerThink( peer );

		m_ListingGames = true;

		m_searchTime = 5.0f + Global.Random.NextFloat( 0.0f, 5.0f );
	}

/*
	DWORD buffer_size = Network.GetSession()->GetSessionSearcher()->GetRequiredSearchBufferSize(
		SESSION_MATCH_QUERY_FIND_MATCHES,	// Procedure index
		m_SearchOwnerIndex,					// User index of session owner
		MAX_SEARCH_RESULTS,					// Maximum results
		m_numPlayers );						// How many open slots do we need

	ASSERT( buffer_size > 0 );
	m_SearchResults = (XSESSION_SEARCHRESULT_HEADER *)new BYTE[buffer_size];

	if( !m_SearchResults )
	{
		ERROR( "Failed to allocate memory for search results." );
	}

	// Initialize the property/context arrays. These must live on beyond the
	// call to XSessionSearchEx, so they are declared static
	static XUSER_PROPERTY aProperties[2];
	WORD cProperties = 0;
	{
		// Avoid version conflicts
		extern unsigned GetVersionId();
		aProperties[cProperties].dwPropertyId = PROPERTY_VERSION;
		aProperties[cProperties].value.nData  = GetVersionId();
		aProperties[cProperties].value.type   = XUSER_DATA_TYPE_INT32;
		cProperties++;
	}

	static XUSER_CONTEXT aContexts[4];
	WORD cContexts = 0;
	{
		aContexts[cContexts].dwContextId = X_CONTEXT_GAME_TYPE;
		aContexts[cContexts].dwValue = Matchmaking.IsRanked() ? X_CONTEXT_GAME_TYPE_RANKED : X_CONTEXT_GAME_TYPE_STANDARD;
		cContexts++;

		// TODO: Does NAT type influence searches?
		//aContexts[cContexts].dwContextId = CONTEXT_NAT_TYPE;
		//aContexts[cContexts].dwValue     = Matchmaking.GetNatContext();
		//cContexts++;

		aContexts[cContexts].dwContextId = X_CONTEXT_GAME_MODE;
		aContexts[cContexts].dwValue     = CONTEXT_GAME_MODE_OFFICIAL_MATCH;
		cContexts++;

		// If searching in quickmatch, don't include match type as parameter
		if( m_matchType != MatchType::Any )
		{
			DWORD match_context = Matchmaking.GetMatchTypeContext( m_matchType );
			if( (match_context != INVALID_CONTEXT) &&
				(match_context != CONTEXT_MATCH_TYPE_QUICKMATCH) )
			{
				aContexts[cContexts].dwContextId = CONTEXT_MATCH_TYPE;
				aContexts[cContexts].dwValue     = match_context;
				cContexts++;
			}
		}
	}

	Functor1<MatchmakingSearch,HRESULT> callback(this,&MatchmakingSearch::SearchCompleteCallback);
	HRESULT hr = Network.GetSession()->GetSessionSearcher()->SearchEx(
		SESSION_MATCH_QUERY_FIND_MATCHES, // Procedure index
		m_SearchOwnerIndex,               // User index of session owner
		MAX_SEARCH_RESULTS,               // Maximum results
		m_numPlayers,					  // How many open slots do we need
		cProperties,                      // Number of properties
		cContexts,                        // Number of contexts
		aProperties,                      // Properties
		aContexts,                        // Contexts
		&buffer_size,                     // Size of result buffer
		m_SearchResults,                  // Pointer to results
		callback );

	ASSERT( hr == ERROR_IO_PENDING );
*/
}

//-----------------------------------------------------------------------------

void MatchmakingSearch::SearchCompleteCallback( HRESULT searchResult )
{
	Debug::Print("SearchCompleteCallback completed.\n");
	if( searchResult == ERROR_SUCCESS )
	{
		m_Status = SearchStatus::Finished;
	}
	else
	{
		m_Status = SearchStatus::Error;
	}
}

//-----------------------------------------------------------------------------

void MatchmakingSearch::Update()
{
	switch( GetStatus() )
	{
	case SearchStatus::Searching:
		if( m_SearchResults == NULL )
		{
			if( !Network.GetSession()->IsWaitingOnOverlap() )
			{
				// This function allocates memory for m_SearchResults and
				// kicks off a search.  The SearchCompleteCallback function
				// should take care of everything else
				StartSearching();
			}
		}
		{
			m_timeSpentSearching += Global.GetDT();
		
			int numResults = mGSSearchResults.size();

			if ( m_timeSpentSearching > m_searchTime || numResults > 5 )
			{
				m_Status = SearchStatus::Finished;
			}
			else if ( numResults > 0 )
			{
				if ( m_timeSpentSearching > ( 5.0f - numResults ) )
				{
					m_Status = SearchStatus::Finished;
				}
			}
		}
		break;

	case SearchStatus::Finished:
	case SearchStatus::Error:
		ASSERT( m_isUpdating );
		if( m_isUpdating )
		{
			Timing.PerFrame.Cancel( GetUpdateFunctor() );
			m_isUpdating = false;
		}
		PEER peer = Network.GetSession()->GetGSPeerByUser( 0 );
		peerStopListingGames( peer );
		m_ListingGames = false;
		break;
	}
}

//-----------------------------------------------------------------------------
