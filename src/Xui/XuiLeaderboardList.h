#pragma once
#include "Live\Gamertag.h"
//#include <xuiapp.h> // CXuiListImpl

//-----------------------------------------------------------------------------

// Leaderboard rank is not zero-based
// use this structure for function parameters to avoid confusion with list index values
struct RankValue
{
	RankValue()
	{
		Value = 0; // Invalid
	}
	explicit RankValue(int rank)
	{
		ASSERT(rank > 0); // valid?
		Value = rank;
	}
	bool IsValid() const
	{
		return (Value > 0);
	}
	void Clear()
	{
		Value = 0; // invalid
	}
	operator unsigned () const
	{
		return Value;
	}
	int ToIndex() const // Convert 1..N -> 0..N-1
	{
		if (Value > 0)
		{
			return Value-1;
		}
		return 0;
	}
	static RankValue FromInt(int index)
	{
		return RankValue(index+1); // Convert 0..N-1 -> 1..N
	}
private:
	unsigned Value; // aka Leaderboard index = 1..N (zero is not valid)
};

//-----------------------------------------------------------------------------

enum
{
	COLUMN_RANK,
	COLUMN_GAMERTAG,
	COLUMN_WINS,
	COLUMN_TIES,
	COLUMN_LOSSES,
	COLUMN_GAMES,
	NUM_COLUMNS,
};

//-----------------------------------------------------------------------------

class LeaderboardItem
{
public:

	DWORD m_rank; // 1..N
	DWORD m_wins;
	DWORD m_ties;
	DWORD m_losses;
	Gamertag m_gamertag;
	XUID  m_xuid;

public:

	void Clear()
	{
		ZeroMemory(this, sizeof(*this));
	}

	void Copy(const LeaderboardItem& item)
	{
		XMemCpy(this, &item, sizeof(item));
	}

	void Initialize(const XUSER_STATS_ROW& row)
	{
		m_rank = row.dwRank;
		m_wins = (int)row.i64Rating;
		m_ties = (int)row.pColumns[0].Value.i64Data;
		m_losses = (int)row.pColumns[1].Value.i64Data;
		m_gamertag.Set( row.szGamertag );
		m_xuid = row.xuid;
	}
};

//-----------------------------------------------------------------------------

struct ILeaderboardItemSource // interface
{
	virtual LeaderboardItem* GetItem(RankValue rank) = 0; // 1..MAX
};

//-----------------------------------------------------------------------------

class LeaderList : public CXuiListImpl
{
	public:

		XUI_IMPLEMENT_CLASS(LeaderList, L"LeaderList", XUI_CLASS_LIST);

	public:

		LeaderList()
		{
			Clear();
			m_itemList = NULL;
		}

		virtual ~LeaderList() {} // nothing

		void SetList(ILeaderboardItemSource* source, unsigned numRows)
		{
			m_itemList = source;
			m_maxRows = numRows;
			InsertItems(0,numRows); // inform XUI of change
		}

		HRESULT OnInit(XUIMessageInit *pInitData, BOOL &bHandled);
		//HRESULT OnDestroy(void);

		// These get called every frame
		HRESULT OnGetItemCountAll(XUIMessageGetItemCount *pGetItemCountData, BOOL &bHandled);
		HRESULT OnGetSourceDataText(XUIMessageGetSourceText *pGetSourceTextData, BOOL &bHandled);

		XUI_BEGIN_MSG_MAP()
			XUI_ON_XM_INIT(OnInit)
			//XUI_ON_XM_DESTROY(OnDestroy)
			XUI_ON_XM_GET_ITEMCOUNT_ALL(OnGetItemCountAll)
			XUI_ON_XM_GET_SOURCE_TEXT(OnGetSourceDataText)
		XUI_END_MSG_MAP()

		void Clear()
		{
			m_maxRows = 0;
			InsertItems(0,0);
		}
		unsigned GetNumRows()
		{
			return m_maxRows;
		}

		const LeaderboardItem* GetItem (int index); // 0..MAX-1

		int GetSelected()
		{
			return XuiListGetCurSel(m_hObj, NULL);
		}

		bool IsLineVisible( unsigned lineIndex )
		{
			int top = GetTopItem();
			int vis = GetVisibleItemCount();
			int bot = top + vis;
			return ((int)lineIndex >= top && (int)lineIndex <= bot);
		}

		void EnsureVisible( unsigned lineIndex )
		{
			int top = GetTopItem();
			int vis = GetVisibleItemCount();
			int bot = top + vis;
			if ((int)lineIndex < top || (int)lineIndex > bot)
			{
				int item = lineIndex - vis/2; // try to put item in center of list
				item = max(0,item);
				SetTopItem( item );
			}
		}

		void SelectLine( unsigned lineIndex ) // 0..MAX-1
		{
			if (lineIndex < m_maxRows)
			{
				XuiListSetCurSel(m_hObj, lineIndex);
			}
		}

	public:

		// Todo: is there a built-in way to convert HXUIOBJ to instance pointer?
		void SetInstance()
		{
			assert(m_hObj != NULL);
			// store THIS pointer in HXUIOBJ user data
			int hr = XuiElementSetUserData(m_hObj, this);
			assert(hr == 0);
		}
		static LeaderList* FromObject( HXUIOBJ obj )
		{
			void* ptr = NULL;
			XuiElementGetUserData(obj, &ptr);
			return (LeaderList*)ptr;
		}

	protected:

		void UpdateList(void);

	protected:

		unsigned m_maxRows;

		ILeaderboardItemSource* m_itemList; // local (non-volatile) copy of items
};
