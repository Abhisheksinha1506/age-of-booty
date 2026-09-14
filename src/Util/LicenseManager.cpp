/*
LicenseManager.cpp
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Friday March 07, 2008 11:37am Stefan S.

*/

/* ---------- headers */

#include "stdafx.h"
#include <time.h>
#include "Util\LicenseManager.h"
#include "Network\NetSession.h" // Live session
//#include "Pirates.spa.h" // TITLEID_PLUNDER

/* ---------- globals */

// Singleton instance
LicenseManagerClass LicenseManager;

/* ---------- debug hooks */
#if !defined RETAIL_BUILD
	// Override trial behavior in non-retail builds to enable
	// the full version and allow debug console commands to work
	#define USE_TRIAL_OVERRIDE
#endif

#ifdef USE_TRIAL_OVERRIDE

#include "Util\DebugChannel.h"

enum TrialVersionOverride
{
	None, // not set
	Enabled, // trial version enabled
	Disabled, // trial version disabled (full retail version)
};

// by default, in non-retail builds of the game the trial version is disabled (ie, you're playing the full version)
static TrialVersionOverride gTrialVersionOverride= TrialVersionOverride::Disabled;

static void ToggleTrialVersionCmd(
	int argc,
	char *argv[])
{
	if (argc > 1)
	{
		if (
			(strnicmp(argv[1], "true", 5)==0) ||
			(strnicmp(argv[1], "on", 3)==0) ||
			(strnicmp(argv[1], "enable", 7)==0) ||
			(strnicmp(argv[1], "1", 2)==0)
			)
		{
			gTrialVersionOverride= TrialVersionOverride::Enabled;
		}
		else if (
			(strnicmp(argv[1], "false", 6)==0) ||
			(strnicmp(argv[1], "off", 4)==0) ||
			(strnicmp(argv[1], "disable", 8)==0) ||
			(strnicmp(argv[1], "0", 2)==0)
			)
		{
			gTrialVersionOverride= TrialVersionOverride::Disabled;
		}
		else if (strnicmp(argv[1], "none", 5)==0)
		{
			gTrialVersionOverride= TrialVersionOverride::None;
		}
		else
		{
			DebugChannel.Printf("unknown TrialVersionCmd '%s'", argv[1]);
		}
	}
	
	switch (gTrialVersionOverride)
	{
		case TrialVersionOverride::None:
		{
			break;
		}
		case TrialVersionOverride::Enabled:
		{
			LicenseManager.m_trialVersion= true;
			LicenseManager.m_trialTimeRemaining = 15 * 60;	// 15 minutes
			break;
		}
		case TrialVersionOverride::Disabled:
		{
			LicenseManager.m_trialVersion= false;
			LicenseManager.m_trialTimeRemaining = -1;	// -1 = not started
			break;
		}
	}
	
	DebugChannel.Printf("Trial Version Override= %s",
		gTrialVersionOverride==TrialVersionOverride::None ? "None" :
		(gTrialVersionOverride==TrialVersionOverride::Enabled ? "ON" : "OFF"));
	
	return;
}

CONSOLE("TrialVersion", ToggleTrialVersionCmd, "<on|off> : toggle debugging override of Xbox Live Arcade trial version");


static void TrialTimeCmd(
	int argc,
	char *argv[])
{
	if (argc > 1)
	{
		int seconds = atoi(argv[1]);

		for (DWORD userIndex= 0; userIndex<XUSER_MAX_COUNT; userIndex++)
		{
			UserData *user= UserManager.GetUser(userIndex);
			
			if (user!=NULL && user->IsSignedIn() && !user->IsGuest())
			{
				TitleProfileSettings *settings= user->GetProfileSettings();
				if (settings != NULL)
				{
					settings->DEBUG_SetTotalTrialTimeRemaining( seconds );
				}
			}
		}

		gTrialVersionOverride = TrialVersionOverride::None;
		LicenseManager.CheckLicenseStatus();

		int h = seconds / (60 * 60);
		int m = (seconds / 60) % 60;
		int s = seconds % 60;
		DebugChannel.Printf( "Time remaining in trial: %d:%02d:%02d", h, m, s );
	}
	else
	{
		long seconds;
		if (LicenseManager.GameIsTrialVersion(&seconds))
		{
			int h = seconds / (60 * 60);
			int m = (seconds / 60) % 60;
			int s = seconds % 60;
			DebugChannel.Printf( "Time remaining in trial: %d:%02d:%02d", h, m, s );
		}
		else
		{
			DebugChannel.Printf( "Game is full version" );
		}
	}
	
	return;
}
CONSOLE("TrialTime", TrialTimeCmd, "<number> : Sets how many hours are remaining in the trial");

