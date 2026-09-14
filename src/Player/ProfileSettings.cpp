#include "stdafx.h"
#include "ProfileSettings.h"
#include "Player\Player.h"
#include "Facets\PlayerFacet.h"
#include "Player\PlayerManager.h"
#include "Util\Timing.h"

// Define the game setting IDs we care about
// Must match the SETTING enumeration
const DWORD SettingIDs[ NUM_SETTINGS ] =
{
    //XPROFILE_GAMERCARD_ACHIEVEMENTS_EARNED,
    XPROFILE_GAMERCARD_CRED,
    XPROFILE_GAMERCARD_MOTTO,
    //XPROFILE_GAMERCARD_REGION,
    //XPROFILE_GAMERCARD_REP,
    //XPROFILE_GAMERCARD_TITLES_PLAYED,
    //XPROFILE_GAMERCARD_ZONE,
    //XPROFILE_OPTION_VOICE_MUTED,
    //XPROFILE_OPTION_VOICE_THRU_SPEAKERS,
    //XPROFILE_OPTION_VOICE_VOLUME,
    //XPROFILE_GAMER_DIFFICULTY,
    //XPROFILE_GAMER_ACTION_AUTO_AIM,
    //XPROFILE_GAMER_ACTION_AUTO_CENTER,
    //XPROFILE_GAMER_ACTION_MOVEMENT_CONTROL,
    //XPROFILE_GAMER_YAXIS_INVERSION,
    //XPROFILE_GAMER_RACE_TRANSMISSION,
    //XPROFILE_GAMER_RACE_CAMERA_LOCATION,
    //XPROFILE_GAMER_RACE_BRAKE_CONTROL,
    //XPROFILE_GAMER_RACE_ACCELERATOR_CONTROL,
    //XPROFILE_GAMERCARD_TITLE_ACHIEVEMENTS_EARNED,
    //XPROFILE_GAMERCARD_TITLE_CRED_EARNED,
    //XPROFILE_OPTION_CONTROLLER_VIBRATION,
    //XPROFILE_GAMERCARD_PICTURE_KEY,
    XPROFILE_TITLE_SPECIFIC1,
    //XPROFILE_TITLE_SPECIFIC2,
    //XPROFILE_TITLE_SPECIFIC3
};


// Define access to profiles R/O - FALSE, R/W - TRUE
const BOOL g_bWriteAccess[ NUM_SETTINGS ] =
{
    //FALSE,//XPROFILE_GAMERCARD_ACHIEVEMENTS_EARNED,
    FALSE,//XPROFILE_GAMERCARD_CRED,
    FALSE,//XPROFILE_GAMERCARD_MOTTO,
    //FALSE,//XPROFILE_GAMERCARD_REGION,
    //FALSE,//XPROFILE_GAMERCARD_REP,
    //FALSE,//XPROFILE_GAMERCARD_TITLES_PLAYED,
    //FALSE,//XPROFILE_GAMERCARD_ZONE,
    //FALSE,//XPROFILE_OPTION_VOICE_MUTED,
    //FALSE,//XPROFILE_OPTION_VOICE_THRU_SPEAKERS,
    //FALSE,//XPROFILE_OPTION_VOICE_VOLUME,
    //FALSE,//XPROFILE_GAMER_DIFFICULTY,
    //FALSE,//XPROFILE_GAMER_ACTION_AUTO_AIM,
    //FALSE,//XPROFILE_GAMER_ACTION_AUTO_CENTER,
    //FALSE,//XPROFILE_GAMER_ACTION_MOVEMENT_CONTROL,
    //FALSE,//XPROFILE_GAMER_YAXIS_INVERSION,
    //FALSE,//XPROFILE_GAMER_RACE_TRANSMISSION,
    //FALSE,//XPROFILE_GAMER_RACE_CAMERA_LOCATION,
    //FALSE,//XPROFILE_GAMER_RACE_BRAKE_CONTROL,
    //FALSE,//XPROFILE_GAMER_RACE_ACCELERATOR_CONTROL,
    //FALSE,//XPROFILE_GAMERCARD_TITLE_ACHIEVEMENTS_EARNED,
    //FALSE,//XPROFILE_GAMERCARD_TITLE_CRED_EARNED,
    //FALSE,//XPROFILE_OPTION_CONTROLLER_VIBRATION,
    //FALSE,//XPROFILE_GAMERCARD_PICTURE_KEY,
    TRUE,  //XPROFILE_TITLE_SPECIFIC1,
    //TRUE,  //XPROFILE_TITLE_SPECIFIC2,
    //TRUE   //XPROFILE_TITLE_SPECIFIC3
};

