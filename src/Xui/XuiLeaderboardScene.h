#pragma once

#include "CustomXuiClass.h"

class LeaderboardItem;
typedef std::vector<LeaderboardItem> LeaderboardItemList;

//-----------------------------------------------------------------------------

struct LeaderboardTypeEnum
{
	enum Enum
	{
		AllTimeFriends,
		ThisMonthFriends,
		AllTimePlayers,
		ThisMonthPlayers,
		Stats,

		NUM_LEADERBOARDS,

		Invalid=-1
	};
};
typedef LeaderboardTypeEnum::Enum LeaderboardType;

//-----------------------------------------------------------------------------

struct FriendsList
{
private:
	int m_count;
	XUID m_list[101]; // maximum of 100 friends (plus a slot for self)
public:
	FriendsList()
	{
		m_count = 0;
	}
	void Clear()
	{
		m_count = 0;
	}
	int Count() const
	{
		return m_count;
	}
	const XUID* GetList() const
	{
		return m_list;
	}
	void operator= (const FriendsList& friends)
	{
		m_count = friends.m_count;
		for (int i=0; i<m_count; ++i)
		{
			m_list[i] = friends.m_list[i];
		}
	}
	void Add(XUID xuid)
	{
		if (m_count < countof(m_list))
		{
			m_list[m_count++] = xuid;
		}
	}
};

//-----------------------------------------------------------------------------

class XuiLeaderboard : public CustomXuiClass
{
public:

	XuiLeaderboard();
	virtual ~XuiLeaderboard();

	static void RegisterControls();

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj, void* data );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandleKeyDown(BYTE userIndex, DWORD keyCode);
	virtual bool HandleControlNavigate( XUIMessageControlNavigate* pData );
	virtual bool HandleSelectionChanged( HXUIOBJ hObj, int oldItem, int newItem );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

	// Page up/down current view.
	void OnPageUp();
	void OnPageDown();
	void OnTopItemChanged( int lineIndex );

	// Page through the leaderboard views.
	void OnPrevPage();
	void OnNextPage();

	void __fastcall OnUpdate(); // called once per frame by timer callback

	void __fastcall OnRowsChanged(int numRows);

	void SelectLine( int lineIndex );

	unsigned GetNumRows();
	
private:

	bool IsReading();

	void InitializeMembers();

	void ResetBoard(LeaderboardType board);
	void TryRead();

	void UpdateTitle();

	void UpdateFriends();
	void UpdateLeaders();

	// build list of friends for the current user
	// called once upon entering leaderboard
	void GetFriends( DWORD userIndex );

	void __fastcall SetFriends(FriendsList& friends);
	void __fastcall SetStats(LeaderboardItemList& stats);

private:

	FriendsList m_friendsList;

	HXUIOBJ m_leaderboard;

	bool m_findingFriends;

	XuiStateObject m_subTitle;
	XuiStateObject m_leaderList;
	XuiStateObject m_leftArrow;
	XuiStateObject m_rightArrow;
	XuiStateObject m_findButton;
	XuiStateObject m_emptyMessage;

	LeaderboardType m_boardType; // which leaderboard is being viewwed

	bool m_findMe; // true = already searched for the "Find Me" stats

	// transition is required to handle page turn while read is pending
	LeaderboardType m_changeType; 

	// which controller/player is using the interface
	DWORD m_userIndex;
	XUID m_xuid;
};
