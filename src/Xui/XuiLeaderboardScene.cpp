//-----------------------------------------------------------------------------
// Implements our map selection list
//
// ChooseMap.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiLeaderboardScene.h"
#include "XuiLeaderboardList.h"
#include "World\MapManager.h"
#include "Util\Timing.h"
#include <algorithm> // std::sort()
//#include "Pirates.spa.h"

//#include <xuiapp.h> // CXuiListImpl

static BaseFunctor1<int> SetTotal;

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

struct LeaderboardInfo
{
	DWORD			m_stringId;
    const WCHAR*	m_formatText;	// Ex. "All Time, Friends (%d)"
    DWORD			m_viewId;
	bool			m_friends;		// filter by friends?

	const WCHAR* GetFormatText()
	{
		if (m_formatText == NULL)
		{
			m_formatText = StringTable::Lookup( m_stringId );
		}
		return m_formatText;
	}
};

#define STATS_VIEW_PLAYER_MATCH 1
#define STATS_VIEW_PLAYER_MATCH_MONTHLY 2
#define STATS_VIEW_STATS 3

static LeaderboardInfo TheLeaderboards[LeaderboardType::NUM_LEADERBOARDS] =
{
	{ IDS_LEADERBOARD_ALL_FRIENDS, NULL, STATS_VIEW_PLAYER_MATCH, true },
	{ IDS_LEADERBOARD_MONTH_FRIENDS, NULL, STATS_VIEW_PLAYER_MATCH_MONTHLY, true },
	{ IDS_LEADERBOARD_ALL_PLAYERS, NULL, STATS_VIEW_PLAYER_MATCH, false },
	{ IDS_LEADERBOARD_MONTH_PLAYERS, NULL, STATS_VIEW_PLAYER_MATCH_MONTHLY, false },
	{ IDS_LEADERBOARD_HIDDEN, NULL, STATS_VIEW_STATS, false }
};

DWORD GetViewId(LeaderboardType leaderboard)
{
	unsigned index = (unsigned)leaderboard;
	if (index < countof(TheLeaderboards))
	{
		return TheLeaderboards[index].m_viewId;
	}
	return 0; // Invalid
}

const WCHAR* GetViewFormatText(LeaderboardType leaderboard)
{
	unsigned index = (unsigned)leaderboard;
	if (index < countof(TheLeaderboards))
	{
		return TheLeaderboards[index].GetFormatText();
	}
	return StringTable::GetInvalidString();
}

bool IsRankView(LeaderboardType leaderboard)
{
	unsigned index = (unsigned)leaderboard;
	if (index < countof(TheLeaderboards))
	{
		return !TheLeaderboards[index].m_friends;
	}
	return false;
}

bool IsFriendsView(LeaderboardType leaderboard)
{
	unsigned index = (unsigned)leaderboard;
	if (index < countof(TheLeaderboards))
	{
		return TheLeaderboards[index].m_friends;
	}
	return false;
}

//-----------------------------------------------------------------------------
// ItemBlock
//-----------------------------------------------------------------------------

struct ItemBlock
{
	static const int NumRows = 20; // Todo: link to search limit?

	unsigned		m_ticks;
	RankValue		m_start;	// leaderboard index of first item in list
	LeaderboardItem m_itemList[ NumRows ];

	ItemBlock()
	{
		Clear();
	}
	unsigned Size() const
	{
		return countof(m_itemList);
	}
	void Clear()
	{
		m_ticks = 0;
		m_start.Clear();
	}
	bool IsFree() const
	{
		return (m_ticks == 0);
	}
	bool IsValid() const
	{
		return (m_ticks != 0);
	}
	void Initialize(RankValue startIndex)
	{
		m_start = startIndex; // valid leaderboard index (1..N)
		UpdateTicks();
	}
	bool Contains (unsigned index) // 1..N
	{
		if (IsValid())
		{
			return (index >= m_start) && (index < m_start+ItemBlock::NumRows);
		}
		return false;
	}
	void UpdateTicks()
	{
		unsigned t = Timing.FrameCounter;
		m_ticks = (t == 0) ? 1 : t; // disallow invalid (0) time
	}
	LeaderboardItem* GetItem(RankValue index) // 1..N
	{
		unsigned offset = index - m_start;
		ASSERT(IsValid() && offset < ItemBlock::NumRows);
		return &m_itemList[ offset ];
	}
	void Copy(const ItemBlock& block)
	{
		m_start = block.m_start;
#if 1
		XMemCpy(m_itemList, block.m_itemList, sizeof(m_itemList));
#else
		for (int i=0; i<NumRows; ++i)
		{
			m_itemList[i] = block.m_itemList[i];
		}
#endif
	}
	void PreNumber()
	{
		const WCHAR* blank = StringTable::Lookup(IDS_LEADERBOARD_BLANK);
		for (int i=0; i<NumRows; ++i)
		{
			LeaderboardItem* item = &m_itemList[i];
			item->Clear();
			item->m_rank = m_start+i;
			item->m_gamertag.Set(blank);
		}
	}
};

//-----------------------------------------------------------------------------
// TheItemCache
//-----------------------------------------------------------------------------

class ItemCache : public ILeaderboardItemSource
{
	// blocks are intended to be at least a full screen of items
	// having 3 blocks in the cache allows the current block to be loaded
	// as well as the previous and next block...so the user can scroll
	// through the list without seeing (many) gaps or pauses.

	// list index of current user?
	RankValue	m_defaultItem;

	ItemBlock	m_cache[6];	// LRU

