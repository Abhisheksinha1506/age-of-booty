#include "stdafx.h"
#include "MigrateClient.h"
#include "Session.h"
#include "Packets.h"
#include "Modes\TitleMode.h"

MigrateClass Migrate;

//-----------------------------------------------------------------------------
// Public functions
//-----------------------------------------------------------------------------

MigrateClass::MigrateClass()
{
	m_status = MigrateStatus::NotStarted;
	ZeroMemory( &m_sessionInfo, sizeof(m_sessionInfo) );
}

MigrateClass::~MigrateClass()
{
	Stop();
}

void MigrateClass::Start( const XSESSION_INFO &info )
{
	int num = PlayerManager.NumPlayers();

	m_sessionInfo = info;
	m_status = MigrateStatus::LeaveOldSession;
	m_joinAttempts = 0;
	m_timeMigrationStarted = Global.GetTime();

	Functor<MigrateClass> func(this, &MigrateClass::Update);
	Timing.PerFrame.Request( func );
}

void MigrateClass::Stop()
{
	if( m_status != MigrateStatus::NotStarted )
	{
		m_status = MigrateStatus::NotStarted;

		Functor<MigrateClass> func(this, &MigrateClass::Update);
		Timing.PerFrame.Cancel( func );
	}
}

//-----------------------------------------------------------------------------
// Private functions
//-----------------------------------------------------------------------------

void MigrateClass::Update()
{
	switch( m_status )
	{
		//---------------------------------------------------------------------

		case MigrateStatus::NotStarted:
		{
			ERROR( "Should never update Migration Class if it hasn't been started" );
			break;
		}

		//---------------------------------------------------------------------

		case MigrateStatus::LeaveOldSession:
		{
			float elapsed = Global.GetTime() - m_timeMigrationStarted;

			if( Network.GetSession()->IsValid() )
			{
				// Kill our old session if one exists
				Network.GetSession()->RequestDestroySession();
			}
			else if( !Network.GetSession()->IsWaitingOnOverlap() )
			{
				// No session exists and all session overlaps are complete
				m_additionalUsersToJoin.clear();
				PlayerList players = PlayerManager.GetPlayerList();
				FOREACH( PlayerList, players, it )
				{
					Player *player = *it;
					if( player->IsLocal() && (player->GetPlayerId() != Game.GetLobbyOwner()) )
					{
						// Keep track of local players who aren't the lobby owner.
						// They will be destroyed and recreated after reconnecting
						BYTE user = player->GetControllerIndex();
						m_additionalUsersToJoin.push_back( user );
						player->SetQuit();
					}
				}
				// Delete all players except the lobby owner.  We'll get new players when we rejoin
				PlayerManager.Cleanup();

				// TODO: This should support private match migration too
				bool matchmaking = true;
				bool ranked = false;
				Network.GetSession()->FindLiveGame( matchmaking, ranked );

				m_timeMigrationStarted = Global.GetTime();
				m_status = MigrateStatus::InitialWait;
			}
			break;
		}

		//---------------------------------------------------------------------

		case MigrateStatus::InitialWait:
		{
			// TODO: Figure out what exactly the conditions we want to wait
			//       here for instead of just waiting three seconds.
			float elapsed = Global.GetTime() - m_timeMigrationStarted;
			if( elapsed > 3.0f )
			{
				m_status = MigrateStatus::JoinGame;
			}
			break;
		}

		//---------------------------------------------------------------------

		case MigrateStatus::JoinGame:
		{
			// TODO: Add time out value to this state?
			if( Network.GetSession()->CanTryJoin() )
			{
				Network.GetSession()->TryJoin( &m_sessionInfo );
				m_joinAttempts++;
				m_status = MigrateStatus::Joining;
			}
			break;
		}

		//---------------------------------------------------------------------

		case MigrateStatus::Joining:
		{
			if( Network.GetSession()->IsConnecting() || Network.GetSession()->IsCreatingSession() )
			{
				// nop... Just wait for session to be created.
			}
			else if( Network.GetSession()->IsJoining() )
			{
				// TODO: Time out here if joining takes too long or rely on connection timing out?
			}
			else if( Network.GetSession()->IsJoined() )
			{
				Player *player = PlayerManager.FindPlayer( Game.GetLobbyOwner() );
				bool ranked = false;
				// TODO: Add MatchType and ranked bool to migration packet
				if (Matchmaking.IsStarted())
				{
					Matchmaking.Stop();
				}
				Matchmaking.Start( player->GetControllerIndex(), MatchType::Any, ranked );

				m_timeMigrationStarted = Global.GetTime();
				m_status = MigrateStatus::WaitToJoinAdditional;
			}
			else
			{
				// Our join attempt failed...
				Debug::Print( "Client migration join attempt #%d failed %0.2fs after migration started\n", m_joinAttempts, (float)(Global.GetTime() - m_timeMigrationStarted) );
				if (m_joinAttempts < 2)
				{
					m_status = MigrateStatus::JoinGame;
				}
				else
				{
					DisplayAlertDialog(
						XUSER_INDEX_ANY,
						NULL,
						AlertDialogStyle::OK,
						IDS_ALERT_LOST_CONNECTION_TO_SERVER);
					Stop();

					// Return to the main menu if joining via an invite fails
					Global.ChangeGameMode( TitleMode::StaticClassId() );
				}
			}
			break;
		}

		//---------------------------------------------------------------------

		case MigrateStatus::WaitToJoinAdditional:
		{
			// TODO: Figure out what exactly the conditions we want to wait
			//       here for instead of just waiting three seconds.
			float elapsed = Global.GetTime() - m_timeMigrationStarted;
			if( elapsed > 0.0f )
			{
				m_status = MigrateStatus::JoinAdditional;
			}
			break;
		}

		//---------------------------------------------------------------------

		case MigrateStatus::JoinAdditional:
		{
			UserList user_list;
			for( int i = 0; i < (int)m_additionalUsersToJoin.size(); i++ )
			{
				BYTE user = m_additionalUsersToJoin[i];
				Player *player = PlayerManager.FindPlayer( user );
				if( player == NULL )
				{
					user_list.push_back( i );
				}
			}

			if( !user_list.empty() )
			{
				JoinRequestPacket packet( user_list, m_sessionInfo.sessionID, Network.GetXna(), JoinRequestType::StayConnectedIfFail );
				Network.SendToServer( packet );
			}

			m_additionalUsersToJoin.clear();
			m_status = MigrateStatus::Done;
			break;
		}

		//---------------------------------------------------------------------

		case MigrateStatus::Done:
		{
			Stop();
			break;
		}
	}
}
