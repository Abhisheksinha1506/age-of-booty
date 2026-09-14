#pragma once
#ifndef __LICENSE_MANAGER_H__
#define __LICENSE_MANAGER_H__

/*
LicenseManager.h
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Friday March 07, 2008 11:37am Stefan S.

*/

/* ---------- constants */

// how many times you get to unlock the unrestricted trial
#define MULTIPLAYER_TRIAL_TOKENS		2
// how much unrestricted trial time each token buys you (in seconds)
#define MULTIPLAYER_TRIAL_TOKEN_TIME	(24*60*60)	// 24*60*60 seconds = 1 day
// maximum amount of time you're given in the trial
#define MAX_TRIAL_TIME		(MULTIPLAYER_TRIAL_TOKEN_TIME * MULTIPLAYER_TRIAL_TOKENS)

/* ---------- structures */
class TokenTime
{
public:
	TokenTime() { m_time = 0; }
	TokenTime(__int64 time) { m_time = time; }
	TokenTime(FILETIME filetime) { (*this) = filetime; }

	void operator =(TokenTime time)
	{
		m_time = time.m_time;
	}
	void operator =(__int64 time)
	{
		m_time = time;
	}
	void operator =(FILETIME filetime)
	{
		ULARGE_INTEGER ul;
		ul.LowPart = filetime.dwLowDateTime;
		ul.HighPart = filetime.dwHighDateTime;
		// Divide by 10,000,000 to convert from 100ns increments into seconds
		m_time = ul.QuadPart / 10000000;
	}
	operator __int64()
	{
		return m_time;
	}

	static TokenTime Now()
	{
		FILETIME now;
		GetSystemTimeAsFileTime(&now);
		return TokenTime(now);
	}

private:
	__int64 m_time;
};

//-----------------------------------------------------------------------------

class LicenseManagerClass
{
	// data
	protected:
		// trial version data
		XOVERLAPPED m_contentMaskLicenseMaskOverlapped;
		DWORD m_dwLicenseMask;
		bool m_contentLicenseMaskCheckInProgress;
		bool m_needToCheckLicenseMask;
		bool m_trialVersion; // true if the game is running in trial-mode
		
		// Number of seconds remaining in the multiplayer trial
		// (-1 if unrestricted trial hasn't started yet)
		int m_trialTimeRemaining;

	#if !defined(RETAIL_BUILD)
		// debug channel command gets to poke the license manager directly
		friend void ToggleTrialVersionCmd(int argc, char *argv[]);
	#endif //RETAIL_BUILD
		
	// methods
	public:
		LicenseManagerClass(void);
		virtual ~LicenseManagerClass(void);
		
		void Update(void);
		
		// Returns true if there are no tokens and no time left on unrestricted trial
		bool HasUnrestrictedTrialExpired();
		// Returns true if any tokens have ever been used.  This will still
		// return true after the trial has expired.
		bool HasUnrestrictedTrialStarted();
		// Returns true if the unrestricted trial hasn't been started yet or
		// if the unrestricted trial has expired
		bool IsInRestrictedTrial();

		// optional: outMultiplayerTrialDaysRemaining
		// > 0 is days remaining for MP trial, and the game is a trial version
		// ==0 means the MP trial has expired for all users on the box
		// < 0 means the game is a trial version
		bool GameIsTrialVersion(long *outMultiplayerTrialSecondsRemaining) const;
		bool GameIsFullVersion(void) const;
		
		// called @ startup and each time we get a blade system notification
		// (to catch user sign-in state changes & returns from Marketplace) to update license status
		void CheckLicenseStatus(void);
		
		static LicenseManagerClass& Get(void);
		
		// UI hooks
		void ShowMarketplacePurchaseUI(BYTE userIndex);
		void DisplayFeatureProhibitedInTrialVersionUI(BYTE userIndex, HXUIOBJ parentScene = NULL);
		void DisplayXboxLivePlayExpiredInTrialVersionUI(BYTE userIndex, HXUIOBJ parentScene = NULL);
		void DisplayFirstTimeEnteringUnrestrictedTrial(BYTE userIndex, HXUIOBJ parentScene = NULL);
		void DisplayEnterMapEditorTrialDialog(BYTE userIndex, HXUIOBJ parentScene = NULL);
		void DisplayTrySaveMapTrialDialog(BYTE userIndex, HXUIOBJ parentScene = NULL);
		
		// call this any time a session is created or joined (for MP trial version functionality)
		void AcknowledgeMultiplayerSessionJoin(void);
};

// Reference to singleton
extern LicenseManagerClass LicenseManager;

#endif //__LICENSE_MANAGER_H__