	std::vector< RankValue > m_cacheMiss;

public:

	ItemCache()
	{
		if (countof(m_cache) * ItemBlock::NumRows < 101)
		{
			ERROR("Todo: handle CacheMiss and maximum friends view?\n");
		}
	}

	RankValue GetDefault() const
	{
		return m_defaultItem;
	}
	void SetDefault(RankValue rank)
	{
		m_defaultItem = rank;
	}

	bool GetCacheMiss(RankValue& rank)
	{
		for (unsigned i=0; i<m_cacheMiss.size(); ++i)
		{
			RankValue r = m_cacheMiss[i];
			bool notify = false; // do not generate cache misses
			ItemBlock* block = GetItemBlock(r,notify);
			if (block == NULL) // is page still missing?
			{
				rank = r;
				return true;
			}
		}
		m_cacheMiss.clear();
		rank.Clear();
		return false;
	}

	void ClearMisses()
	{
		m_cacheMiss.clear();
	}

	void CacheMiss(RankValue rank)
	{
		// Round item index to top of page.
		int index = rank.ToIndex();
		int page = index - (index%ItemBlock::NumRows);
		Debug::Print("CacheMiss page = %d - %d\n", page, page+ItemBlock::NumRows-1 );
		RankValue pageRank = RankValue::FromInt(page);
		for (unsigned i=0; i<m_cacheMiss.size(); ++i)
		{
			if (m_cacheMiss[i] == pageRank)
			{
				return; // already listed
			}
		}
		m_cacheMiss.push_back( pageRank );
	}

	void Clear()
	{
		m_defaultItem.Clear();

		m_cacheMiss.clear();

		for (unsigned i=0; i<countof(m_cache); ++i)
		{
			m_cache[i].Clear();
		}
	}

	ItemBlock* GetItemBlock(RankValue index, bool notifyMiss)
	{
		// cache last block found
		// high probability for sequential reads
		static ItemBlock* recent = NULL;
		if (recent != NULL)
		{
			if (recent->Contains(index))
			{
				return recent;
			}
		}
		for (unsigned i=0; i<countof(m_cache); ++i)
		{
			ItemBlock* block = &m_cache[i];
			if (block->Contains(index))
			{
				recent = block;
				return block;
			}
		}
		if (notifyMiss)
		{
			CacheMiss( index );
		}
		return NULL;
	}
	virtual LeaderboardItem* GetItem(RankValue index)
	{
		ItemBlock* block = GetItemBlock(index,true);
		if (block != NULL)
		{
			block->UpdateTicks(); // freshen recently-used time for LRU comparisons
			return block->GetItem(index);
		}
		return NULL;
	}
	static bool LRU (ItemBlock* left, ItemBlock* right)
	{
		// LRU = least recently used
		// return (true) if left-block is older than right-block
		return left->m_ticks < right->m_ticks;
	}
	ItemBlock* NewBlock(RankValue start)
	{
		ItemBlock* best = &m_cache[0];
		ASSERT( (start.ToIndex()%ItemBlock::NumRows) == 0 );
		for (int i=1; i<countof(m_cache); ++i)
		{
			ItemBlock* block = &m_cache[i];
			if (block->IsFree() || LRU(block,best))
			{
				best = block;
			}
		}
		best->Clear();
		best->Initialize( start );
		return best;
	}
	int FindIndex(RankValue rank)
	{
		for (unsigned i=0; i<countof(m_cache); ++i)
		{
			ItemBlock* block = &m_cache[i];
			if (block->IsValid())
			{
				for (unsigned k=0; k<ItemBlock::NumRows; ++k)
				{
					if (block->m_itemList[k].m_rank == rank)
					{
						int page = block->m_start.ToIndex();
						return page + k;
					}
				}
			}
		}
		return -1; // not found
	}
};

// GLOBAL
static ItemCache TheItemCache;

//-----------------------------------------------------------------------------
// XuiLeaderboard
//-----------------------------------------------------------------------------

XuiLeaderboard::XuiLeaderboard() : CustomXuiClass(L"Leaderboard", XUI_CLASS_SCENE) 
{
	InitializeMembers();
}

//-----------------------------------------------------------------------------

XuiLeaderboard::~XuiLeaderboard() 
{
}

//-----------------------------------------------------------------------------

void XuiLeaderboard::InitializeMembers()
{
	m_leaderboard = NULL;
	m_boardType = LeaderboardType::Invalid;
	m_changeType = LeaderboardType::Invalid;
	m_findMe = false;
	m_findingFriends = false;
	m_friendsList.Clear();

	m_userIndex = -1;

	m_subTitle = NULL;
	m_leaderList = NULL;
	m_leftArrow = NULL;
	m_rightArrow = NULL;
	m_findButton = NULL;
	m_emptyMessage = NULL;
}

//-----------------------------------------------------------------------------

HRESULT XuiLeaderboard::CreateInstance( HXUIOBJ hObj )
{
	// It's expected that there's only one instance
	// of this class in existence at any given time
	if (m_leaderboard != NULL)
	{
		ERROR("singleton!\n");
		return E_FAIL;
	}

	return S_OK;
}

//-----------------------------------------------------------------------------