//-----------------------------------------------------------------------------

bool ProfileSettings::Validate()
{
	if (Version == CurrentVersion)
	{
		// ensure values are within expected ranges
		TitleSafeWidth = Math::Clamp<int>(TitleSafeWidth,0,100);
		TitleSafeHeight = Math::Clamp<int>(TitleSafeHeight,0,100);
		TutorialBits &= (1<<NumTutorials)-1; 
		if (MapManager.Find( LastMap ) == NULL)
		{
			LastMap = MapManager.GetDefaultMap();
		}
		return true;
	}
	// old version... call SetDefaults!
	return false;
}

//-----------------------------------------------------------------------------

ProfileSettings::ProfileSettings()
{
	if( sizeof(ProfileSettings) > XPROFILE_SETTING_MAX_SIZE )
	{
		FATAL( "ProfileSettings is too large!  Size can't exceed XPROFILE_SETTING_MAX_SIZE " );
	}
	SetDefaults();
}

//-----------------------------------------------------------------------------
// Trial users aren't allowed to save state, but trial time remaining is
// saved in profile settings too.  This function should be called before
// saving profile setting when in the trial.  It will reset all settings
// to default values except the trial specific ones.
void ProfileSettings::ResetNonTrialSettings()
{
	// Remember trial time settings
	int tokens_remaining = m_TrialTokensRemaining;
	TokenTime trial_start_time = m_CurrentTrialStartTime;

	// Reset all settings to default
	SetDefaults();

	// Remember trial time settings
	m_TrialTokensRemaining = tokens_remaining;
	m_CurrentTrialStartTime = trial_start_time;
}

//-----------------------------------------------------------------------------
// Players can't restore settings because trial data is saved here.
void ProfileSettings::SetDefaults()
{
	Version = CurrentVersion;
	TitleSafeWidth = 0;
	TitleSafeHeight = 0;
	TutorialBits = 0;
	memset( AdventureBits, 0, sizeof(unsigned) * NumAdventuresWords );
	mNumOfficalVictories = 0;
	LastMap = MapId::Invalid;

#ifdef SHOW_EULA
	m_eulaPreference = EulaPreference::AlwaysShow;
#endif

	m_TrialTokensRemaining = MULTIPLAYER_TRIAL_TOKENS;
	m_CurrentTrialStartTime = 0;

	m_volume = 1.0f;
}

//-----------------------------------------------------------------------------

bool ProfileSettings::GetTutorialBit(unsigned index)
{
	if (index < NumTutorials)
	{
		unsigned bit = TutorialBits & (1 << index);
		return (bit != 0);
	}
	else
	{
		ERROR("Tutorial index %d is invalid?\n", index);
	}
	return false;
}

//-----------------------------------------------------------------------------

bool ProfileSettings::GetAdventureBit(unsigned index)
{
	unsigned word = index / 32;
	if( word < NumAdventuresWords )
	{
		unsigned bitPlace = index % 32;
		unsigned bit = AdventureBits[word] & (1 << bitPlace);
		return (bit != 0);
	}
	else
	{
		ERROR("Adventure index %d is invalid?\n", index);
	}
	return false;
}

//-----------------------------------------------------------------------------

int ProfileSettings::GetNumOfficalVictories()
{
	return mNumOfficalVictories;
}

int ProfileSettings::GetNumUnusedTokens()
{
	return m_TrialTokensRemaining;
}

