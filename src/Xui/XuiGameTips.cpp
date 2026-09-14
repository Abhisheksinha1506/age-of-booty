//-----------------------------------------------------------------------------
//
// Implement Xui tab scene for tips
//
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiGameTips.h"

#define CHANGE_INTERVAL 16 // seconds

//-----------------------------------------------------------------------------
// Static memory of which tips have been viewed recently
//-----------------------------------------------------------------------------

static int RecentTabs[3] = { -1, -1, -1 };

bool IsRecent( int index )
{
	for (int i=0; i<countof(RecentTabs); ++i)
	{
		if (RecentTabs[i] == index)
		{
			return true;
		}
	}
	return false;
}
void AddRecent( int index )
{
	int push = index;
	for (int i=0; i<countof(RecentTabs); ++i)
	{
		int tmp = RecentTabs[i];
		RecentTabs[i] = push;
		push = tmp;
	}
}

//-----------------------------------------------------------------------------
// XuiGameTips
//-----------------------------------------------------------------------------

HRESULT XuiGameTips::OnInit(XUIMessageInit *pInitData, BOOL& bHandled)
{
	SelectTab();
	m_counter = 0;

	Functor<XuiGameTips> func(this, &XuiGameTips::OnTimer);
	Timing.OnePerSecond.Request( func );

	return S_OK;
}

HRESULT XuiGameTips::OnDestroy()
{
	Functor<XuiGameTips> func(this, &XuiGameTips::OnTimer);
	Timing.OnePerSecond.Cancel( func );

	return S_OK;
}

//-----------------------------------------------------------------------------

void XuiGameTips::SelectTab()
{
	int numTabs = XuiTabSceneGetCount(m_hObj);
	int index = rand() % numTabs;

	// Required to prevent infinite loop
	if (numTabs > countof(RecentTabs))
	{
		while (IsRecent(index))
		{
			index = rand() % numTabs;
		}
	}

	AddRecent( index );

	HRESULT hr = XuiTabSceneGoto(m_hObj, index, false);
	ASSERT(hr == 0);
}

//-----------------------------------------------------------------------------

void XuiGameTips::OnTimer()
{
	if (++m_counter >= CHANGE_INTERVAL) // change tips # seconds
	{
		SelectTab();
		m_counter = 0;
	}
}

//-----------------------------------------------------------------------------