bool XuiLeaderboard::HandleInit( HXUIOBJ hObj, void* data )
{
	InitializeMembers();
	m_leaderboard = hObj;

	Timing.PerFrame.Request( Functor<XuiLeaderboard>(this,&XuiLeaderboard::OnUpdate) );

	XuiClass::ItemRef items[] = 
	{
		{ &m_subTitle, "SubTitle" },
		{ &m_leaderList, "Grid" },
		{ &m_leftArrow, "LeftArrow" },
		{ &m_rightArrow, "RightArrow" },
		{ &m_findButton, "FindButton" },	// My Score text on screen
		{ &m_emptyMessage, "EmptyMessage" },
	};
	Xui.FindChildren( hObj, items, countof(items) );

	LeaderList* list = LeaderList::FromObject( m_leaderList );
	if (list == NULL)
	{
		ERROR("Invalid list.\n");
		return false;
	}

	SetTotal = Functor1<XuiLeaderboard,int>(this,&XuiLeaderboard::OnRowsChanged);

	DWORD userIndex = (DWORD)data;
	if (userIndex >= XUSER_MAX_COUNT)
	{
		ERROR("invalid user index\n");
		return false;
	}
	if (XUserGetXUID(userIndex, &m_xuid) != S_OK)
	{
		ERROR("invalid XUID for user");
		return false;
	}

	m_userIndex = userIndex;

	Game.SetMenuLocation( GameClass::ViewingLeaderboard, m_userIndex );

	GetFriends( userIndex );

	ResetBoard( LeaderboardType::AllTimeFriends );

	return false;	// keep passing Init event to anyone else who cares
}

//-----------------------------------------------------------------------------

void XuiLeaderboard::HandleDestroy( HXUIOBJ hObj )
{
	Timing.PerFrame.Cancel( Functor<XuiLeaderboard>(this,&XuiLeaderboard::OnUpdate) );

	InitializeMembers();
	Game.UpdateProfile();
	Game.SetMenuLocation( GameClass::MainMenu, XUSER_INDEX_ANY );
	m_xuid = INVALID_XUID;
}

//-----------------------------------------------------------------------------

unsigned XuiLeaderboard::GetNumRows()
{
	LeaderList* list = LeaderList::FromObject( m_leaderList );
	if (list != NULL)
	{
		return list->GetNumRows();
	}
	return 0;
}

//-----------------------------------------------------------------------------

void XuiLeaderboard::OnRowsChanged(int numRows)
{
	if (m_leaderboard == 0)
	{
		// Todo: TaskManager can have lingering tasks after user closes leaderboard?
		return;
	}
	LeaderList* list = LeaderList::FromObject( m_leaderList );
	if (list != NULL)
	{
		list->SetList(&TheItemCache, numRows);
	}
	UpdateTitle();
	// Show a message if the list is empty.
	m_emptyMessage.SetVisible( numRows == 0 );
	// message only appears after LIVE confirms that list is empty (seems good?)
}

//-----------------------------------------------------------------------------

#include "Util\TaskManager.h"

struct EnumTask : BaseTask
{
	EnumTask()
	{
		m_hEnum = NULL;
		m_pEnumMemory = NULL;
		m_dwBytesEnumMemory = 0;
	}
	~EnumTask()
	{
		if( m_hEnum != NULL )
		{
			CloseHandle( m_hEnum );
			m_hEnum = NULL;
		}
        if( m_pEnumMemory != NULL )
        {
            delete [] m_pEnumMemory;
            m_pEnumMemory = NULL;
            m_dwBytesEnumMemory = 0;
        }
	}
    HRESULT AllocEnumBuffer( DWORD dwBytesEnumMemory )
    {
        HRESULT hResult = S_OK;

        if( m_dwBytesEnumMemory < dwBytesEnumMemory )
        {        
            if( m_pEnumMemory != NULL )
            {
                delete [] m_pEnumMemory;
                m_pEnumMemory = NULL;
                m_dwBytesEnumMemory = 0;
            }

            m_pEnumMemory = new BYTE[ dwBytesEnumMemory ];
            if( m_pEnumMemory == NULL )
            {
                hResult = E_OUTOFMEMORY;
            }
            else
            {
                m_dwBytesEnumMemory = dwBytesEnumMemory;
            }
        }

        return hResult;
    }
protected:
    XOVERLAPPED m_Overlapped;
    HANDLE m_hEnum;
    BYTE*  m_pEnumMemory;
    DWORD  m_dwBytesEnumMemory;
};

//-----------------------------------------------------------------------------

#define MAX_FRIENDS 100