//-----------------------------------------------------------------------------
// Returns number of seconds left in multiplayer trial, including how much
// is left in unused tokens
int ProfileSettings::GetTotalTrialTimeRemaining()
{
	// Calculate remaining token time
	__int64 remaining_time = m_TrialTokensRemaining * MULTIPLAYER_TRIAL_TOKEN_TIME;

	// Add in whatever time is left, if any, on the current token
	__int64 elapsed = TokenTime::Now() - m_CurrentTrialStartTime;
	if ((elapsed >= 0) && (elapsed < MULTIPLAYER_TRIAL_TOKEN_TIME))
	{
		remaining_time += (MULTIPLAYER_TRIAL_TOKEN_TIME - elapsed);
	}

	ASSERT( remaining_time < (__int64)INT_MAX );
	return (int)remaining_time;
}

#ifndef RETAIL_BUILD
void ProfileSettings::DEBUG_SetTotalTrialTimeRemaining( int secondsRemaining )
{
	m_TrialTokensRemaining = (secondsRemaining / MULTIPLAYER_TRIAL_TOKEN_TIME);
	secondsRemaining -= (m_TrialTokensRemaining * MULTIPLAYER_TRIAL_TOKEN_TIME);
	m_CurrentTrialStartTime = (TokenTime::Now() - MULTIPLAYER_TRIAL_TOKEN_TIME) + secondsRemaining;
}
#endif

//-----------------------------------------------------------------------------
// Returns number of seconds left from our most recent token
int ProfileSettings::GetTimeLeftInCurrentTrialDay()
{
	__int64 time_left = 0;

	__int64 elapsed = TokenTime::Now() - m_CurrentTrialStartTime;
	if ((elapsed >= 0) && (elapsed < MULTIPLAYER_TRIAL_TOKEN_TIME))
	{
		time_left = MULTIPLAYER_TRIAL_TOKEN_TIME - elapsed;
	}

	ASSERT( time_left < (__int64)INT_MAX );
	return (int)time_left;
}

//-----------------------------------------------------------------------------
// Returns true if a token was used, false otherwise
bool ProfileSettings::UseTrialTokenIfNeeded()
{
	bool token_used = false;

	// Use token if time on our last token is up and we still have more
	if( !LicenseManager.GameIsFullVersion() )
	{
		if (m_TrialTokensRemaining > 0 && GetTimeLeftInCurrentTrialDay() == 0)
		{
			m_TrialTokensRemaining--;
			m_CurrentTrialStartTime = TokenTime::Now() - 1;	// decrement start time so elapsed time will never be zero
			token_used = true;

			// Update our license status whenever we use a token
			LicenseManager.CheckLicenseStatus();
		}
	}

	return token_used;
}

//-----------------------------------------------------------------------------
// private
void ProfileSettings::SetTutorialBit(unsigned index)
{
	if (index < NumTutorials)
	{
		TutorialBits |= (1 << index);
	}
	else
	{
		ERROR("Tutorial index %d is invalid?\n", index);
	}
}

//-----------------------------------------------------------------------------
// private
void ProfileSettings::SetAdventureBit(unsigned index)
{
	unsigned word = index / 32;
	if( word < NumAdventuresWords )
	{
		unsigned bitPlace = index % 32;
		AdventureBits[word] |= (1 << bitPlace);
	}
	else
	{
		ERROR("Adventure index %d is invalid?\n", index);
	}
}

//-----------------------------------------------------------------------------
// private
void ProfileSettings::SetNumOfficalVictories(int setting)
{
	mNumOfficalVictories = setting;
}

//-----------------------------------------------------------------------------
// TitleProfileSettings
//-----------------------------------------------------------------------------

TitleProfileSettings::TitleProfileSettings( UserIndex userIndex )
{
	m_userIndex = userIndex;

	m_overlapState = OverlapStateEnum::Uninitialized;

	m_xOverlapped.InitEvent(); // we may need to call XGetOverlappedResult with bWait true
	m_xOverlapped.Reset();

	m_dwSettingSizeMax = 0;
	ZeroMemory( m_Settings, sizeof(XUSER_PROFILE_SETTING) * countof(m_Settings) );
	ZeroMemory( m_WriteableSettings, sizeof(XUSER_PROFILE_SETTING) * countof(m_WriteableSettings) );
	m_pSettingResults = NULL;
	m_dirty = false;
	m_tryToSave = false;
	m_loadState = NotLoaded;
	m_lastProfileSaveTime = -1.0f;

	InitializeSettings();

	Functor<TitleProfileSettings> func(this, &TitleProfileSettings::OnTimerCallback);
	Timing.TenPerSecond.Request( func );
}

