//-----------------------------------------------------------------------------
//
// Implement Xui tab scene for trial status
//
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiTrialStatus.h"
#include "Util\LicenseManager.h"

//-----------------------------------------------------------------------------

// Enum values correspond to tab indicies in the xui tab scene
enum
{
	TrialUnused = 0,		// time remaining = max
	TrialMoreThanOneDay,	// time remaining 
	TrialOneTokenLeft,
	TrialLessThanOneDay,
	TrialExpired,
};

HRESULT XuiTrialStatus::OnRender(XUIMessageRender* data, BOOL& handled)
{
	long time_remaining;
	if (LicenseManager.GameIsTrialVersion(&time_remaining))
	{
		int tab_index = TrialUnused;
		if (time_remaining == (MULTIPLAYER_TRIAL_TOKENS * MULTIPLAYER_TRIAL_TOKEN_TIME))
		{
			tab_index = TrialUnused;
		}
		else if (time_remaining > MULTIPLAYER_TRIAL_TOKEN_TIME)
		{
			// more then one day remaining
			tab_index = TrialMoreThanOneDay;
		}
		else if (time_remaining == MULTIPLAYER_TRIAL_TOKEN_TIME)
		{
			// exactly one day remaining
			tab_index = TrialOneTokenLeft;
		}
		else if (time_remaining > 0)
		{
			tab_index = TrialLessThanOneDay;
		}
		else
		{
			ASSERT( time_remaining == 0 );
			tab_index = TrialExpired;
		}

		HRESULT hr = XuiTabSceneGoto(m_hObj, tab_index, false);
		ASSERT(hr == 0);

		handled = FALSE;
	}
	else
	{
		// Don't show this element at all if this is the full version of the game
		XuiElementSetShow( m_hObj, FALSE );
		handled = TRUE;
	}
	return S_OK;
}

//-----------------------------------------------------------------------------