struct FriendsTask : public EnumTask
{
public:
	FriendsTask(DWORD userIndex)
	{
	/*
		m_friendsList.Clear();

		DWORD dwBytesEnumMemory = 0;

		// Create the enumerator
		DWORD dwResult = XFriendsCreateEnumerator(
			userIndex,
			0, MAX_FRIENDS, 
			&dwBytesEnumMemory,
			&m_hEnum
			);

		HRESULT hResult = S_OK;

		if( dwResult != ERROR_SUCCESS )
		{
			hResult = HRESULT_FROM_WIN32( dwResult );
			SetFailed();
			return;
		}

        dwResult = XUserGetXUID( userIndex, &m_Xuid );
        if( dwResult != ERROR_SUCCESS )
        {
            hResult = HRESULT_FROM_WIN32( dwResult );
			SetFailed();
			return;
        }

		if( SUCCEEDED( hResult ) )
		{
			// Allocate the buffer
			hResult = AllocEnumBuffer( dwBytesEnumMemory );
		}

		if( SUCCEEDED( hResult ) )
		{
			// Start the enumeration
			ZeroMemory( &m_Overlapped, sizeof( m_Overlapped ) );
			dwResult = XEnumerate(
				m_hEnum, m_pEnumMemory, m_dwBytesEnumMemory, NULL, &m_Overlapped
				);

			if( dwResult != ERROR_IO_PENDING )
			{
				hResult = HRESULT_FROM_WIN32( dwResult );
			}
		}

		if (hResult != S_OK)
		{
			SetFailed();
		}
	*/
	}
	virtual void Perform()
	{
	/*
		if (!XHasOverlappedIoCompleted( &m_Overlapped ))
		{
			return; // still waiting
		}

		HRESULT hResult = S_OK;
        DWORD dwCount = 0;
        DWORD dwResult = XGetOverlappedResult(
            &m_Overlapped,
            &dwCount,
            TRUE
            );

        // Get a list of friends XUIDs that includes ourselves and
        // excludes friend invitations that are not accepted yet
        if( ( dwResult == ERROR_SUCCESS ) || 
            ( dwResult == ERROR_NO_MORE_FILES ) ||
            ( dwResult == ERROR_FUNCTION_FAILED ) )
        {
            // Note: the XDK says that ERROR_NO_MORE_FILES means that you
            // have no friends. In practice it seems to return
            // ERROR_FUNCTION_FAILED in this case.
            m_friendsList.Clear();
            m_friendsList.Add( m_Xuid );
        }

        if( dwResult == ERROR_SUCCESS )
        {                
            PXONLINE_FRIEND pFriendsEnum = ( PXONLINE_FRIEND )m_pEnumMemory;
            for( DWORD dw = 0; dw < dwCount; ++dw )
            {
                if( ( ( pFriendsEnum[ dw ].dwFriendState & XONLINE_FRIENDSTATE_FLAG_RECEIVEDREQUEST ) == 0 ) &&
                    ( ( pFriendsEnum[ dw ].dwFriendState & XONLINE_FRIENDSTATE_FLAG_SENTREQUEST ) == 0 ) )
                {
                    m_friendsList.Add( pFriendsEnum[ dw ].xuid );
                }
            }
        }

        CloseHandle( m_hEnum );
        m_hEnum = NULL;

		SetSuccess();
	*/
	}
	virtual void TaskFinish()
	{
		if (Callback.IsValid())
		{
			Callback.Call( m_friendsList );
		}
	}
	virtual void TaskFailed()
	{
	}
public:
	BaseFunctor1<FriendsList&> Callback;
private:
	XUID m_Xuid;
	FriendsList m_friendsList;
};

//-----------------------------------------------------------------------------

// Compare two stats rows for sorting
static BOOL CompareRows( const XUSER_STATS_ROW& a, const XUSER_STATS_ROW& b )
{
    // Special case out unranked players
    if( a.dwRank == 0 && b.dwRank == 0 ) return FALSE; // If neither has played, they're equal
    else if( a.dwRank == 0 ) return FALSE;// If A hasn't played, return B first
    else if( b.dwRank == 0 ) return TRUE; // If B hasn't played, return A first

    // If A's rank is lower ( a better score ), this will be negative and A will be first in the list
    return ( a.dwRank < b.dwRank );
}

//-----------------------------------------------------------------------------

static int IsReadingStats = 0; // mutex
static DWORD LastReadStats = 0; // limit reading to N milliseconds

#define READ_STATS_DELAY 501	// milliseconds

struct StatsLock
{
private:
	bool m_locked;
public:
	StatsLock()
	{
		m_locked = false;
	}
	~StatsLock()
	{
		if (m_locked)
		{
			UnLock();
			m_locked = false;
		}
	}
	bool Lock()
	{
		if (!m_locked)
		{
			m_locked = true;
			return (++IsReadingStats == 1);
		}
		return false;
	}
	void UnLock()
	{
		if (m_locked)
		{
			assert(IsReadingStats > 0);
			IsReadingStats--;
			m_locked = false;
		}
	}
};

//-----------------------------------------------------------------------------

struct ReadStatsTask : public EnumTask
{
public:
	ReadStatsTask(LeaderboardType board)
	{
		if (m_locker.Lock()) // don't allow multiple active reads
		{
		/*
			DWORD viewId = GetViewId(board);
			m_StatsSpec.dwViewId = viewId;
			m_StatsSpec.dwNumColumnIds = 2;
			m_StatsSpec.rgwColumnIds[0] = STATS_COLUMN_PLAYER_MATCH_GAMES_TIED;
			m_StatsSpec.rgwColumnIds[1] = STATS_COLUMN_PLAYER_MATCH_GAMES_LOST;
		*/
		}
		else
		{
			SetFailed();
		}
	}
	virtual void TaskFailed()
	{
	}
	DWORD DoReadStats(unsigned numXuids, const XUID* ptrXuids, DWORD* dwBytesEnumMemory)
	{
		return 0;
	/*
        ZeroMemory( &m_Overlapped, sizeof( m_Overlapped ) );

		// Verify not reading too frequently.
		DWORD t = GetTickCount();
		DWORD dt = t - LastReadStats;
		ASSERT(dt >= READ_STATS_DELAY);

        DWORD dwResult = XUserReadStats(
            0, 
            numXuids, ptrXuids,
            1, &m_StatsSpec,
            dwBytesEnumMemory, 
            ( PXUSER_STATS_READ_RESULTS )m_pEnumMemory,
            &m_Overlapped
            );
		return dwResult;
	*/
	}
	bool IsReadComplete()
	{
		if (!XHasOverlappedIoCompleted( &m_Overlapped ))
		{
			return false; // still waiting
		}
		LastReadStats = GetTickCount(); // 500 ms from end of last read
		return true;
	}

protected:
    XUSER_STATS_SPEC m_StatsSpec;
	StatsLock m_locker; // automatically unlocks during deconstruction
};

