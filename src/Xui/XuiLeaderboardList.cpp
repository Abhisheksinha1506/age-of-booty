//-----------------------------------------------------------------------------
// Implements our map selection list
//
// ChooseMap.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiLeaderboardList.h"
#include "World\MapManager.h"
#include "Util\Timing.h"
#include <algorithm> // std::sort()

static EventSourceType<int> SelectCard;

//-----------------------------------------------------------------------------
// LeaderList
//-----------------------------------------------------------------------------

HRESULT LeaderList::OnInit(XUIMessageInit *pInitData, BOOL &bHandled)
{
	SetInstance();
	bHandled = TRUE;
	return S_OK;
}

HRESULT LeaderList::OnGetItemCountAll(XUIMessageGetItemCount *pGetItemCountData, BOOL &bHandled)
{
	pGetItemCountData->cItems = m_maxRows;
	bHandled = TRUE;
	return S_OK;
}

#ifndef RETAIL_BUILD
static int TestRank = 0;
static int TestWins = 0;
#endif

HRESULT LeaderList::OnGetSourceDataText(XUIMessageGetSourceText *pGet, BOOL &bHandled)
{
	// NOTE: okay to return pointers to static buffer since they are used and not held.
	static WCHAR buffer[128];
	const LeaderboardItem* item = GetItem( pGet->iItem );
	if (item != NULL)
	{
		switch( pGet->iData )
		{
		case COLUMN_RANK:
			_itow_s( item->m_rank, buffer, countof(buffer), 10 );
#ifndef RETAIL_BUILD
			if (TestRank != 0)
			{
				_itow_s( TestRank, buffer, countof(buffer), 10 );
			}
#endif
            pGet->szText = buffer;
			break;
		case COLUMN_GAMERTAG:
			pGet->szText = item->m_gamertag;
			break;
		case COLUMN_WINS:
			_itow_s( item->m_wins, buffer, countof(buffer), 10 );
            pGet->szText = buffer;
			break;
		case COLUMN_TIES:
			_itow_s( item->m_ties, buffer, countof(buffer), 10 );
            pGet->szText = buffer;
			break;
		case COLUMN_LOSSES:
			_itow_s( item->m_losses, buffer, countof(buffer), 10 );
            pGet->szText = buffer;
			break;
		case COLUMN_GAMES:
			{
				int games = item->m_wins + item->m_ties + item->m_losses;
				_itow_s( games, buffer, countof(buffer), 10 );
				pGet->szText = buffer;
			}
			break;
		}
#ifndef RETAIL_BUILD
		if (TestWins != 0 && (pGet->iData >= COLUMN_WINS))
		{
			_itow_s( TestWins, buffer, countof(buffer), 10 );
			pGet->szText = buffer;
		}
#endif
		bHandled = TRUE;
	}
	else // at least show rank value while downloading stats
	{
		if (unsigned(pGet->iItem) < m_maxRows)
		{
			if( pGet->iData == COLUMN_RANK)
			{
				// Todo: rank values is only accurate for non-friend lists?
				int rank = pGet->iItem+1;
				_itow_s( rank, buffer, countof(buffer), 10 );
				pGet->szText = buffer;
			}
			bHandled = true;
		}
	}
	return S_OK;
}

#ifndef RETAIL_BUILD

#include "Util\DebugChannel.h"

VOID TestLeaderboardCmd(int argc, char* argv[])
{
	if (argc >= 2) TestRank = atoi(argv[1]);
	if (argc >= 3) TestWins = atoi(argv[2]);
	DebugChannel.Printf("Rank = %d\n", TestRank);
	DebugChannel.Printf("Wins = %d\n", TestWins);
}

CONSOLE("TestLeaderboard",TestLeaderboardCmd,"Test big numbers in leaderboard");

#endif

//-----------------------------------------------------------------------------

const LeaderboardItem* LeaderList::GetItem (int index) // 0..MAX-1
{
	if (m_itemList != NULL)
	{
		if ((unsigned)index < m_maxRows)
		{
			RankValue lead = RankValue::FromInt(index);
			return m_itemList->GetItem( lead );
		}
	}
	return NULL;
}
