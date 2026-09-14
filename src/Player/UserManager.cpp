#include "stdafx.h"
#include "UserManager.h"
#include "UI\Input.h"
#include "Util\Timing.h"
#include "Xui\XuiMapList.h"

// Singleton!
UserManagerClass UserManager;

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

UserData::UserData()
{
	// Make sure this gets initialized to NULL, because clear might not always do it
	m_profileSettings = NULL;

	Clear();
}

void UserData::Initialize(unsigned index)
{
	m_userIndex.Set(index);
	m_richPresence.SetUserIndex( m_userIndex );
}

void UserData::Clear()
{
	// do not clear user-index
	SetLastSignInState( eXUserSigninState_NotSignedIn );
	m_deviceId = 1/*XCONTENTDEVICE_ANY*/;		// make device something other than the default
	m_forceDeviceSelection = false;
	m_richPresence.Clear();
	m_hidden = false;

	if( m_profileSettings != NULL)
	{
		delete m_profileSettings;
		m_profileSettings = NULL;
	}
	m_profileSettings = new TitleProfileSettings( m_userIndex );
}

XUID UserData::GetXuid() const
{
	XUID xuid;
	HRESULT hr = XUserGetXUID(m_userIndex, &xuid);
	if (hr != S_OK)
	{
		xuid = INVALID_XUID;
	}
	return xuid;
}

void UserData::SetDevice(DeviceRequestResult &result)
{
	m_deviceId = result.deviceId;
	if (result.deviceId == XCONTENTDEVICE_ANY)
	{
		// User hit CANCEL on Select Device dialog?
		// Todo: UserManager.DeviceCancelled.Send();
	}
	else
	{
		// User successfully chose a device.  No further need to force device
		// selector to show.
		m_forceDeviceSelection = false;
	}

	if( m_setDeviceCallback.IsValid() )
	{
		m_setDeviceCallback.Call( result );
		m_setDeviceCallback.Clear();
	}
}

TitleProfileSettings* UserData::GetProfileSettings()
{
	if (m_profileSettings != NULL)
	{
		if (!m_profileSettings->IsLoaded())
		{
//XXX			WARNING("ProfileSettings are not finished loading.");
		}
	}
	return m_profileSettings;
}

XUSER_SIGNIN_STATE UserData::GetLastSignInState() const
{
	return m_lastSignInState;
}

void UserData::SetLastSignInState( XUSER_SIGNIN_STATE state )
{
	m_lastSignInState = state;
}

bool UserData::IsSignedIn()
{
	XUSER_SIGNIN_STATE state = XUserGetSigninState( m_userIndex );
	if (state != eXUserSigninState_NotSignedIn)
	{
		return true;
	}
	return false;
}

bool UserData::IsSignedInToLive()
{
	XUSER_SIGNIN_STATE state = XUserGetSigninState( m_userIndex );
	if (state == eXUserSigninState_SignedInToLive)
	{
		return true;
	}
	return false;
}

bool UserData::IsLocalProfile()
{
	return true;
/*
	XUSER_SIGNIN_INFO signinInfo;
	DWORD flags = 0; // can be 0, XUSER_GET_SIGNIN_INFO_ONLINE_XUID_ONLY or XUSER_GET_SIGNIN_INFO_OFFLINE_XUID_ONLY
	DWORD result = XUserGetSigninInfo(m_userIndex, flags, &signinInfo);
	if (SUCCEEDED(result))
	{
		// If user is a guest, return index of sponsor
		if ((signinInfo.dwInfoFlags & XUSER_INFO_FLAG_LIVE_ENABLED) == 0)
		{
			return true;
		}
	}
	return false;
*/
}

bool UserData::IsGuest()
{
	// We're a guest if our sponsor is someone besides ourself
	return IsSignedIn() && (GetSponsorUserIndex() != (DWORD)m_userIndex);
}

DWORD UserData::GetSponsorUserIndex()
{
	DWORD sponsor_user_index = m_userIndex;
/*
	XUSER_SIGNIN_INFO signinInfo;
	DWORD flags= 0; // can be 0, XUSER_GET_SIGNIN_INFO_ONLINE_XUID_ONLY or XUSER_GET_SIGNIN_INFO_OFFLINE_XUID_ONLY
	DWORD result= XUserGetSigninInfo(m_userIndex, flags, &signinInfo);
	
	if (SUCCEEDED(result))
	{
		// If user is a guest, return index of sponsor
		if ((signinInfo.dwInfoFlags & XUSER_INFO_FLAG_GUEST) != 0)
		{
			sponsor_user_index = signinInfo.dwSponsorUserIndex;
		}
	}
*/
	return sponsor_user_index;
}