//-----------------------------------------------------------------------------

TitleProfileSettings::~TitleProfileSettings()
{
	if( XHasOverlappedIoCompleted(&m_xOverlapped) == false )
	{
		WARNING( "Forcing overlap to finish in TitleProfileSettings d'tor - user (%d)", (int)m_userIndex );

		// Force overlap to complete if it hasn't already so we can clean it up
		ASSERT( m_xOverlapped.hEvent != NULL );
		DWORD result = 0;
		HRESULT hr = ERROR_SUCCESS;//XGetOverlappedResult(&m_xOverlapped, &result, true);
		if( hr != ERROR_SUCCESS )
		{
			DWORD error = 0;//XGetOverlappedExtendedError( &m_xOverlapped );
			ERROR( "Failed to complete profile setting operation?\nResult = %d\nExtended error = %d", result, error );
		}
		m_xOverlapped.Reset();
	}

	Functor<TitleProfileSettings> func(this, &TitleProfileSettings::OnTimerCallback);
	Timing.TenPerSecond.Cancel( func );

	if( m_pSettingResults != NULL )
	{
		delete m_pSettingResults;
	}

	FreeSettings();
}

//-----------------------------------------------------------------------------

void TitleProfileSettings::OnTimerCallback()
{
	Update();
}

//-----------------------------------------------------------------------------

void TitleProfileSettings::InitializeSettings()
{
	for( DWORD i = 0; i < NUM_SETTINGS; i++ )
	{
		if( i == Setting_Title1 )
		{
			// point to ProfileSettings variable
			m_Settings[i].data.binary.pbData = (PBYTE)&m_profileSettings;
			m_Settings[i].data.binary.cbData = sizeof( m_profileSettings );
		}
		else if( i > Setting_Title1 )
		{
			// Allocate area for title specific data
			m_Settings[i].data.binary.pbData = new BYTE[ XPROFILE_SETTING_MAX_SIZE ];
			m_Settings[i].data.binary.cbData = XPROFILE_SETTING_MAX_SIZE;
			ZeroMemory( m_Settings[i].data.binary.pbData, XPROFILE_SETTING_MAX_SIZE );
		}
		else
		{
			// Allocate area for strings
			m_Settings[i].data.string.pwszData = new WCHAR[ 256 ];
			// cbData is the array size in bytes, not characters.
			m_Settings[i].data.string.cbData = 256 * sizeof(WCHAR);
		}
	}
}

void TitleProfileSettings::FreeSettings()
{
	for( DWORD i = 0; i < NUM_SETTINGS; i++ )
	{
		if( i == Setting_Title1 )
		{
			// Do nothing.  pbData doesn't own the memory it points to
		}
		else if( i > Setting_Title1 )
		{	// free binary data
			delete m_Settings[i].data.binary.pbData;
		}
		else
		{	// free string
			delete m_Settings[i].data.string.pwszData;
		}
	}
}

//-----------------------------------------------------------------------------

