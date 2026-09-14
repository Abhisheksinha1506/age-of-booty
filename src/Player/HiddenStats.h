#pragma once

//-----------------------------------------------------------------------------

struct HiddenStatsEnum
{
	enum Enum
	{
		NumStatWrites,		// not used in code, but this makes this enum match up with columns in leaderboard

		StartedChallengeFlags,		// bit flags to remember which challenges have been tried
		CompletedChallengeFlags,	// bit flags for completed challenges

		LocalGamesStarted,
		SysLinkGamesStarted,
		LivePlayerMatchGamesStarted,
		LivePrivateGamesStarted,

		TwoWaySplitScreenGamesStarted,
		ThreeWaySplitScreenGamesStarted,
		FourWaySplitScreenGamesStarted,
		GamesWithAiTeammates,
		GamesWithAnyAi,

		GamesWithOriginalMaps,
		GamesWithDlcMaps,
		GamesWithCustomMaps,

		// Trial Stats...
		T_StartedChallengeFlags,
		T_CompletedChallengeFlags,

		T_LocalGamesStarted,
		T_SysLinkGamesStarted,
		T_LivePlayerMatchGamesStarted,
		T_LivePrivateGamesStarted,


		NUM_STATS
	};
};
typedef HiddenStatsEnum::Enum HiddenStat;

//-----------------------------------------------------------------------------

struct HiddenStatsData
{
	HiddenStatsData()
	{
		ZeroMemory( this, sizeof(HiddenStatsData) );
	}
	void Reset()
	{
		int started_flag = GetStat(HiddenStat::StartedChallengeFlags);
		int completed_flag = GetStat(HiddenStat::CompletedChallengeFlags);

		ZeroMemory( this, sizeof(HiddenStatsData) );

		SetStat(HiddenStat::StartedChallengeFlags, started_flag);
		SetStat(HiddenStat::CompletedChallengeFlags, completed_flag);
	}
	void AddStats( const HiddenStatsData &stats );
	void AddStat( HiddenStat stat, int delta = 1 );
	void SetStat( HiddenStat stat, int value );
	int GetStat( HiddenStat stat ) const;

	// Turn on the bit saying that the current adventure was started
	void StartedAdventure();
	// Turn on the bit saying that the current adventure was beaten
	void BeatAdventure();

	// Stats values -----------------------------
	int m_allStats[HiddenStat::NUM_STATS];

	//int NatType;
	//int MapsSaved;
};

//-----------------------------------------------------------------------------

class HiddenStatsClass
{
public:
	HiddenStatsClass() {}

	// Updates the hidden stats when a new game starts.  This should be called
	// during PlayMode::Begin to make sure there's enough information for it to
	// discover what type of game is being started, how many players are in the
	// game and other such info.
	void RecordGameStartingStats();
	DWORD GetLeaderboardPropertyFromStat( HiddenStat stat );
	void Start();

private:
	void Update();
	void ProcessStats( const XUSER_STATS_VIEW &view );
	void RefreshDisplay();
};

extern HiddenStatsClass HiddenStats;