//-----------------------------------------------------------------------------

struct ReadXuidTask : public ReadStatsTask
{
	ReadXuidTask(LeaderboardType board, XUID xuid) : ReadStatsTask(board)
	{
	/*
		m_xuid = xuid; // value must remain valid for duration of overlapped work

		if (IsComplete()) return; // Failed in base class?

        HRESULT hResult = S_OK;
        DWORD dwBytesEnumMemory = 0;

        // Get the buffer size
        DWORD dwResult = XUserReadStats(
            0, 
            1, &m_xuid,
            1, &m_StatsSpec,
            &dwBytesEnumMemory, NULL,
            NULL
            );

        if( dwResult != ERROR_INSUFFICIENT_BUFFER )
        {
            hResult = HRESULT_FROM_WIN32( dwResult );
        }

        if( SUCCEEDED( hResult ) )
        {
            // Allocate the buffer
            hResult = AllocEnumBuffer( dwBytesEnumMemory );
        }

        if( SUCCEEDED( hResult ) )
        {
            // Start the enumeration
            dwResult = DoReadStats( 1, &m_xuid, &dwBytesEnumMemory );

            if( dwResult != ERROR_IO_PENDING )
            {
                hResult = HRESULT_FROM_WIN32( dwResult );
            }
        }

		if (hResult != S_OK)
		{
			SetFailed();
		}
	*/
	}

	virtual void Perform()
	{
	/*
		if (!IsReadComplete())
		{
			return; // still waiting
		}

        DWORD dwCount = 0;
        DWORD dwResult = XGetOverlappedResult(
            &m_Overlapped,
            &dwCount,
            TRUE
            );

        if( dwResult == ERROR_SUCCESS )
        {
            PXUSER_STATS_READ_RESULTS pStatsEnum = ( PXUSER_STATS_READ_RESULTS )m_pEnumMemory;

            if( pStatsEnum->dwNumViews > 0 )
            {                    
                PXUSER_STATS_VIEW pView = pStatsEnum->pViews;

                if( pView->dwNumRows > 0 )
                {   
                    // Fill in item blocks with the new rows
                    for( DWORD dwRow = 0; dwRow < pView->dwNumRows; ++dwRow )
                    {
                        PXUSER_STATS_ROW pRow = &pView->pRows[ dwRow ];
						if (pRow->xuid == m_xuid)
                        if( pRow->dwRank != 0 ) // don't show players that have not played the game
                        {
							RankValue rank(pRow->dwRank);
							TheItemCache.SetDefault( rank );
							SetSuccess();
							return;
						}
					}
				}
			}
			// Todo: user is not ranked?
			SetFailed();
		}
		else
		{
			SetFailed();
		}
	*/
	}
	virtual void TaskFinish()
	{
	}
private:
	XUID m_xuid;
};

//-----------------------------------------------------------------------------

struct ReadFriendsStatsTask : public ReadStatsTask
{
public:
	ReadFriendsStatsTask(LeaderboardType board, XUID xuid, const FriendsList& friends) : ReadStatsTask(board)
	{
	/*
		m_xuid = xuid;

		if (IsComplete()) return; // Failed in base class?

        HRESULT hResult = S_OK;
        DWORD dwBytesEnumMemory = 0;

        // Get the buffer size
        DWORD dwResult = XUserReadStats(
            0, 
            friends.Count(), friends.GetList(),
            1, &m_StatsSpec,
            &dwBytesEnumMemory, NULL,
            NULL
            );

        if( dwResult != ERROR_INSUFFICIENT_BUFFER )
        {
            hResult = HRESULT_FROM_WIN32( dwResult );
        }

        if( SUCCEEDED( hResult ) )
        {
            // Allocate the buffer
            hResult = AllocEnumBuffer( dwBytesEnumMemory );
        }

        if( SUCCEEDED( hResult ) )
        {
            // Start the enumeration
            dwResult = DoReadStats( friends.Count(), friends.GetList(), &dwBytesEnumMemory );

            if( dwResult != ERROR_IO_PENDING )
            {
                hResult = HRESULT_FROM_WIN32( dwResult );
            }
        }

		if (hResult != S_OK)
		{
			SetFailed();
		}
	*/
	}
	virtual void Perform()
	{
		/*
		if (!IsReadComplete())
		{
			return; // still waiting
		}

        DWORD dwCount = 0;
        DWORD dwResult = XGetOverlappedResult(
            &m_Overlapped,
            &dwCount,
            TRUE
            );

		m_itemList.clear();

        if( dwResult == ERROR_SUCCESS )
        {
            PXUSER_STATS_READ_RESULTS pStatsEnum = ( PXUSER_STATS_READ_RESULTS )m_pEnumMemory;

            if( pStatsEnum->dwNumViews > 0 )
            {                    
                PXUSER_STATS_VIEW pView = pStatsEnum->pViews;

                if( pView->dwNumRows > 0 )
                {   
                    // Sort the friends by rank
                    std::sort( pView->pRows, &pView->pRows[ pView->dwNumRows ], &CompareRows );

					m_itemList.reserve( pView->dwNumRows );

                    // Fill in item blocks with the new rows
                    for( DWORD dwRow = 0; dwRow < pView->dwNumRows; ++dwRow )
                    {
                        PXUSER_STATS_ROW pRow = &pView->pRows[ dwRow ];
                        if( pRow->dwRank != 0 ) // don't show players that have not played the game
                        {
							LeaderboardItem item;
							item.Initialize( *pRow );
							if (item.m_xuid == m_xuid)
							{
								RankValue rank( item.m_rank );
								TheItemCache.SetDefault( rank );
							}
							m_itemList.push_back( item );
						}
					}
				}
			}
			SetSuccess();
		}
		else
		{
			SetFailed();
		}
		*/
	}
	virtual void TaskFinish()
	{
		if (Callback.IsValid())
		{
			Callback.Call( m_itemList );
		}
	}
public:
	BaseFunctor1< LeaderboardItemList& > Callback;
private:
	XUID m_xuid;
	LeaderboardItemList m_itemList;
};

