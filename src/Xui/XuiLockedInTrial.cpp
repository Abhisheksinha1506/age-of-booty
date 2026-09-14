//-----------------------------------------------------------------------------
// Implements LockedInRestrictedTrial and LockedInUnrestrictedTrial
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiLockedInTrial.h"

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

HRESULT XuiLockedInRestrictedTrial::OnRender(XUIMessageRender* data, BOOL& resultHandled)
{
	bool in_restricted = LicenseManager.IsInRestrictedTrial();

	// Use state object to set visiblity to take advantage of its caching
	// These objects are only visible if we're in the resticted trial
	XuiElementSetOpacity( m_hObj, (in_restricted ? 1.0f : 0.0001f) );
	// NOTE: Opacity is set to a non-zero value so render messages will keep
	// getting sent

	resultHandled = FALSE;
	return S_OK;
}


//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

HRESULT XuiLockedInUnrestrictedTrial::OnRender(XUIMessageRender* data, BOOL& resultHandled)
{
	// Use state object to set visiblity to take advantage of its caching
	// These objects are visible both the restricted and unrestricted trials
	XuiElementSetOpacity( m_hObj, LicenseManager.GameIsFullVersion() ? 0.0001f : 1.0f );
	// NOTE: Opacity is set to a non-zero value so render messages will keep
	// getting sent

	resultHandled = FALSE;
	return S_OK;
}