#endif // TRIAL_OVERRIDE_HOOKS

/* ---------- LicenseManager */

LicenseManagerClass::LicenseManagerClass(
	void) :
		m_contentMaskLicenseMaskOverlapped(),
		m_dwLicenseMask(0),
		m_contentLicenseMaskCheckInProgress(false),
		m_needToCheckLicenseMask(false),
		m_trialVersion(false),
		m_trialTimeRemaining(-1)
{
	// enforce single instance
	assert(this==&LicenseManager);
	
	return;
}

LicenseManagerClass::~LicenseManagerClass(
	void)
{
	return;
}

//-----------------------------------------------------------------------------
// Returns true if there are no tokens and no time left on unrestricted trial
bool LicenseManagerClass::HasUnrestrictedTrialExpired()
{
	ASSERT( m_trialVersion );
	return (m_trialTimeRemaining == 0);
}

// Returns true if any tokens have ever been used.  This will still
// return true after the trial has expired.
bool LicenseManagerClass::HasUnrestrictedTrialStarted()
{
	ASSERT( m_trialVersion );
	return (m_trialTimeRemaining < (MULTIPLAYER_TRIAL_TOKENS * MULTIPLAYER_TRIAL_TOKEN_TIME) );
}

bool LicenseManagerClass::IsInRestrictedTrial()
{
	// We're in the restricted trial if the unrestricted trial hasn't started
	// or if it the unrestricted trial has expired
	return m_trialVersion && (!HasUnrestrictedTrialStarted() || HasUnrestrictedTrialExpired());
}

//-----------------------------------------------------------------------------
// optional: outMultiplayerTrialSecondsRemaining
// > 0 is seconds remaining for MP trial, and the game is a trial version
// ==0 means the MP trial has expired for all users on the box
// < 0 means the game is NOT a trial version
bool LicenseManagerClass::GameIsTrialVersion(
	long *outMultiplayerTrialSecondsRemaining) const
{
	int mp_time_remaining = m_trialVersion ? m_trialTimeRemaining : -1;
	
	if (outMultiplayerTrialSecondsRemaining != NULL)
	{
		*outMultiplayerTrialSecondsRemaining = (long)mp_time_remaining;
	}
	
	return m_trialVersion;
}

bool LicenseManagerClass::GameIsFullVersion(
	void) const
{
	return !GameIsTrialVersion(NULL);
}