void TitleProfileSettings::Update()
{
// hack
return;
	if (m_userIndex.IsValid() == false)
	{
		return; // AI and Remote players do not use controllers?
	}

	if( m_overlapState == OverlapStateEnum::Uninitialized )
	{
		// In the first update, allocate memory for profile settings
		DWORD dwErr = 0;
		/*XXX
		dwErr = XUserReadProfileSettings(
			0,                      // A title in your family or 0 for the current title
			userIndex,				// Player index
			NUM_SETTINGS,           // Number of settings to read
			SettingIDs,             // List of settings to read
			&m_dwSettingSizeMax,    // Results size (0 to determine maximum)
			NULL,                   // Results (not used)
			NULL );                 // Overlapped (not used)
		*/
		Debug::Assert( dwErr == ERROR_INSUFFICIENT_BUFFER );
		Debug::Assert( m_dwSettingSizeMax > 0 );

		// NOTE: The game is responsible for freeing this memory when it is no longer needed
		BYTE* pData = new BYTE [ m_dwSettingSizeMax ];
		m_pSettingResults = ( XUSER_READ_PROFILE_SETTING_RESULT* )pData;

		m_overlapState = OverlapStateEnum::Idle;
	}
	// Allow transition from Uninitialized to Loading in a single update
	// otherwise the GameSettings in the Lobby flickerr

	if( m_overlapState == OverlapStateEnum::Saving || m_overlapState == OverlapStateEnum::Loading )
	{
		// If an overlap command is in progress, check if it finished
		//DWORD result = XGetOverlappedExtendedError( &m_xOverlapped );
		DWORD result = ERROR_SUCCESS;
		if( result == ERROR_SUCCESS )
		{
			if( m_overlapState == OverlapStateEnum::Saving )
			{
				// Finished saving... Reset 5 minute timer for next save
				m_lastProfileSaveTime = Global.GetTime();

				// Reset the in-memory settings so they are the same as what
				// they were before saving.  This is important for in the trial
				// because a lot of settings get reset before saving
				if (LicenseManager.GameIsTrialVersion(NULL))
				{
					m_profileSettings = m_settingsBeforeSaving;
				}
			}
			else if( m_overlapState == OverlapStateEnum::Loading )
			{
			/*
				// Copy values into local struct
				for( DWORD i=0; i < NUM_SETTINGS; ++i )
				{
					XUSER_PROFILE_SETTING* pDest = m_Settings + i;
					XUSER_PROFILE_SETTING* pSrc = m_pSettingResults->pSettings + i;

					pDest->user = pSrc->user;
					pDest->source = pSrc->source;
					pDest->dwSettingId = SettingIDs[ i ];
					pDest->data.type = pSrc->data.type;

					// Get the setting value only if there is one, else default it for display
					switch ( pSrc->data.type )
					{
						case XUSER_DATA_TYPE_INT32:
							pDest->data.nData = (XSOURCE_NO_VALUE == pSrc->source ? 0 : pSrc->data.nData);
							break;
						case XUSER_DATA_TYPE_INT64:
							pDest->data.i64Data = (XSOURCE_NO_VALUE == pSrc->source ? 0 : pSrc->data.i64Data);
							break;
						case XUSER_DATA_TYPE_DOUBLE:
							pDest->data.dblData = (XSOURCE_NO_VALUE == pSrc->source ? 0.0f : pSrc->data.dblData);
							break;
						case XUSER_DATA_TYPE_FLOAT:
							pDest->data.fData = (XSOURCE_NO_VALUE == pSrc->source ? 0.0f : pSrc->data.fData);
							break;
						case XUSER_DATA_TYPE_BINARY:
							if( pSrc->data.binary.pbData != NULL )
							{
								if (pSrc->data.binary.cbData == pDest->data.binary.cbData)
								{
									memcpy( pDest->data.binary.pbData, pSrc->data.binary.pbData, pSrc->data.binary.cbData );
								}
								else // should only happen during development
								{
									WARNING("ProfileSettings: binary data size changed\n");
									SetDirty(); // force it to save default settings
								}
							}
							else
							{
								// keep default settings
							}
							break;

						// Copy string data
						case XUSER_DATA_TYPE_UNICODE:
							if (pSrc->data.string.pwszData)
							{
								// The buffer length is in bytes but wcsncpy_s excepts a character count, so we divide
								// by sizeof(WCHAR).
								wcsncpy_s( const_cast<WCHAR*>(pDest->data.string.pwszData), pDest->data.string.cbData / sizeof(WCHAR),
											pSrc->data.string.pwszData, _TRUNCATE );
							}
							else
								const_cast<WCHAR*>(pDest->data.string.pwszData)[0] = 0;
							break;
					}
				}
				*/
				if (!m_profileSettings.Validate())
				{
					m_profileSettings.SetDefaults();
					SetDirty();
				}
			}
			FinishLoading();
			m_overlapState = OverlapStateEnum::Idle;
			m_xOverlapped.Reset();
		}
		else if( result != ERROR_IO_INCOMPLETE )
		{
			// Misc error with overlap
			WARNING("XUserReadProfileSettings() completed w/ error code 0x%08lX", result);
			FinishLoading(); // failed, but we don't want to retry so keep defaults and act like it loaded
			m_overlapState = OverlapStateEnum::Idle;
			m_xOverlapped.Reset();
		}
	}
	else if( m_loadState == NotLoaded )
	{
		// If Settings has been flagged as needing a load, call Load
		Load();
	}
	else if( m_tryToSave )
	{
		if( !m_dirty )
		{
			// If settings aren't dirty, don't try to save
			m_tryToSave = false;
		}
		else if( CanSaveSettings() )
		{
			// If no overlap is in progress, check if settings should be saved
			bool okay = Save();
			if( okay )
			{
				m_dirty = false;
				m_tryToSave = false;
			}
		}
	}
}

