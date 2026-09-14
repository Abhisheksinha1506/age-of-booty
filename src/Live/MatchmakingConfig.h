#pragma once

#include "Matchmaking.h"

//-----------------------------------------------------------------------------

typedef std::map<NatTypeEnum::Enum,QuickmatchOptions> NatToOptionMap;
typedef std::map<MatchType,Playlist> MatchPlaylists;
typedef std::vector<MatchType> MatchTypeVector;

struct MessageOfTheDay
{
	MessageOfTheDay()
	{
		time.HighPart = time.LowPart = 0;
	}

	ULARGE_INTEGER time;
	String<1000> message;
};
typedef std::map<DWORD,MessageOfTheDay> MessagesOfTheDay;	// map language identifier to message

//-----------------------------------------------------------------------------

class MatchmakingConfigClass
{
public:
	MatchmakingConfigClass();
	~MatchmakingConfigClass();

	// Returns the appropriate quickmatch options depending on the NAT type
	QuickmatchOptions GetOptions();

	PlaylistEntry GetNextPlaylistEntry( MatchType matchType, MapId mapToIgnore = MapId::Invalid );
	MatchType GetMatchTypeToHostForGroup( int groupSize );
	MatchTypeVector GetSupportedMatchTypes();

	// Returns how many seconds to wait before breaking apart an incomplete
	// game if no players are full lobby members.  The value is based on how
	// full the game is (pass in 0.75f for 3 players in a 2v2 game; 0.875 for
	// 7 players in a 4v4)
	float GetBreakApartTimeForPercentFull( float gamePercentFull );

	bool IsInitComplete();

	const WCHAR* GetMessageOfTheDay();

private:
	void __fastcall Update();
	void ProcessFile( const char* data, int dataSize );

private:
	char *m_rawData;
	bool m_useLocalConfigFile;

	NatToOptionMap m_natToOptions;
	MatchPlaylists m_matchPlaylists;
	MessagesOfTheDay m_dailyMessages;
};

extern MatchmakingConfigClass MatchmakingConfig;
