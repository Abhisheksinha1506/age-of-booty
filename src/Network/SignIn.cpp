#include "stdafx.h"
#include "SignIn.h"
#include "Player\UserManager.h"
#include "Live\Invite.h"
#include "Util\LicenseManager.h"

// Singleton
SignInClass SignIn;

//-----------------------------------------------------------------------------

SignInClass::~SignInClass()
{
}

//

void SignInClass::Initialize()
{
/*
	if (m_notifyHandle == NULL)
	{
		m_notifyHandle = XNotifyCreateListener( XNOTIFY_ALL ); //XNOTIFY_SYSTEM | XNOTIFY_LIVE );
		if( m_notifyHandle == NULL || m_notifyHandle == INVALID_HANDLE_VALUE )
		{
			ATG::FatalError( "Failed to create state notification listener.\n" );
		}
	}
*/
}

//-----------------------------------------------------------------------------

bool SignInClass::IsSignedIn(int userIndex)
{
	UserData* user = UserManager.GetUser(userIndex);
	if (user != NULL)
	{
		return user->IsSignedIn();
	}
	return false;
}

bool SignInClass::IsSignedInToLive(int userIndex)
{
	UserData* user = UserManager.GetUser(userIndex);
	if (user != NULL)
	{
		return user->IsSignedInToLive();
	}
	return false;
}

bool SignInClass::IsGuest(int userIndex)
{
	UserData* user = UserManager.GetUser(userIndex);
	if (user != NULL)
	{
		return user->IsGuest();
	}
	return false;
}

//static
bool SignInClass::IsEveryoneSignedInToLive(
	void)
{
	bool everyoneSignedInToLive= false;
	
	for (long userIndex= 0; userIndex<XUSER_MAX_COUNT; userIndex++)
	{
		UserData *user= UserManager.GetUser(userIndex);
		
		if (user!=NULL)
		{
			if (user->IsSignedIn())
			{
				if (user->IsSignedInToLive())
				{
					everyoneSignedInToLive= true;
				}
				else
				{
					everyoneSignedInToLive= false;
					break;
				}
			}
			//else, not signed in - ignore
		}
	}
	
	return everyoneSignedInToLive;
}

//-----------------------------------------------------------------------------

#include "Player\PlayerManager.h"

// Todo: should this be a function of PlayerManager?
void UpdatePlayerNames()
{
	PlayerList plist = PlayerManager.GetPlayerList();
	for (unsigned i=0; i<plist.size(); ++i)
	{
		Player* player = plist[i];
		int index = player->GetControllerIndex();
		// Only check names of local players with controllers (don't rename AI here)
		if (player->IsLocal() && (index != -1))
		{
			// Get player's display name from their gamertag
			WCHAR wName[256] = {0};
			XUserGetName( DWORD(index), wName, 256 );
			if (wName[0] == 0)
			{
				wcsncpy_s(wName, countof(wName), StringTable::Lookup(IDS_PLAYER_NAME_NOT_SIGNED_IN), _TRUNCATE);
#ifndef RETAIL_BUILD
				// If this player is signed in, they should have a valid gamer tag.  Throw an error if not
				if (SignIn.IsSignedIn(index))
				{
					char old_name[32];
					wcstombs(old_name, player->GetGamerTag(), countof(old_name)); 
					ERROR( "User #%d (%s) no longer has a valid gamer tag", index, old_name );
				}
#endif
			}
			const WCHAR* tag = player->GetGamerTag();
			if (wcscmp(wName,tag) != 0)
			{
				// Name changed!
				player->SetGamerTag( wName );
			}

			XUID xuid;
			XUserGetXUID( index, &xuid );
			player->SetXuid( xuid );
		}
	}
}

//-----------------------------------------------------------------------------

// mechanism to send signal to NotSignIn dialog
EventSource1 SystemUI;
EventSource DeviceChangeEvents;
EventSource InputDevicesChangedEvents;

void SignInClass::Update()
{
	DWORD msg;
	ULONG_PTR param;

	if( XNotifyGetNext( m_notifyHandle, 0, &msg, &param ) )
	{
		switch( msg )
		{
			case XN_SYS_SIGNINCHANGED:
				//result |= SIGNIN_USERS_CHANGED;
				//QuerySignInStatus(); // who is signed in?
				UpdatePlayerNames();
				UserManager.OnSignInChanged();
				LicenseManager.CheckLicenseStatus();
				break;

			case XN_SYS_UI:
				//result |= SYSTEM_UI_CHANGED;
				m_showingUI = (param != 0);
				SystemUI.Send( (void*)param ); // true/false
				if (m_showingUI)
				{
					Game.Pause(GameClass::PauseReason::XboxGuide);
				}
				else
				{
					Game.Resume(GameClass::PauseReason::XboxGuide);
					// in case we are returning from marketplace UI
					LicenseManager.CheckLicenseStatus();
				}
				break;

			case XN_SYS_STORAGEDEVICESCHANGED:
				DeviceChangeEvents.Send();
				break;
		/*
			case XN_SYS_INPUTDEVICESCHANGED:
				InputDevicesChangedEvents.Send();
		*/
			case XN_LIVE_CONNECTIONCHANGED:
				//result |= CONNECTION_CHANGED;
				break;

			case XN_FRIENDS_PRESENCE_CHANGED:
				// another common event that we can ignore?
				break;

			case XN_LIVE_INVITE_ACCEPTED:
			{
			/*
				DWORD user = param;
				XINVITE_INFO info;
				HRESULT hr = XInviteGetAcceptedInfo( user, &info );
				Invite.Accept( info );
			*/
				break;
			}
			default:
				Debug::Print("XNotify unknown = %d\n", msg);
				break;

		} // switch
	}
}

//-----------------------------------------------------------------------------
