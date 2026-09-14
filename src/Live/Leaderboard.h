#pragma once

struct LeaderboardTypeEnum
{
	enum Enum
	{
		PlayerMatch,
		PlayerMatchMonthly,
		RankedMatch,
		Stats,

		NUM_LEADERBOARDS
	};
};
typedef LeaderboardTypeEnum::Enum LeaderboardType;

extern PXUSER_STATS_READ_RESULTS ReadLeaderboard( LeaderboardType leaderboard, INT idx, XUID xuid );