bool UserData::IsAllowedMultiplayer(
	void)
{
	return true;
/*
	bool mpAllowed= false;
	if (IsSignedIn())
	{
		BOOL allowed;
		DWORD result= XUserCheckPrivilege(m_userIndex, XPRIVILEGE_MULTIPLAYER_SESSIONS, &allowed);
		
		if (result==ERROR_SUCCESS)
		{
			mpAllowed= (allowed==TRUE);
		}
	}
	return mpAllowed;
*/	
}

bool UserData::IsAllowedCommunication(
	bool *friendsOnly)
{
	return true;
/*
	bool commAllowed= false;
	
	assert(friendsOnly!=NULL);
	*friendsOnly= false;
	
	if (IsSignedIn())
	{
		BOOL allowed= FALSE, allowedFriendsOnly= FALSE;
		DWORD result= XUserCheckPrivilege(m_userIndex, XPRIVILEGE_COMMUNICATIONS, &allowed);
		
		if (result==ERROR_SUCCESS)
		{
			commAllowed= (allowed==TRUE);
			result= XUserCheckPrivilege(m_userIndex, XPRIVILEGE_COMMUNICATIONS_FRIENDS_ONLY, &allowedFriendsOnly);
			if (result==ERROR_SUCCESS)
			{
				*friendsOnly= (allowedFriendsOnly==TRUE);
			}
		}
		else
		{
			commAllowed= false;
		}
	}
	
	return commAllowed;
*/
}

bool UserData::IsAllowedProfileViewing(
	bool *friendsOnly)
{
	return true;
/*
	bool viewingAllowed= false;
	
	assert(friendsOnly!=NULL);
	*friendsOnly= false;
	
	if (IsSignedIn())
	{
		BOOL allowed= FALSE, allowedFriendsOnly= FALSE;
		DWORD result= XUserCheckPrivilege(m_userIndex, XPRIVILEGE_PROFILE_VIEWING, &allowed);
		
		if (result==ERROR_SUCCESS)
		{
			viewingAllowed= (allowed==TRUE);
			result= XUserCheckPrivilege(m_userIndex, XPRIVILEGE_PROFILE_VIEWING_FRIENDS_ONLY, &allowedFriendsOnly);
			if (result==ERROR_SUCCESS)
			{
				*friendsOnly= (allowedFriendsOnly==TRUE);
			}
		}
		else
		{
			viewingAllowed= false;
		}
	}
	
	return viewingAllowed;
*/
}