void LicenseManagerClass::Update(
	void)
{
	// do we need to initiate a license check?
	if (m_needToCheckLicenseMask)
	{
		// if we are not already checking...
		if (!m_contentLicenseMaskCheckInProgress)
		{
		/*XXX
			// ... begin a new license check
			memset(&m_contentMaskLicenseMaskOverlapped, 0, sizeof(m_contentMaskLicenseMaskOverlapped));
			DWORD result= XContentGetLicenseMask(&m_dwLicenseMask, &m_contentMaskLicenseMaskOverlapped);
			
			if (result==ERROR_IO_PENDING)
			{
				// check has started successfully
				m_contentLicenseMaskCheckInProgress= true;
				m_needToCheckLicenseMask= false;
			}
		*/
		}
	}
	
	// is there a license check in progress?
	if (m_contentLicenseMaskCheckInProgress)
	{
	/*XXX
		// has the operation finished?
		if (XHasOverlappedIoCompleted(&m_contentMaskLicenseMaskOverlapped))
		{
			// Notes: There are times when XContentGetLicenseMask fails, even though dwLicenseMask appears valid.
			// If the return value of the function is anything except ERROR_SUCCESS,
			// assume that the license is the trial version.
			// Also, when not launched from a content package, XContentGetLicenseMask() will always fail.
			DWORD extendedResult= 0;
			DWORD result= XGetOverlappedResult(&m_contentMaskLicenseMaskOverlapped, &extendedResult, false);
			bool trialVersion= true; // assume worst case
			
			if (result==ERROR_SUCCESS)
			{
				// the 1st bit indicates trial version
				if ((m_dwLicenseMask&0x01)!=0)
				{
					trialVersion= false;
				}
			}
			else
			{
				WARNING("XContentGetLicenseMask() failed w/ result= 0x%08lX, extendedResult= 0x%08lX (NOTE: failure is normal if not running from a content package)", result, extendedResult);
			}
			
			m_contentLicenseMaskCheckInProgress= false;
			m_trialVersion= trialVersion;
			
			if (m_trialVersion)
			{
				// This variable has several unique values other parts of the
				// code expect.
				// -1 = Game is not a trial version
				// 0 = Trial has expired
				// 1 .. (MAX_TRIAL_TIME - 1) = Multiplayer trial is on
				// MAX_TRIAL_TIME = Multiplayer trial hasn't started yet
				int remaining_trial_time = 0;
				
				for (DWORD userIndex= 0; userIndex<XUSER_MAX_COUNT; userIndex++)
				{
					UserData *user= UserManager.GetUser(userIndex);
					
					if (user!=NULL && user->IsSignedIn() && !user->IsGuest())
					{
						TitleProfileSettings *settings= user->GetProfileSettings();
						if (settings != NULL && settings->IsLoaded())
						{
							int user_time_remaining = settings->GetTotalTrialTimeRemaining();
							if( remaining_trial_time <= 0 )
							{
								// If value it unset or zero, set it.
								remaining_trial_time = user_time_remaining;
							}
							else if( (user_time_remaining == MAX_TRIAL_TIME) ^ (remaining_trial_time == MAX_TRIAL_TIME) )
							{
								// If one value is MAX but the other isn't, set to less than max.
								// We interpret the max value as the trial not being started yet,
								// but in this case we have one user who has started the trial
								// and another who hasn't.
								// In this case, we set the remaining trial time to just less
								// than the max so the trial will be recognized as being started.
								remaining_trial_time = MAX_TRIAL_TIME - 1;
							}
							else
							{
								// Take the max value of remaining players
								remaining_trial_time = Math::Max( remaining_trial_time, user_time_remaining );
							}
						}
					}
				}
								
				m_trialTimeRemaining = remaining_trial_time;
			}
			else
			{
				m_trialTimeRemaining = -1;
			}
			
		#ifdef USE_TRIAL_OVERRIDE
			switch (gTrialVersionOverride)
			{
				case TrialVersionOverride::None:
				{
					break;
				}
				case TrialVersionOverride::Enabled:
				{
					// always grant 1 day of MP when using debug override
					m_trialVersion = true;
					m_trialTimeRemaining = 15 * 60;	// 15 minutes
					break;
				}
				case TrialVersionOverride::Disabled:
				{
					m_trialVersion = false;
					m_trialTimeRemaining = -1;
					break;
				}
			}
		#endif //TRIAL_OVERRIDE_HOOKS
		}
	*/
	}
	
	return;
}

void LicenseManagerClass::CheckLicenseStatus(
	void)
{
	m_needToCheckLicenseMask= true;
	
	return;
}


