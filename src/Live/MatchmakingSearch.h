#pragma once

#include "Matchmaking.h"
#include <Gamespy/peer/peer.h>

//-----------------------------------------------------------------------------

// 
// custom server keys
//

#define LOBBY_PRIVACY_KEY	50
#define HOST_PROFILE_KEY	51

//

struct SearchStatusEnum
{
	enum Enum
	{
		Error,
		Searching,
		Finished,
	};
};
typedef SearchStatusEnum::Enum SearchStatus;

//-----------------------------------------------------------------------------

class MatchmakingSearch
{
public:
	// Creates a new matchmaking query for a game of the requested type
	// with enough empty slots for the requested number of players
	MatchmakingSearch( BYTE user_index, MatchType type, int players );
	~MatchmakingSearch();

	SearchStatus GetStatus();
	int GetNumResults();
	PXSESSION_SEARCHRESULT GetSearchResult( int index );

	SBServer GetGSSearchResult( int index );

	static void GSListingGamesCallback( PEER peer, PEERBool success, const gsi_char * name, SBServer server, PEERBool staging, int msg, int progress, void * param );

private:
	static const int MAX_SEARCH_RESULTS = 50;

	BaseFunctor GetUpdateFunctor();
	void __fastcall Update();

	void StartSearching();
	void SearchCompleteCallback( HRESULT searchResult );

private:
	SearchStatus m_Status;
	BYTE m_SearchOwnerIndex;
	MatchType m_matchType;
	DWORD m_numPlayers;
	PXSESSION_SEARCHRESULT_HEADER m_SearchResults;

	bool m_ListingGames;

	bool m_isUpdating;

	struct GSSearchResult
	{
		std::wstring	mName;
		SBServer		mServer;
		bool			mStaging;
		int				mPing;
	};

	std::vector< GSSearchResult > mGSSearchResults;

	float m_timeSpentSearching;
	float m_searchTime;
};