//-----------------------------------------------------------------------------

struct ReadStatsByRankTask : public ReadStatsTask
{
public:
	ReadStatsByRankTask(LeaderboardType board, RankValue start) : ReadStatsTask(board)
	{
	/*
		m_startIndex = start;

		if (IsComplete()) return; // Failed in base class?

        HRESULT hResult = S_OK;
        DWORD dwBytesEnumMemory = 0;

        DWORD dwResult = XUserCreateStatsEnumeratorByRank(
            0,                       // Current title ID
            start,                   // Index to start enumerating from
			ItemBlock::NumRows,      // Number of rows to retrieve
            1,                       // One stats spec
            &m_StatsSpec,            // Stats spec,
            &dwBytesEnumMemory,      // Size of buffer
            &m_hEnum );              // Enumeration handle

        if( dwResult != ERROR_SUCCESS )
        {
            hResult = HRESULT_FROM_WIN32( dwResult );
        }
		else
		{
			// Allocate the buffer
			hResult = AllocEnumBuffer( dwBytesEnumMemory );

			if( SUCCEEDED( hResult ) )
			{
				// Start the enumeration
				ZeroMemory( &m_Overlapped, sizeof( m_Overlapped ) );
				dwResult = XEnumerate(m_hEnum, m_pEnumMemory, m_dwBytesEnumMemory, NULL, &m_Overlapped);
				if( dwResult != ERROR_IO_PENDING )
				{
					hResult = HRESULT_FROM_WIN32( dwResult );
				}
			}
		}
		if (hResult != S_OK)
		{
			SetFailed();
		}
		else
		{
			m_block = TheItemCache.NewBlock( m_startIndex );
			m_block->PreNumber();
		}
	*/
	}
	virtual void Perform()
	{
	/*
		if (!IsReadComplete())
		{
			return; // still waiting
		}

        DWORD dwCount = 0;
        DWORD dwResult = XGetOverlappedResult(
            &m_Overlapped,
            &dwCount,
            TRUE
            );

		m_itemBlock.Clear();

        if( dwResult == ERROR_SUCCESS )
        {
            PXUSER_STATS_READ_RESULTS pStatsEnum = ( PXUSER_STATS_READ_RESULTS )m_pEnumMemory;

            if( pStatsEnum->dwNumViews > 0 )
            {                    
                PXUSER_STATS_VIEW pView = pStatsEnum->pViews;

				if (SetTotal.IsValid())
				{
					SetTotal.Call( pView->dwTotalViewRows );
				}

                if( pView->dwNumRows > 0 )
                {   
					m_itemBlock.Initialize(m_startIndex);

                    // Fill in item blocks with the new rows
                    //ItemBlock* pBlock = NULL;
                    for( DWORD dwRow = 0; dwRow < pView->dwNumRows; ++dwRow )
                    {
                        PXUSER_STATS_ROW pRow = &pView->pRows[ dwRow ];
                        if( pRow->dwRank != 0 ) // don't show players that have not played the game
                        {
							RankValue rank( m_startIndex + dwRow );
							LeaderboardItem* item = m_itemBlock.GetItem( rank );
							item->Initialize( *pRow );
						}
					}
				}
			}
			SetSuccess();
		}
		else
		{
			SetFailed();
		}
	*/
	}
	virtual void TaskFinish()
	{
		ItemBlock* block = m_block;
		if (block == NULL)
		{
			block = TheItemCache.GetItemBlock( m_startIndex, false );
		}
		if (block != NULL)
		{
			block->Copy( m_itemBlock );
		}
		m_block = block;
	}
private:
	ItemBlock* m_block;
	RankValue m_startIndex;
	ItemBlock m_itemBlock;
};

//-----------------------------------------------------------------------------

void XuiLeaderboard::GetFriends( DWORD userIndex )
{
	// Not already searching?
	if (m_findingFriends == false)
	{
		m_findingFriends = true;

		FriendsTask* task = new FriendsTask(userIndex);
		task->Callback = Functor1<XuiLeaderboard,FriendsList&>(this,&XuiLeaderboard::SetFriends);
		TaskManager.AddTask(task);
	}
}

//-----------------------------------------------------------------------------

void XuiLeaderboard::SetFriends(FriendsList& friends)
{
	m_friendsList = friends;
	m_findingFriends = false;
	// now that friends is valid, initiate reading stats
	TryRead();
}

//-----------------------------------------------------------------------------

