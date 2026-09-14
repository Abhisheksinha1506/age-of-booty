#pragma once

#include "Player\UserIndex.h"
#include "Live\RichPresence.h"
#include "Player\ProfileSettings.h"

// Singleton
extern class UserManagerClass UserManager;
struct DeviceRequestResult;

//-----------------------------------------------------------------------------
// UserData - contains information about the user of a specific controller
//-----------------------------------------------------------------------------

class UserData
{
public:

	UserIndex			m_userIndex;

	// Todo: add RichPresence?
	RichPresence		m_richPresence;

private:
	TitleProfileSettings *m_profileSettings;

	XUSER_SIGNIN_STATE m_lastSignInState;
	BaseFunctor1<DeviceRequestResult&> m_setDeviceCallback;

	// set (true) if controller asked to leave the lobby
	// note: the player can still be signed into xbox live
	// blocks the lobby from automatically creating a player
	bool				m_hidden; // aka ghosted

	// Set to true when the selected device is removed.
	// When true, it forces manual selection of storage device.
	bool m_forceDeviceSelection;

	// remember last device selected for storage
	XCONTENTDEVICEID	m_deviceId;

public:

	UserData();
	void Initialize(unsigned index);
	void Clear();
	XUID GetXuid() const;

	// Returns true if m_deviceId is set to a valid storage device.
	// (Value of XCONTENTDEVICE_ANY returns false)
	bool IsStorageDeviceSet() const;
	XCONTENTDEVICEID GetStorageDevice() const;
	bool GetForceShowDeviceSelector() const;

	// This function should be called when the selected storage device is
	// removed.  It makes it so the next time we try to select a storage
	// device the device selector is forced to show up.
	void InvalidateStorageDevice();

	// DeviceRequest callback function
	void __fastcall SetDevice(DeviceRequestResult &result);
	TitleProfileSettings* GetProfileSettings();

	// Sets a callback funtion to be called the next time SetDevice is called
	void __fastcall OnSetDeviceCallback( BaseFunctor1<DeviceRequestResult&> callback )
	{
		m_setDeviceCallback = callback;
	}

	bool IsHidden() const
	{
		return m_hidden;
	}
	void SetHidden(bool hide)
	{
		m_hidden = hide;
	}

	// Get/Set Last sign in state is used to keep track of which profiles
	// are newly signed in/out when we get sign-in change events
	XUSER_SIGNIN_STATE GetLastSignInState() const;
	void SetLastSignInState(XUSER_SIGNIN_STATE state);

	bool IsSignedIn();
	bool IsSignedInToLive();
	bool IsGuest();
	// If the passed in user is a guest, return index of the sponsor
	// if it's not a guest, return the index passed in
	DWORD GetSponsorUserIndex();

	// return (true) if this a local gamer profile (only exists in this xbox)
	// not able to use LIVE features (achievements, leaderboards, multiplayer)
	bool IsLocalProfile();

	bool IsAllowedMultiplayer(void);
	bool IsAllowedCommunication(bool *friendsOnly);
	bool IsAllowedProfileViewing(bool *friendsOnly);
	bool IsAllowedUserCreatedContent(bool *friendsOnly);
};


inline bool UserData::IsStorageDeviceSet() const
{
	return (m_deviceId != XCONTENTDEVICE_ANY);
}

inline XCONTENTDEVICEID UserData::GetStorageDevice() const
{
	return m_deviceId;
}

inline bool UserData::GetForceShowDeviceSelector() const
{
	return m_forceDeviceSelection;
}

inline void UserData::InvalidateStorageDevice()
{
	m_deviceId = XCONTENTDEVICE_ANY;
	m_forceDeviceSelection = true;
}

//-----------------------------------------------------------------------------
// UserManager - singleton to manage list of UserData instances
//-----------------------------------------------------------------------------

// Todo: need to handle XN_SYS_DEVICESCHANGED?
// Ex. save map to memory-card... remove card... try and save again.
// default device needs to be cleared when card is removed.

class UserManagerClass
{
public:

	UserManagerClass()
	{
		assert(this == &UserManager); // Enforce single instance!

		for (unsigned user=0; user<XUSER_MAX_COUNT; ++user)
		{
			m_userList[user].Initialize(user);
		}
	}

	void Startup();
	void Shutdown();

	UserData* GetUser(unsigned userIndex)
	{
		if (userIndex < countof(m_userList))
		{
			return &m_userList[ userIndex ];
		}
		return NULL;
	}

	UserIndex FindUserIndex(XUID xuid)
	{
		UserIndex result;
		for (unsigned i=0; i<countof(m_userList); ++i)
		{
			if (m_userList[i].GetXuid() == xuid)
			{
				result.Set(i);
				break;
			}
		}
		return result;
	}

	// return index of first controller that is signed-in to LIVE and is not a guest
	// NOTE: Guests are not allowed to access title storage or any other xbox live features. 
	DWORD FirstLiveNonGuest()
	{
		UserIndex result;
		for( int i = 0; i < XUSER_MAX_COUNT; i++ )
		{
			UserData& user = m_userList[i];
			if (user.IsSignedInToLive() && !user.IsGuest() )
			{
				result.Set( i );
				break;
			}
		}
		return result;
	}

	// return the previously selected device or NULL if they haven't selected one
	XCONTENTDEVICEID GetStorageDevice(unsigned userIndex)
	{
		UserData* user = GetUser(userIndex);
		if (user != NULL)
		{
			return user->GetStorageDevice();
		}
		return XCONTENTDEVICE_ANY;
	}

	bool IsStorageDeviceSet(unsigned userIndex)
	{
		UserData* user = GetUser(userIndex);
		if (user != NULL)
		{
			return user->IsStorageDeviceSet();
		}
		return false;
	}

	EventSourceSignal UserChanged;

	// presents the user with the Guide panel for selecting a storage device
	bool RequestDevice(unsigned userIndex, BaseFunctor1<DeviceRequestResult&> callback, bool forceShow = false);
	bool RequestDevice(unsigned userIndex, bool forceShow = false);

	void OnSignInChanged(); // Notify from XN_SYS_SIGNINCHANGED
	void __fastcall OnDevicesChanged(); // Notify from XN_SYS_STORAGEDEVICESCHANGED

	void __fastcall UpdatePresence();
	
	// is everyone on this xbox allowed to view UCC?
	bool UserCreatedContentAllowed(void);
	// is everyone on this xbox allowed to play multiplayer?
	bool MultiplayerAllowed(void);

private:
	EventSource& GetDeviceChangeEvent();
	EventSource& GetPresenceUpdateEvent();
	BaseFunctor0 GetDeviceChangeFunctor();
	BaseFunctor0 GetPresenceUpdateFunctor();

private:

	UserData m_userList[XUSER_MAX_COUNT];
};
