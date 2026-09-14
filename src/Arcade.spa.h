////////////////////////////////////////////////////////////////////
//
// .\Arcade.spa.h
//
// Auto-generated on Friday, 09 November 2007 at 13:14:26
// XLAST project version 1.0.87.0
// SPA Compiler version 2.0.6534.0
//
////////////////////////////////////////////////////////////////////

#ifndef __PIRATES_BOOTY_SPA_H__
#define __PIRATES_BOOTY_SPA_H__

#ifdef __cplusplus
extern "C" {
#endif

//
// Title info
//

#define TITLEID_PIRATES_BOOTY                       0x584108F0

//
// Context ids
//
// These values are passed as the dwContextId to XUserSetContext.
//

#define CONTEXT_MAP                                 2

//
// Context values
//
// These values are passed as the dwContextValue to XUserSetContext.
//

// Values for CONTEXT_MAP

#define CONTEXT_MAP_MAP01                           0
#define CONTEXT_MAP_MAP02                           1

// Values for X_CONTEXT_PRESENCE

#define CONTEXT_PRESENCE_MENU                       0
#define CONTEXT_PRESENCE_LOBBY                      1
#define CONTEXT_PRESENCE_PLAYING                    2
#define CONTEXT_PRESENCE_POSTGAME                   3

// Values for X_CONTEXT_GAME_MODE

#define CONTEXT_GAME_MODE_DEATHMATCH                0
#define CONTEXT_GAME_MODE_COOPERATIVE               1
#define CONTEXT_GAME_MODE_TEAM_BATTLE               2

//
// Property ids
//
// These values are passed as the dwPropertyId value to XUserSetProperty
// and as the dwPropertyId value in the XUSER_PROPERTY structure.
//

#define PROPERTY_GAMES_PLAYED                       0x10000007
#define PROPERTY_GAMES_LOST                         0x1000000A
#define PROPERTY_GAMES_WON                          0x20000008

//
// Achievement ids
//
// These values are used in the dwAchievementId member of the
// XUSER_ACHIEVEMENT structure that is used with
// XUserWriteAchievements and XUserCreateAchievementEnumerator.
//

#define ACHIEVEMENT_ACHIEVE01                       1
#define ACHIEVEMENT_ACHIEVE02                       2
#define ACHIEVEMENT_ACHIEVE03                       3
#define ACHIEVEMENT_ACHIEVE04                       4
#define ACHIEVEMENT_ACHIEVE05                       5
#define ACHIEVEMENT_ACHIEVE06                       6
#define ACHIEVEMENT_ACHIEVE07                       7
#define ACHIEVEMENT_ACHIEVE08                       8
#define ACHIEVEMENT_ACHIEVE09                       9
#define ACHIEVEMENT_ACHIEVE10                       10
#define ACHIEVEMENT_ACHIEVE11                       11
#define ACHIEVEMENT_ACHIEVE12                       12

//
// Stats view ids
//
// These are used in the dwViewId member of the XUSER_STATS_SPEC structure
// passed to the XUserReadStats* and XUserCreateStatsEnumerator* functions.
//

// Skill leaderboards for ranked game modes

#define STATS_VIEW_SKILL_RANKED_DEATHMATCH          0xFFFF0000
#define STATS_VIEW_SKILL_RANKED_COOPERATIVE         0xFFFF0001
#define STATS_VIEW_SKILL_RANKED_TEAM_BATTLE         0xFFFF0002

// Skill leaderboards for unranked (standard) game modes

#define STATS_VIEW_SKILL_STANDARD_DEATHMATCH        0xFFFE0000
#define STATS_VIEW_SKILL_STANDARD_COOPERATIVE       0xFFFE0001
#define STATS_VIEW_SKILL_STANDARD_TEAM_BATTLE       0xFFFE0002

// Title defined leaderboards

#define STATS_VIEW_OVERALL                          9

//
// Stats view column ids
//
// These ids are used to read columns of stats views.  They are specified in
// the rgwColumnIds array of the XUSER_STATS_SPEC structure.  Rank, rating
// and gamertag are not retrieved as custom columns and so are not included
// in the following definitions.  They can be retrieved from each row's
// header (e.g., pStatsResults->pViews[x].pRows[y].dwRank, etc.).
//

// Column ids for OVERALL

#define STATS_COLUMN_OVERALL_LOSSES                 1

//
// Matchmaking queries
//
// These values are passed as the dwProcedureIndex parameter to
// XSessionSearch to indicate which matchmaking query to run.
//

#define SESSION_MATCH_QUERY_FIND_MATCHES            0

//
// Gamer pictures
//
// These ids are passed as the dwPictureId parameter to XUserAwardGamerTile.
//



#ifdef __cplusplus
}
#endif

#endif // __PIRATES_BOOTY_SPA_H__