void TitleProfileSettings::FinishLoading()
{
	if (m_loadState == Loading)
	{
		m_loadState = Loaded;
		LicenseManager.CheckLicenseStatus();
	}
}

//-----------------------------------------------------------------------------

bool TitleProfileSettings::Load()
{
	if( m_overlapState != OverlapStateEnum::Idle )
	{
		ERROR( "Should only call Load if overlap state is idle" );
		return false;
	}

	m_loadState = Loading;

	m_xOverlapped.Reset();
	DWORD dwErr = 0;
	/*
	dwErr = XUserReadProfileSettings( 0,                   // A title in your family or 0 for the current title
									  padId,              // Player index making the request
									  NUM_SETTINGS,        // Number of settings to read
									  SettingIDs,          // List of settings to read
									  &m_dwSettingSizeMax, // Results size
									  m_pSettingResults,   // Results go here
									  &m_xOverlapped );    // Overlapped struct
	*/
	assert( dwErr == ERROR_SUCCESS || dwErr == ERROR_IO_PENDING );
	m_overlapState = OverlapStateEnum::Loading;

	return true;
}

//-----------------------------------------------------------------------------

ProfileSettings& TitleProfileSettings::GetProfileSettings()
{
	return m_profileSettings;
}

//-----------------------------------------------------------------------------
// Set flag that profile settings have changed
void TitleProfileSettings::SetDirty()
{
	m_dirty = true;
}

//-----------------------------------------------------------------------------
// Set flag that the game has reached a point where profile settings should
// try to write out to disk as soon as possible.  We are allowed to write
// them once every 5 minutes, so it's important we limit how often we save.
void TitleProfileSettings::SetTryToSave()
{
	m_tryToSave = true;
}

//-----------------------------------------------------------------------------

// TCR # 078 restricts reading outside of a session without direct user input
// TCR # 136 restricts writing in session to once per 5 minute interval
#define WRITE_PROFILE_DELAY 1.0f // not really needed anymore?
// There was a mis-understanding about this 5-minute interval... but we only write once at end of session.
// Todo: To correctly limit writing, we would have to reset the timer at session begin.

bool TitleProfileSettings::CanSaveSettings()
{
	// We can save if we haven't done a save before or if it's been a while
	return (m_lastProfileSaveTime < 0) || (Global.GetTime() > (m_lastProfileSaveTime + WRITE_PROFILE_DELAY));
}

//-----------------------------------------------------------------------------

void TitleProfileSettings::ChangeTitleSafeArea(int width, int height)
{
	m_profileSettings.TitleSafeWidth = width;
	m_profileSettings.TitleSafeHeight = height;
	SetDirty();
}

//-----------------------------------------------------------------------------

void TitleProfileSettings::ChangeSettings(const GameSettings& options)
{
	m_profileSettings.LastMap = options.Map;
	SetDirty();
}

//-----------------------------------------------------------------------------

bool TitleProfileSettings::GetTutorialBit(unsigned index)
{
	return m_profileSettings.GetTutorialBit(index);
}

//-----------------------------------------------------------------------------

void TitleProfileSettings::SetTutorialBit(unsigned index)
{
	m_profileSettings.SetTutorialBit(index);
	SetDirty();
}

//-----------------------------------------------------------------------------

bool TitleProfileSettings::GetAdventureBit(unsigned index)
{
	return m_profileSettings.GetAdventureBit(index);
}

//-----------------------------------------------------------------------------