void XuiLeaderboard::SetStats(LeaderboardItemList& stats)
{
	LeaderList* grid = LeaderList::FromObject( m_leaderList );
	if( grid != NULL )
	{
		grid->Clear();
		grid->SetList( &TheItemCache, stats.size() );
		grid->SelectLine(0); // Todo: current player index?

		for (unsigned i=0; i<stats.size(); ++i)
		{
			RankValue rank = RankValue::FromInt(i);
			LeaderboardItem* item = TheItemCache.GetItem( rank );
			if (item == NULL)
			{
				ItemBlock* block = TheItemCache.NewBlock( rank );
				item = block->GetItem( rank );
			}
			item->Copy( stats[i] );
		}

		if (SetTotal.IsValid())
		{
			SetTotal.Call( grid->GetNumRows() );
		}

		// Todo: set text messages?
		// "Nobody is ranked yet on this leaderboard."
		// "You are not ranked yet on this leaderboard."
		// "You friends are not ranked yet on this leaderboard."
	}
}

//-----------------------------------------------------------------------------

void XuiLeaderboard::TryRead()
{
	if (IsRankView(m_boardType))
	{
		if (!IsReading())
		{
			ReadStatsByRankTask* task = new ReadStatsByRankTask( m_boardType, RankValue(1) );
			TaskManager.AddTask( task );
		}
		else
		{
			WARNING("Unable to ReadStatsByRank\n");
		}
	}
	else if (IsFriendsView(m_boardType))
	{
		if (!IsReading())
		{
			ReadFriendsStatsTask* task = new ReadFriendsStatsTask( m_boardType, m_xuid, m_friendsList );
			task->Callback = Functor1<XuiLeaderboard,LeaderboardItemList&>(this,&XuiLeaderboard::SetStats);
			TaskManager.AddTask(task);
		}
		else
		{
			WARNING("Unable to ReadFriendsStats\n");
		}
	}
}

//-----------------------------------------------------------------------------

void XuiLeaderboard::ResetBoard(LeaderboardType board)
{
	if (m_boardType == board)
	{
		return; // already
	}

	LeaderList* grid = LeaderList::FromObject( m_leaderList );
	if (grid != NULL)
	{
		grid->Clear();
		grid->SelectLine(0);
		grid->SetTopItem(0);
	}

	TheItemCache.Clear();

	if (IsReading())
	{
		// Cannot change until pending read completes
		// otherwise old stats get written into new page.
		m_changeType = board;
		return;
	}

	m_boardType = board;

	TryRead();

	if (IsFriendsView(board))
	{
		 unsigned rows = GetNumRows();
		 ASSERT(rows < 20);
	}

	UpdateTitle();

	m_findMe = false; // try and find player in the leaderboard
}

//-----------------------------------------------------------------------------

struct RectFloat
{
	float X,Y;
	float Width,Height;

	static RectFloat GetRect( HXUIOBJ obj )
	{
		RectFloat result;
		D3DXVECTOR3 pos;
		HRESULT hr = XuiElementGetPosition( obj, &pos );
		ASSERT(hr == S_OK);
		result.X = pos.x;
		result.Y = pos.y;
		hr = XuiElementGetBounds( obj, &result.Width, &result.Height );
		ASSERT(hr == S_OK);
		D3DXVECTOR3 scale;
		hr = XuiElementGetScale( obj, &scale );
		ASSERT(hr == S_OK);
		result.Width *= scale.x;
		result.Height *= scale.y;
		return result;
	}
};

//-----------------------------------------------------------------------------

void XuiLeaderboard::UpdateTitle()
{
	// "This Month, Friends (15,025)"
	WCHAR buffer[256];
	unsigned numRows = GetNumRows();
	const WCHAR* format = GetViewFormatText( m_boardType );
	swprintf_s(buffer, format, numRows);
	m_subTitle.SetText(buffer);

	// Place right arrow after variable-length title.
	RectFloat textRect = RectFloat::GetRect( m_subTitle );
	RectFloat arrow = RectFloat::GetRect( m_leftArrow );
	XUIRect rect;
	HRESULT hr = XuiTextElementMeasureText(m_subTitle, buffer, &rect);
	ASSERT(hr == S_OK);
	D3DXVECTOR3 posLeft;
	D3DXVECTOR3 posRight;
	m_leftArrow.GetPosition(&posLeft); // Y coordinate
	m_rightArrow.GetPosition(&posRight); // Y coordinate
	// Assume text is centered
	float textLeft = textRect.X + (textRect.Width - rect.right)/2;
	float textRight = textLeft + rect.right;
	const float Pad = 8;
	posLeft.x = textLeft - Pad - arrow.Width;
	m_leftArrow.SetPosition(&posLeft);
	posRight.x = textRight + Pad;
	m_rightArrow.SetPosition(&posRight);
}

//-----------------------------------------------------------------------------

bool XuiLeaderboard::HandlePress( HXUIOBJ hObj, BYTE userIndex )
{
	if (hObj == m_leaderList)
	{
		// Select user in leaderboard -> display GamerCard.
		LeaderList* list = LeaderList::FromObject( m_leaderList );
		if (list != NULL)
		{
			int sel = list->GetCurSel();
			RankValue rank = RankValue::FromInt(sel);
			LeaderboardItem* item = TheItemCache.GetItem( rank );
			if (item != NULL)
			{
				XShowGamerCardUI( userIndex, item->m_xuid ); 
				return true;
			}
		}
	}
	else if (hObj == m_findButton)
	{
		RankValue rank = TheItemCache.GetDefault();
		if (rank.IsValid())
		{
			int line = -1;
			if (IsFriendsView(m_boardType))
			{
				line = TheItemCache.FindIndex(rank);
			}
			else
			{
				line = rank.ToIndex();
			}
			if (line != -1)
			{
				LeaderList* list = LeaderList::FromObject( m_leaderList );
				if (list != NULL)
				{
					list->SelectLine( line );
					list->EnsureVisible( line );
				}
			}
		}
		else // ReadXuidTask not complete
		{
			// if you haven't played with match-making, you won't be listed in the leaderboard.
			WARNING("Current player is not ranked, or request is pending.\n");
		}
	}
	return false;
}

