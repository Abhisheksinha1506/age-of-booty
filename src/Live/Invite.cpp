#include "stdafx.h"
#include "Invite.h"
#include "Modes\TitleMode.h"
#include "Modes\LobbyMode.h"
#include "Modes\PlayMode.h"
#include "Modes\MapEditorMode.h"
#include "Modes\SplashScreenMode.h"
#include "Util\Timing.h"
#include "Network\NetConnection.h"
#include "Network\NetSession.h"
#include "MatchmakingConfig.h"
#include "Util\FileLoader.h"

InviteClass Invite;

//-----------------------------------------------------------------------------
// Public functions
//-----------------------------------------------------------------------------

InviteClass::InviteClass()
{
	m_status = InviteStatus::NotStarted;
	ZeroMemory( &m_inviteInfo, sizeof(m_inviteInfo) );
	m_invitee = -1;
}

InviteClass::~InviteClass()
{
	Stop();
}

void InviteClass::Accept( const XINVITE_INFO &info )
{
#ifdef _DEBUG
	__asm int 3;
#endif
/*
	for( int i = 0; i < XUSER_MAX_COUNT; i++ )
	{
		XUID xuid;
		XUserGetXUID( i, &xuid );
		if( xuid == info.xuidInvitee )
		{
			m_invitee = i;
		}
	}

	if( m_invitee >= XUSER_MAX_COUNT )
	{
		ERROR( "Can't find the user who accepted the game invite" );
	}
	else if( m_status != InviteStatus::NotStarted )
	{
		ERROR( "Another game invite is being processed." );
	}
	else
	{
		// Check if we accepted an invite to a game we're already in
		bool already_in_game = false;
		if (Network.GetSession()->IsLive())
		{
			XNKID session_id = Network.GetSession()->GetSessionId();
			if (memcmp(&session_id, &info.hostInfo.sessionID, sizeof(XNKID)) == 0)
			{
				// If this controller has user data, make sure it's not ghosted
				UserData *user_data = UserManager.GetUser( m_invitee );
				if (user_data != NULL)
				{
					user_data->SetHidden( false );
				}

				already_in_game = true;
			}
		}

		// Skip normal invitation steps if invite was to a game this box is already in
		if (already_in_game == false)
		{
		m_status = InviteStatus::WaitingForTitleMode;
		m_inviteInfo = info;

		Functor0<InviteClass> func(this, &InviteClass::Update);
		Timing.PerFrame.Request( func );

	}
*/
}

void InviteClass::Stop()
{
	if( m_status != InviteStatus::NotStarted )
	{
		m_status = InviteStatus::NotStarted;

		Functor<InviteClass> func(this, &InviteClass::Update);
		Timing.PerFrame.Cancel( func );
	}
}

//-----------------------------------------------------------------------------
// Returns true if we're in the middle of trying to accept an invite
bool InviteClass::IsStarted()
{
	return m_status != InviteStatus::NotStarted;
}

//-----------------------------------------------------------------------------

void InviteClass::SetJoinDenyReason(JoinDenyReason reason)
{
	m_joinDenyReason = reason;
}

//-----------------------------------------------------------------------------
// Private functions
//-----------------------------------------------------------------------------

