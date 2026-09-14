#pragma once

#include "Util\Events.h"
#include "Util\LicenseManager.h"
#include "GameSettings.h"
#include "HiddenStats.h"
#include "Network\NetSession.h"		// for OverlappedIoItem

enum SETTING
{
    //Setting_Gamer_Achievements = 0,
    Setting_Gamer_Creds,
    Setting_Gamer_Motto,
    //Setting_Gamer_Region,
    //Setting_Gamer_Reputation,
    //Setting_Gamer_Titles_Played,
    //Setting_Gamer_Zone,
    //Setting_Option_Voice_Muted,
    //Setting_Option_Voice_Speakers,
    //Setting_Option_Voice_Volume,
    //Setting_Game_Difficulty,
    //Setting_Auto_Aim,
    //Setting_Auto_Center,
    //Setting_Thumbstick_Control,
    //Setting_YAxis_Inversion,
    //Setting_Race_Transmission_Type,
    //Setting_Race_Camera_Location,
    //Setting_Race_Brake_Control,
    //Setting_Race_Accelerator_Control,
    //Setting_Title_Achievements,
    //Setting_Title_Creds,
    //Setting_Controller_Vibration,
    //Setting_Gamer_Picture,
    Setting_Title1,
    //Setting_Title2,
    //Setting_Title3,
    NUM_SETTINGS
};

//-----------------------------------------------------------------------------

struct EulaPreferenceEnum
{
	enum Enum
	{
		AlwaysShow,
		AlwaysAccept,
	};
};
typedef EulaPreferenceEnum::Enum EulaPreference;

//-----------------------------------------------------------------------------

// TODO - Implement a property bag system for ProfileSettings?
struct ProfileSettings
{
public: // member variables ---------------------------------------------------
	static const int CurrentVersion = 0x3FE3F410; // intentionally an unusual value

	int Version; // used to tell if structure has changed (SetDefaults)

	int TitleSafeWidth;
	int TitleSafeHeight;

	// Number of tutorials is in Tutorial.h/TutorialBits enum + 1, the first bit disables tutorials
	static const int NumTutorials = 14;

	unsigned TutorialBits; // which lessons have been completed

	static const int NumAdventuresWords = 2;
	unsigned AdventureBits[NumAdventuresWords]; // which lessons have been completed

	int mNumOfficalVictories; //number of games you have won in an offical match

	MapId LastMap; // most recent map played

#ifdef SHOW_EULA
	EulaPreference m_eulaPreference;
#endif

	HiddenStatsData m_hiddenStats;

	float m_volume;
	
	// Used for tracking how many unused days are remaining in the MP trial
	int m_TrialTokensRemaining;
	// Set to the current time when a token is used and remains valid for 24 hours.
	TokenTime m_CurrentTrialStartTime;


public: // public functions ---------------------------------------------------
	bool Validate();

	ProfileSettings();

	// Trial users aren't allowed to save state, but trial time remaining is
	// saved in profile settings too.  This function should be called before
	// saving profile setting when in the trial.  It will reset all settings
	// to default values except the trial specific ones.
	void ResetNonTrialSettings();
	// Players can't restore settings because trial data is saved here.
	void SetDefaults();
	bool GetTutorialBit(unsigned index);
	bool GetAdventureBit(unsigned index);

	int GetNumOfficalVictories();
	int GetNumUnusedTokens();

	// Returns number of seconds left in multiplayer trial, including how much
	// is left in unused tokens
	int GetTotalTrialTimeRemaining();
#ifndef RETAIL_BUILD
	void DEBUG_SetTotalTrialTimeRemaining( int secondsRemaining );
#endif

	// Returns number of seconds left from our most recent token
	int GetTimeLeftInCurrentTrialDay();

	// Returns true if a token was used, false otherwise
	bool UseTrialTokenIfNeeded();

private: // private functions -------------------------------------------------
	friend class TitleProfileSettings;

	void SetTutorialBit(unsigned index);
	void SetAdventureBit(unsigned index);
	void SetNumOfficalVictories(int setting);
};

//-----------------------------------------------------------------------------

class TitleProfileSettings
{
public:
	TitleProfileSettings( UserIndex userIndex );
	~TitleProfileSettings();

	void Update();

	ProfileSettings& GetProfileSettings();
	// Set flag that profile settings have changed
	void SetDirty();

	// Set flag that the game has reached a point where profile settings should
	// try to write out to disk as soon as possible.  We are allowed to write
	// them once every 5 minutes, so it's important we limit how often we save.
	void SetTryToSave();
	bool CanSaveSettings();

	void ChangeTitleSafeArea(int width, int height);
	void ChangeSettings(const GameSettings& options);

	bool GetTutorialBit(unsigned index);
	void SetTutorialBit(unsigned index);
	bool GetAdventureBit(unsigned index);
	void SetAdventureBit(unsigned index);

	int GetNumOfficalVictories();
	void SetNumOfficalVictories(int setting);
	void ResetHiddenStats();

	EulaPreference GetEulaPreference();
	void SetEulaPreference(EulaPreference eulaPreference);
	
	void SetMostRecentMultiplayerTrialTime(void);
	// Returns number of seconds possibly available in the unrestricted multiplayer trial
	int GetTotalTrialTimeRemaining();
#ifndef RETAIL_BUILD
	void DEBUG_SetTotalTrialTimeRemaining( int secondsRemaining );
#endif

	float GetVolume();
	void SetVolume( float volume );

	bool Save();

	// return (true) if profile has been loaded (false) mean structure is set to defaults
	bool IsLoaded() const
	{
		return m_loadState == Loaded;
	}

private:

	void InitializeSettings();
	void FreeSettings();

	bool Load();
	
	void __fastcall OnTimerCallback();

	struct OverlapStateEnum
	{
		enum Enum
		{
			Uninitialized,
			Idle,
			Loading,
			Saving,
		};
	};
	typedef OverlapStateEnum::Enum OverlapState;

	void FinishLoading();

private:
	UserIndex m_userIndex;
	OverlapState m_overlapState;
	OverlappedIoItem m_xOverlapped;
    DWORD                               m_dwSettingSizeMax;
    XUSER_PROFILE_SETTING               m_Settings[ NUM_SETTINGS ];
    XUSER_PROFILE_SETTING               m_WriteableSettings[ NUM_SETTINGS ];
    XUSER_READ_PROFILE_SETTING_RESULT*  m_pSettingResults;
	ProfileSettings m_profileSettings;
	ProfileSettings m_settingsBeforeSaving;
	bool m_dirty;		// Flag to tell settings have changed
	bool m_tryToSave;	// Flag to tell Update to save settings

	enum LoadState { NotLoaded, Loading, Loaded };
	LoadState m_loadState;		// NotLoaded is flag to tell Update to load settings

	float m_lastProfileSaveTime;	// Last time we saved (Can save once every 5 minutes)
};