bool UserData::IsAllowedUserCreatedContent(
	bool *friendsOnly)
{
	return true;
/*
	bool uccAllowed= false;
	
	assert(friendsOnly!=NULL);
	*friendsOnly= false;
	
	if (IsSignedIn())
	{
		if (IsGuest())
		{
			// XUserCheckPrivilege() returns 'disallowed' for guest profiles
			uccAllowed= true;
		}
		else
		{
		BOOL allowed= FALSE, allowedFriendsOnly= FALSE;
		DWORD result= XUserCheckPrivilege(m_userIndex, XPRIVILEGE_USER_CREATED_CONTENT, &allowed);
		
		if (result==ERROR_SUCCESS)
		{
			uccAllowed= (allowed==TRUE);
			result= XUserCheckPrivilege(m_userIndex, XPRIVILEGE_USER_CREATED_CONTENT_FRIENDS_ONLY, &allowedFriendsOnly);
			if (result==ERROR_SUCCESS)
			{
				*friendsOnly= (allowedFriendsOnly==TRUE);
			}
		}
		else
		{
			uccAllowed= false;
		}
	}
	
	return uccAllowed;
*/
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

void UserManagerClass::Startup()
{
	GetPresenceUpdateEvent().Request( GetPresenceUpdateFunctor() );
	GetDeviceChangeEvent().Request( GetDeviceChangeFunctor() );
}

//-----------------------------------------------------------------------------

void UserManagerClass::Shutdown()
{
	GetPresenceUpdateEvent().Cancel( GetPresenceUpdateFunctor() );
	GetDeviceChangeEvent().Cancel( GetDeviceChangeFunctor() );
}

//-----------------------------------------------------------------------------

bool UserManagerClass::RequestDevice(unsigned userIndex, BaseFunctor1<DeviceRequestResult&> callback, bool forceShow)
{
	UserData* user = GetUser(userIndex);
	if (user != NULL)
	{
		// Assume any single map will fit in 64k
		ULONGLONG requiredSize = 0;//XContentCalculateSize( 64 * 1024, 1 );
		user->OnSetDeviceCallback( callback );
		Functor1<UserData, DeviceRequestResult&> func(user, &UserData::SetDevice );
		if (Input.RequestDeviceSelector(func, userIndex, requiredSize, forceShow || user->GetForceShowDeviceSelector() ))
		{
			return true;
		}
	}
	return false;
}

bool UserManagerClass::RequestDevice(unsigned userIndex, bool forceShow )
{
	return RequestDevice( userIndex, BaseFunctor1<DeviceRequestResult&>(), forceShow );
}

//-----------------------------------------------------------------------------

// XN_SYS_SIGNINCHANGED
void UserManagerClass::OnSignInChanged()
{
	// flush data for users that change
	for (unsigned i=0; i < countof(m_userList); ++i)
	{
		UserData& user = m_userList[i];
		XUSER_SIGNIN_STATE old_state = user.GetLastSignInState();
		XUSER_SIGNIN_STATE new_state = XUserGetSigninState( user.m_userIndex );

		if (new_state != old_state)
		{
			SignInEventSignal::Enum signal = SignInEventSignal::Invalid;

			if (new_state == eXUserSigninState_NotSignedIn)
			{
				// If new state is invalid someone must have signed out
				signal = SignInEventSignal::SignOut;
				Debug::Print( "Sign out - user %d (%0.4f)\n", i, Global.GetTime() );
			}
			else if (old_state == eXUserSigninState_NotSignedIn)
			{
				// If old state was invalid someone just signed in
				signal = SignInEventSignal::SignIn;
				Debug::Print( "Sign in  - user %d (%0.4f)\n", i, Global.GetTime() );
			}
			else
			{
				// otherwise, we likely lost connection to LIVE
				if (new_state == eXUserSigninState_SignedInLocally)
				{
					// Lost connection to LIVE
					ASSERT( old_state == eXUserSigninState_SignedInToLive );
					signal = SignInEventSignal::DisconnectFromLive;
					Debug::Print( "Lost connection to LIVE - user %d (%0.4f)\n", i, Global.GetTime() );
				}
				else if (new_state == eXUserSigninState_SignedInToLive)
				{
					// Gained connection to LIVE
					ASSERT( old_state == eXUserSigninState_SignedInLocally );
					signal = SignInEventSignal::ConnectToLive;
					Debug::Print( "Connected to LIVE - user %d (%0.4f)\n", i, Global.GetTime() );
				}
			}

			ASSERT( signal != SignInEventSignal::Invalid );
			SignInEventSignal sig( signal, i );
			UserChanged.Send( &sig );

			user.Clear();
			user.SetLastSignInState(new_state);
		}
	}
}

// XN_SYS_STORAGEDEVICESCHANGED
void UserManagerClass::OnDevicesChanged()
{
	for( unsigned i=0; i<countof(m_userList); ++i )
	{
		UserData& user = m_userList[i];
		XCONTENTDEVICEID device = user.GetStorageDevice();
		if( device != XCONTENTDEVICE_ANY )
		{
			DWORD check = 0;//XContentGetDeviceState(device,NULL);
			if(check == ERROR_DEVICE_NOT_CONNECTED)
			{
				// Clears the current device selected and prohibits automatic
				// selection next time user wants a device
				user.InvalidateStorageDevice();
			}
		}
	}
	MapManager.SetCurrentUser( INVALID_XUID ); // flush all user maps

	if( XuiChooseMap::instance != NULL )
	{
		XuiChooseMap::instance->SetDirty();
	}
}

//-----------------------------------------------------------------------------

void UserManagerClass::UpdatePresence()
{
	for (unsigned i=0; i < countof(m_userList); ++i)
	{
		m_userList[i].m_richPresence.Update();
	}
}

bool UserManagerClass::UserCreatedContentAllowed(
	void)
{
	bool allowed= true;
	
	for (long userIndex= 0; allowed && userIndex<countof(m_userList); userIndex++)
	{
		UserData *user= GetUser(userIndex);
		
		if (user->IsSignedInToLive())
		{
			bool friendsOnly;
			
			allowed&= user->IsAllowedUserCreatedContent(&friendsOnly);
			// we ignore the friends-only flag
			//allowed&= !friendsOnly;
		}
	}
	
	return allowed;
}

bool UserManagerClass::MultiplayerAllowed(
	void)
{
	bool allowed= true;
	
	for (long userIndex= 0; allowed && userIndex<countof(m_userList); userIndex++)
	{
		UserData *user= GetUser(userIndex);
		
		if (user->IsSignedInToLive())
		{
			allowed&= user->IsAllowedMultiplayer();
		}
	}
	
	return allowed;
}

//-----------------------------------------------------------------------------

extern EventSource DeviceChangeEvents;
EventSource& UserManagerClass::GetDeviceChangeEvent()
{
	return DeviceChangeEvents;
}

EventSource& UserManagerClass::GetPresenceUpdateEvent()
{
	return Timing.OnePerSecond;
}

BaseFunctor0 UserManagerClass::GetDeviceChangeFunctor()
{
	return Functor<UserManagerClass>(this, &UserManagerClass::OnDevicesChanged );
}

BaseFunctor0 UserManagerClass::GetPresenceUpdateFunctor()
{
	return Functor<UserManagerClass>(this, &UserManagerClass::UpdatePresence);
}