//-----------------------------------------------------------------------------

void XuiLeaderboard::OnPrevPage()
{
	int adjust = (m_boardType == 0) ? +4-1 : -1;
	ResetBoard( LeaderboardType(m_boardType+adjust) );
}
void XuiLeaderboard::OnNextPage()
{
	int adjust = (m_boardType == 3) ? +1-4 : +1;
	ResetBoard( LeaderboardType(m_boardType+adjust) );
}

//-----------------------------------------------------------------------------

bool XuiLeaderboard::HandleKeyDown(BYTE userIndex, DWORD keyCode)
{
	bool handled = false;
	switch (keyCode)
	{
		case VK_PAD_LSHOULDER:
		//case VK_PAD_LTRIGGER:
			// PageUp()
			handled = true;
			break;
		case VK_PAD_RSHOULDER:
		//case VK_PAD_RTRIGGER:
			// PageDown()
			handled = true;
			break;
	}
	return handled;
}

//-----------------------------------------------------------------------------

bool XuiLeaderboard::HandleControlNavigate( XUIMessageControlNavigate* pData )
{
	LeaderList* grid = LeaderList::FromObject( m_leaderList );
	if (grid != NULL)
	{
		switch (pData->nControlNavigate)
		{
		case XUI_CONTROL_NAVIGATE_LEFT:
			// Navigate to same control to simulate Tabbed control.
			pData->hObjDest = grid->m_hObj;
			OnPrevPage();
			return true;
		case XUI_CONTROL_NAVIGATE_RIGHT:
			// Navigate to same control to simulate Tabbed control.
			pData->hObjDest = grid->m_hObj;
			OnNextPage();
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------

bool XuiLeaderboard::IsReading()
{
	if (IsReadingStats || m_findingFriends)
	{
		return true;
	}
	DWORD curTime = GetTickCount();
	DWORD delay = GetTickCount() - LastReadStats;
	if (delay < READ_STATS_DELAY)
	{
		return true;
	}
	return false;
}

#include "Network\SignIn.h"

void XuiLeaderboard::OnUpdate()
{
	if (!SignIn.IsSignedInToLive( m_userIndex ))
	{
		HXUIOBJ back = XuiSceneGetBackScene( m_leaderboard );
		if (XuiHandleIsValid(back))
		{
			DWORD message = SignIn.IsSignedIn(m_userIndex) ? IDS_LOST_CONNECTION_WHILE_IN_LEADERBOARD : IDS_SIGNED_OUT_WHILE_IN_LEADERBOARD;
			DisplayAlertDialog( (BYTE)m_userIndex, m_leaderboard, AlertDialogStyle::OK, message );
			
			HRESULT hr = XuiSceneNavigateBack(m_leaderboard, back, XUSER_INDEX_ANY);
			ASSERT(hr == S_OK);
		}
		else
		{
			XuiDestroyObject(m_leaderboard);
		}
		return;
	}

	// Try and finish a pending page turn?
	if (m_changeType != LeaderboardType::Invalid)
	{
		if (!IsReading())
		{
			LeaderboardType next = m_changeType;
			m_changeType = LeaderboardType::Invalid;
			ResetBoard( next );
		}
	}

	if (!IsReading())
	{
		if (IsRankView(m_boardType))
		{
			RankValue rank;
			if (TheItemCache.GetCacheMiss(rank))
			{
				ReadStatsByRankTask* task = new ReadStatsByRankTask( m_boardType, rank );
				TaskManager.AddTask( task );
			}
			// PISAAC clear old cache misses
			// the currently visible rows will get logged each frame
			TheItemCache.ClearMisses();
		}
	}

	// Support for Find button
	if (!IsReading())
	{
		RankValue rank = TheItemCache.GetDefault();
		if (!rank.IsValid())
		{
			// Only search once per board, default remains invalid when players is not listed.
			if (m_findMe == false)
			{
				ReadXuidTask* work = new ReadXuidTask( m_boardType, m_xuid );
				TaskManager.AddTask( work );

				m_findMe = true;
			}
		}
	}

	// if list is empty try reading again?
	// first attempt can fail when changing pages during a previous read
	if (!IsReading())
	{
		if (GetNumRows() == 0)
		{
			TryRead();
		}
	}
}

//-----------------------------------------------------------------------------

bool XuiLeaderboard::HandleSelectionChanged( HXUIOBJ hObj, int oldItem, int newItem )
{
	if (!IsReading())
	{
		if (IsRankView( m_boardType ))
		{
			int start = newItem - (newItem % ItemBlock::NumRows);
			RankValue rank = RankValue::FromInt(start);
			ItemBlock* block = TheItemCache.GetItemBlock(rank,true);
			if (block == NULL) // not in cache?
			{
				// Cache miss logged!
			}
			else // try and preload the next block?
			{
				int limit = GetNumRows();
				int next = (newItem > oldItem) ? start+ItemBlock::NumRows : start-ItemBlock::NumRows;
				if (next > 0 && next < limit)
				{
					RankValue nextRank = RankValue::FromInt( next );
					if (TheItemCache.GetItemBlock( nextRank, true ) == NULL)
					{
						// Cache miss logged!
					}
				}
			}
		}
	}
	return false;
}

//-----------------------------------------------------------------------------

void XuiLeaderboard::RegisterControls()
{
	LeaderList::Register();
}