void TitleProfileSettings::SetAdventureBit(unsigned index)
{
	m_profileSettings.SetAdventureBit(index);
	SetDirty();
}

//-----------------------------------------------------------------------------

int TitleProfileSettings::GetNumOfficalVictories()
{
	return m_profileSettings.GetNumOfficalVictories();
}

//-----------------------------------------------------------------------------

void TitleProfileSettings::SetNumOfficalVictories(int setting)
{
	m_profileSettings.SetNumOfficalVictories( setting );
}

//-----------------------------------------------------------------------------

void TitleProfileSettings::ResetHiddenStats()
{
	m_profileSettings.m_hiddenStats.Reset();
	SetDirty();
}

//-----------------------------------------------------------------------------

EulaPreference TitleProfileSettings::GetEulaPreference()
{
#ifdef SHOW_EULA
	return m_profileSettings.m_eulaPreference;
#else
	return EulaPreference::AlwaysAccept;
#endif
}

//-----------------------------------------------------------------------------

void TitleProfileSettings::SetEulaPreference(EulaPreference eulaPreference)
{
#ifdef SHOW_EULA
	if( m_profileSettings.m_eulaPreference != eulaPreference )
	{
		m_profileSettings.m_eulaPreference = eulaPreference;
		SetDirty();

		// Always try to save eula settings immediately, don't wait until end of game
		SetTryToSave();
	}
#else
	// nop if we're not using the eula
#endif
}

//-----------------------------------------------------------------------------

void TitleProfileSettings::SetMostRecentMultiplayerTrialTime(void)
{
	bool used_token = m_profileSettings.UseTrialTokenIfNeeded();
	if (used_token)
	{
		SetDirty();
		SetTryToSave();
	}
	
	return;
}

// Returns number of seconds possibly available in the unrestricted multiplayer trial
int TitleProfileSettings::GetTotalTrialTimeRemaining()
{
	return m_profileSettings.GetTotalTrialTimeRemaining();
}

#ifndef RETAIL_BUILD
void TitleProfileSettings::DEBUG_SetTotalTrialTimeRemaining( int secondsRemaining )
{
	m_profileSettings.DEBUG_SetTotalTrialTimeRemaining( secondsRemaining );
}
#endif

//-----------------------------------------------------------------------------

float TitleProfileSettings::GetVolume()
{
	return m_profileSettings.m_volume;
}

void TitleProfileSettings::SetVolume( float volume )
{
	m_profileSettings.m_volume = volume;
}

//-----------------------------------------------------------------------------

bool TitleProfileSettings::Save()
{
	if( m_overlapState != OverlapStateEnum::Idle )
	{
		ERROR( "Should only call Save if overlap is idle" );
		return false;
	}

	m_xOverlapped.Reset();

	// Remember our current settings...
	m_settingsBeforeSaving = m_profileSettings;
	// If we're in the trial, clear all non-trial settings so only the default
	// values get saved (tcr requirement)
	if (LicenseManager.GameIsTrialVersion(NULL))
	{
		m_profileSettings.ResetNonTrialSettings();
	}

	// Select only writeable settings
	DWORD dwNumWriteableSettings = 0;
	for( DWORD i = 0; i < NUM_SETTINGS; ++i )
	{
		if( g_bWriteAccess[i] )
		{
			m_WriteableSettings[dwNumWriteableSettings] = m_Settings[i];
			m_WriteableSettings[dwNumWriteableSettings].source = XSOURCE_TITLE;
			m_WriteableSettings[dwNumWriteableSettings].dwSettingId = SettingIDs[ i ];
			dwNumWriteableSettings++;
		}
	}

    DWORD dwErr = 0;
	/*
    dwErr = XUserWriteProfileSettings( padId,  // Player index making the request
                                       dwNumWriteableSettings,         // Number of settings to write
                                       m_WriteableSettings,            // List of settings to write
                                       &m_xOverlapped );               // Overlapped struct
	*/
    assert( dwErr == ERROR_SUCCESS || dwErr == ERROR_IO_PENDING );
	m_overlapState = OverlapStateEnum::Saving;

	return true;
}

//-----------------------------------------------------------------------------