void InviteClass::Update()
{
	// If we're still watching the intro movies, don't do anything.
	// We need to give the game a chance to load.
	if( Global.GetActiveMode()->GetClassId() == SplashScreenMode::StaticClassId() )
	{
		return;
	}

	switch( m_status )
	{
		//---------------------------------------------------------------------

		case InviteStatus::NotStarted:
		{
			ERROR( "Should never update Invite status if it hasn't been started" );
			break;
		}

		//---------------------------------------------------------------------

		case InviteStatus::Started:
		{
			ClassId mode_id = Global.GetActiveMode()->GetClassId();
			if( mode_id == PlayMode::StaticClassId() ||
				mode_id == MapEditorMode::StaticClassId() )
			{
				m_status = InviteStatus::GetConfirmation;
			}
			else
			{
				m_status = InviteStatus::ConfirmationReceived;
			}
			break;
		}

		//---------------------------------------------------------------------

		case InviteStatus::GetConfirmation:
		{
			LPCWSTR title = StringTable::Lookup( IDS_INVITE_CONFIRMATION_TITLE );
			LPCWSTR message = StringTable::Lookup( IDS_INVITE_CONFIRMATION_MESSAGE );
			LPCWSTR button_names[2] =
			{
				StringTable::Lookup( IDS_INVITE_CONFIRMATION_BUTTON_YES ),
				StringTable::Lookup( IDS_INVITE_CONFIRMATION_BUTTON_NO )
			};

			ZeroMemory( &m_confirmationResult, sizeof(m_confirmationResult) );
			ZeroMemory( &m_confirmationOverlapped, sizeof(m_confirmationOverlapped) );
			
		/*XXX
			HRESULT hr = XShowMessageBoxUI(
				m_invitee,							//DWORD dwUserIndex,
				title,								//LPCWSTR wszTitle,
				message,							//LPCWSTR wszText,
				2,									//DWORD cButtons,
				button_names,
				m_confirmationResult.dwButtonPressed,		//DWORD dwFocusButton,
				XMB_ALERTICON,		//DWORD dwFlags,
				&m_confirmationResult,		//PMESSAGEBOX_RESULT pResult,
				&m_confirmationOverlapped	//PXOVERLAPPED *pOverlapped
				);

			if( hr == ERROR_IO_PENDING )
			{
				m_status = InviteStatus::WaitingForConfirmation;
			}
		*/
			break;
		}

		//---------------------------------------------------------------------

		case InviteStatus::WaitingForConfirmation:
		{
			if( XHasOverlappedIoCompleted(&m_confirmationOverlapped) )
			{
				DWORD result;
				HRESULT hr = ERROR_SUCCESS;//XGetOverlappedResult( &m_confirmationOverlapped, &result, false );
				if( (hr == ERROR_SUCCESS) && (m_confirmationResult.dwButtonPressed == 0) )
				{
					m_status = InviteStatus::ConfirmationReceived;
				}
				else
				{
					Invite.Stop();
				}
			}
			break;
		}

		//---------------------------------------------------------------------

		case InviteStatus::ConfirmationReceived:
		{
			// Tell game to enter title mode
			if( Global.GetActiveMode()->GetClassId() != TitleMode::StaticClassId() )
			{
				Global.ChangeGameMode( TitleMode::StaticClassId() );
			}
			m_status = InviteStatus::WaitingForTitleMode;
			break;
		}

		//---------------------------------------------------------------------

		case InviteStatus::WaitingForTitleMode:
		{
			// Don't progress invite state machine unless file loader is done
			if (!FileLoader.IsBusy())
			{
				// Game was told to enter title mode in Accept, but it can take a frame
				if( Global.GetActiveMode()->GetClassId() == TitleMode::StaticClassId() )
				{
					if( Network.GetSession()->IsValid() )
					{
						// If there was an old session, destroy it
						Network.GetSession()->RequestDestroySession();
					}
					else if( !Network.GetSession()->IsValid() && !Network.GetSession()->IsWaitingOnOverlap() )
					{
						// Once the session is totally destroyed, continue
						LobbyMode::SetUserIndex( m_invitee );
						Global.ChangeGameMode( LobbyMode::StaticClassId() );
						m_status = InviteStatus::WaitingForLobbyMode;
					}
				}
			}
			break;
		}

		//---------------------------------------------------------------------

		case InviteStatus::WaitingForLobbyMode:
		{
			// Game was told to enter lobby mode, but it can take a frame
			if( Global.GetActiveMode()->GetClassId() == LobbyMode::StaticClassId() )
			{
				Network.GetSession()->FindLiveGame();
				m_timeTryJoinStarted = Global.GetTime();
				m_status = InviteStatus::Join;
			}
			break;
		}

		//---------------------------------------------------------------------

		case InviteStatus::Join:
		{
			float elapsed_time = Global.GetTime() - m_timeTryJoinStarted;
			if( elapsed_time > MatchmakingConfig.GetOptions().TryJoinTimeout )
			{
				// Timed out... join attempt failed
				DisplayAlertDialog(
					XUSER_INDEX_ANY,
					NULL,
					AlertDialogStyle::OK,
					IDS_ALERT_JOIN_FAILED_DIALOG_MESSAGE,
					IDS_ALERT_JOIN_FAILED_DIALOG_TITLE);
				Stop();

				// Return to the main menu if joining via an invite fails
				Global.ChangeGameMode( TitleMode::StaticClassId() );
			}
			else if( Network.GetSession()->CanTryJoin() )
			{
				//__asm int 3;
//				Network.GetSession()->TryJoin( &m_inviteInfo.hostInfo );
				m_status = InviteStatus::Joining;
			}
			break;
		}

		//---------------------------------------------------------------------

		case InviteStatus::Joining:
		{
			NetSession *session = Network.GetSession();
			bool join_failed = false;

			if( session->IsConnecting() || session->IsCreatingSession() )
			{
				// nop.  Just wait for session to be created.
			}
			else if( session->IsJoining() )
			{
				float elapsed_time = Global.GetTime() - m_timeTryJoinStarted;
				if( elapsed_time > MatchmakingConfig.GetOptions().TryJoinTimeout )
				{
					join_failed = true;
				}
			}
			else if( session->IsJoined() )
			{
				bool disconnect= false;
				
				Stop();
				
				// if our box is not allowed UCC, we cannot enter a private game lobby
				if (!UserManager.UserCreatedContentAllowed())
				{
					const MapInfo *mapInfo= MapManager.Find(Game.Settings.Map);
					
					if (mapInfo!=NULL)
					{
						if (mapInfo->GetSource()==MapSource::UserCreated)
						{
							// inform user
							DisplayAlertDialog(
								XUSER_INDEX_ANY,
								NULL,
								AlertDialogStyle::OK,
								IDS_ALERT_UCC_BLOCKED_MESSAGE,
								IDS_ALERT_UCC_BLOCKED_TITLE);
							disconnect= true;
						}
					}
				}
				// if our box is not allowed to play multiplayer, we cannot enter the lobby
				else if (!UserManager.MultiplayerAllowed())
				{
					join_failed = true;
					m_joinDenyReason = JoinDenyReason::MultiplayerBlocked;
					disconnect= true;
				}
				
				if (disconnect)
				{
					// cut our connection to the server
					NetConnection *connection= session->GetServer();
					
					if (connection!=NULL)
					{
						// buh-bye
						connection->Destroy();
					}
				}
			}
			else
			{
				join_failed = true;
			}

			if( join_failed )
			{
				DWORD join_failure_message = IDS_UNKNOWN;
				switch( m_joinDenyReason )
				{
					case JoinDenyReason::GameStarted:
						join_failure_message = IDS_ALERT_JOIN_FAILED_GAME_STARTED;
						break;
					case JoinDenyReason::LobbyFull:
						join_failure_message = IDS_ALERT_JOIN_FAILED_LOBBY_FULL;
						break;
					case JoinDenyReason::NoConnection:
						join_failure_message = IDS_ALERT_JOIN_FAILED_NO_CONNECTION;
						break;
					case JoinDenyReason::WrongVersion:
						join_failure_message = IDS_ALERT_JOIN_FAILED_WRONG_VERSION;
						break;
					case JoinDenyReason::MultiplayerBlocked:
						{
							join_failure_message = IDS_ALERT_MULTIPLAYER_BLOCKED_MESSAGE;
							// Check if You or Another controller are the cause of the problem
							UserData* user = UserManager.GetUser(m_invitee);
							if( user && user->IsSignedInToLive() && user->IsAllowedMultiplayer() )
							{
								join_failure_message = IDS_ALERT_MULTIPLAYER_OTHER_BLOCKED_MESSAGE;
							}
						}
						break;
					case JoinDenyReason::UserContentBlocked:
						join_failure_message = IDS_ALERT_UCC_BLOCKED_MESSAGE;
						break;

					case JoinDenyReason::None:
					case JoinDenyReason::Unknown:
					case JoinDenyReason::AlreadyJoined:
					default:
						join_failure_message = IDS_ALERT_JOIN_FAILED_DIALOG_MESSAGE;
						break;
				}

				DisplayAlertDialog(
					XUSER_INDEX_ANY,
					NULL,
					AlertDialogStyle::OK,
					join_failure_message,
					IDS_ALERT_JOIN_FAILED_DIALOG_TITLE);
				Stop();

				// Return to the main menu if joining via an invite fails
				Global.ChangeGameMode( TitleMode::StaticClassId() );
			}

			break;
		}
	}
}