// static
void LicenseManagerClass::ShowMarketplacePurchaseUI(
	BYTE userIndex)
{
/*
	DWORD dwEntryPoint= XSHOWMARKETPLACEUI_ENTRYPOINT_CONTENTITEM; // to bring up the specific full-version offering
	ULONGLONG qwOfferId= ((ULONGLONG)(TITLEID_PLUNDER)<<32) | 0x00000001; // the full version offer ID
	DWORD dwContentCategories= (DWORD)-1L;
	DWORD result= XShowMarketplaceUI(userIndex, dwEntryPoint, qwOfferId, dwContentCategories);
	
	if (result!=ERROR_SUCCESS)
	{
		ERROR("failed to display marketplace UI for full-version game purchase, result= 0x%08lX", result);
	}
*/
	return;
}


void LicenseManagerClass::DisplayFeatureProhibitedInTrialVersionUI(
	BYTE userIndex,
	HXUIOBJ parentScene)
{
	DisplayAlertDialog(
		userIndex, // user to whom this error message applies
		parentScene, // the invoking UI object
		AlertDialogStyle::TrialVersionBlocked,
		IDS_ALERT_FEATURE_BLOCKED_IN_TRIAL_VERSION_MESSAGE); // your error message
	
	return;
}


void LicenseManagerClass::DisplayXboxLivePlayExpiredInTrialVersionUI(
	BYTE userIndex,
	HXUIOBJ parentScene)
{
	DisplayAlertDialog(
		userIndex, // user to whom this error message applies
		parentScene, // the invoking UI object
		AlertDialogStyle::TrialVersionBlocked,
		IDS_ALERT_MULTIPLAYER_TRIAL_EXPIRED_MESSAGE, // your error message
		IDS_ALERT_MULTIPLAYER_TRIAL_EXPIRED_TITLE);  // title string
	
	return;
}

void LicenseManagerClass::DisplayFirstTimeEnteringUnrestrictedTrial(
	BYTE userIndex,
	HXUIOBJ parentScene)
{
	DisplayAlertDialog(
		userIndex,
		parentScene,
		AlertDialogStyle::OK,
		IDS_ALERT_MULTIPLAYER_TRIAL_ENABLE_MESSAGE,
		IDS_ALERT_MULTIPLAYER_TRIAL_ENABLE_TITLE);

	return;
}

void LicenseManagerClass::DisplayEnterMapEditorTrialDialog(
	BYTE userIndex,
	HXUIOBJ parentScene)
{
	DisplayAlertDialog(
		userIndex,
		parentScene,
		AlertDialogStyle::TrialVersionBlocked,
		IDS_ALERT_TRIAL_VERSION_ENTER_MAP_EDITOR_MESSAGE,
		IDS_ALERT_TRIAL_VERSION_ENTER_MAP_EDITOR_TITLE);

	return;
}

void LicenseManagerClass::DisplayTrySaveMapTrialDialog(
	BYTE userIndex,
	HXUIOBJ parentScene)
{
	DisplayAlertDialog(
		userIndex,
		parentScene,
		AlertDialogStyle::TrialVersionBlocked,
		IDS_ALERT_TRIAL_VERSION_TRY_SAVE_MAP_MESSAGE,
		IDS_ALERT_TRIAL_VERSION_TRY_SAVE_MAP_TITLE);

	return;
}

void LicenseManagerClass::AcknowledgeMultiplayerSessionJoin(
	void)
{
	long multiplayerTrialTimeRemaining;
	if (LicenseManager.GameIsTrialVersion(&multiplayerTrialTimeRemaining))
	{
		// Always update our multiplayer trial if we're playing a LIVE game.
		// Also update it if we've started the trial.  This prevents people from
		// being able to play sys-link and local games forever.
		if( Network.GetSession()->IsLive() || (multiplayerTrialTimeRemaining < MAX_TRIAL_TIME) )
		{
			for (DWORD userIndex= 0; userIndex<XUSER_MAX_COUNT; userIndex++)
			{
				UserData *user= UserManager.GetUser(userIndex);
				
				if (user!=NULL && user->IsSignedIn() && !user->IsGuest())
				{
					TitleProfileSettings *settings= user->GetProfileSettings();
					
					settings->SetMostRecentMultiplayerTrialTime();
				}
			}
		}
	}
	
	return;
}
