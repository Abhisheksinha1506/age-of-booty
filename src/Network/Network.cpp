#include "stdafx.h"
#include "Network.h"
#include "Packets.h"
#include "Player\PlayerManager.h"
#include "Facets\ResourceFacet.h"
#include "Facets\MovementFacet.h"
#include "Facets\RepairYardFacet.h"
#include "NetConnection.h"
//#include "Pirates.spa.h"
#include "SignIn.h"
#include "NetSession.h"
#include "World\World.h"
#include "Modes\LobbyMode.h"
#include "Modes\TitleMode.h"
#include "Modes\PlayMode.h"
#include "Modes\MapEditorMode.h"
#include "Live\Voice.h"
#include "Live\Matchmaking.h"
#include "Live\Invite.h"
#include "World\SpawnManager.h"
#include "Xui\XuiHud.h"
#include "Xui\CustomXuiDialog.h"

#include <boost/lexical_cast.hpp>

#include <Gamespy/gt2/gt2.h>
#include <Gamespy/gp/gp.h>
#include <ws2tcpip.h>

#include "UI\ChatPanel.h"
#include "Network\NetConnection.h"
// Singleton
NetworkClass Network;

#define DEBUG_SEND(name) if (Global.ShowPacketsSent) Debug::Print("Send %s.\n", name);
#define DEBUG_RECEIVED(name) if (Global.ShowPacketsReceived) Debug::Print("%s received.\n", name);

extern unsigned GetVersionId();

//

const int GamespyProductID = 11377;

//-----------------------------------------------------------------------------

float GetPlayerUpdateInterval()
{
	return Network.GetSendInterval();
}

//-----------------------------------------------------------------------------

void NetworkClass::GPErrorCallback( GPConnection * connection, void * arg, void * param )
{
	GPErrorArg * response = (GPErrorArg*) arg;

	NetworkClass * nc = (NetworkClass*) param;
	if ( nc )
	{
		nc->mGPSignInComplete;
		nc->mGPProfile = NULL;	// failure case

		nc->mGPError = response->errorCode;
		if ( response->errorCode == GP_FORCED_DISCONNECT )
		{
		// TODO: notify the user, return to main menu.
			g_XUserData[0].mSignInState = eXUserSigninState_NotSignedIn;
		}
	}
}

//

void NetworkClass::GPGetInfoCallback( GPConnection * connection, void * arg, void * param )
{
	GPGetInfoResponseArg * response = (GPGetInfoResponseArg*) arg;

	if ( response->result == GP_NO_ERROR )
	{
		NetworkClass * nc = (NetworkClass*) param;
		if ( nc )
		{
		// add buddy to list
			GamespyBuddyInfo search;
			search.mProfile = response->profile;

			std::vector<GamespyBuddyInfo>::iterator it = std::find( nc->mGamespyBuddies.begin(), nc->mGamespyBuddies.end(), search );
			if ( it != nc->mGamespyBuddies.end() )
			{
				GamespyBuddyInfo & buddyInfo = *it;

				buddyInfo.mNickname	= (const wchar_t*) response->nick;
				buddyInfo.mName	= (const wchar_t*) response->firstname;
				buddyInfo.mName += L" ";
				buddyInfo.mName	+= (const wchar_t*) response->lastname;
			}
		}
	}
}

//

void NetworkClass::GPBuddyRequestCallback( GPConnection * connection, void * arg, void * param )
{
	GPRecvBuddyRequestArg * response = (GPRecvBuddyRequestArg*) arg;

	NetworkClass * nc = (NetworkClass *) param;
	if ( nc )
	{
		
	}
}

//

void NetworkClass::GPBuddyStatusCallback( GPConnection * connection, void * arg, void * param )
{
	GPRecvBuddyStatusArg * response = (GPRecvBuddyStatusArg*) arg;

	NetworkClass * nc = (NetworkClass *) param;
	if ( nc )
	{
		GPBuddyStatus status;
		GPResult r = gpGetBuddyStatus( &(nc->mGPConnection), response->index, &status );

		nc->mGamespyBuddies[response->index].mStatus	= (const wchar_t*) status.statusString;
		nc->mGamespyBuddies[response->index].mLocation	= (const wchar_t*) status.locationString;
		nc->mGamespyBuddies[response->index].mProfile	= response->profile;

		if ( status.profile != response->profile )
		{
			int dummy = 1;
		}

		r = gpGetInfo( &(nc->mGPConnection), response->profile, GP_CHECK_CACHE, GP_NON_BLOCKING, GPGetInfoCallback, nc );
		if ( r != GP_NO_ERROR )
		{
			int dummy = 1;
		}
	}
}

//

void NetworkClass::GPBuddyMessageCallback( GPConnection * connection, void * arg, void * param )
{
	return;
	GPRecvBuddyMessageArg * response = (GPRecvBuddyMessageArg*) arg;

	NetworkClass * nc = (NetworkClass*) param;
	if ( nc )
	{
		GamespyBuddyInfo bi;
		bi.mProfile = response->profile;
		
		GamespyBuddyList::const_iterator it = std::find( nc->mGamespyBuddies.begin(), nc->mGamespyBuddies.end(), bi );
		if ( it != nc->mGamespyBuddies.end() )
		{
			std::wstring msg( (const wchar_t*) response->message );
			std::string smsg( msg.begin(), msg.end() );
			std::string snn( it->mNickname.begin(), it->mNickname.end() );

			Chat.ReceiveLine( msg, it->mNickname );
			//Debug::Print( "message from %s: %s\n", snn.c_str(), smsg.c_str() );			
		}
	}
}

//

void NetworkClass::GPBuddyUTMCallback( GPConnection * connection, void * arg, void * param )
{
	GPRecvBuddyUTMArg * response = (GPRecvBuddyUTMArg*) arg;
}

//

void NetworkClass::GPGameInviteCallback( GPConnection * connection, void * arg, void * param )
{
	GPRecvGameInviteArg * response = (GPRecvGameInviteArg*) arg;
	if ( response->productID == GamespyProductID )
	{
		NetworkClass * nc = (NetworkClass*) param;

		std::wstring nickname;

		GamespyBuddyList::const_iterator it = nc->mGamespyBuddies.begin();
		for ( ; it != nc->mGamespyBuddies.end(); ++it )
		{
			const GamespyBuddyInfo & gbi = *it;
			if ( gbi.mProfile == response->profile )
			{
				nickname = gbi.mNickname;
				break;
			}
		}

		if ( nickname.empty() )
		{
		// what to do here? we should only get invites from our buddies, but should handle the case where we get an
		// invite from someone not in our buddy list. call it a BUG

			//gpGetInfo( &mGPConnection, profile, GP_CHECK_CACHE, GP_NON_BLOCKING, GPGetInfoCallback, this );
			Debug::Print( "MP: Received gamespy invite from non-buddy." );
		}
		else
		{
			Debug::Print( "MP: Received gamespy invite from buddy: %s", std::string( nickname.begin(), nickname.end()).c_str() );

		// TODO: throw up a dialog that lets the user accept or reject the invite	
			std::wstring dialogMessage( StringTable::Lookup( IDS_GOT_INVITE_1 ) );
			dialogMessage += nickname;
			dialogMessage += StringTable::Lookup( IDS_GOT_INVITE_2 );

			XuiDialogInputStruct input;
			input.m_callback = Functor1<NetworkClass, XuiDialogReturnStruct& >(nc, &NetworkClass::InviteDialogCallback);
			DisplayAlertDialog( 0, NULL, AlertDialogStyle::OKCancel, -1, IDS_GOT_INVITE_TITLE, &input, IDS_ACCEPT_INVITE, IDS_REJECT_INVITE, XUSER_INDEX_DEFAULT, dialogMessage.c_str() );
		}
	}
}

//

void NetworkClass::InviteDialogCallback( XuiDialogReturnStruct & r )
{
	if ( r.m_resultEnum == XuiDialogReturnStruct::DIALOG_RESULT_OK )
	{
		ClassId mode_id = Global.GetActiveMode()->GetClassId();
		if ( mode_id == PlayMode::StaticClassId() || mode_id == MapEditorMode::StaticClassId() )
		{
		// get confirmation

			XuiDialogInputStruct input;
			input.m_callback = Functor1< NetworkClass, XuiDialogReturnStruct& >(this, &NetworkClass::InviteConfirmDialogCallback);

			DisplayAlertDialog( 0, NULL, AlertDialogStyle::OKCancel, IDS_INVITE_CONFIRMATION_MESSAGE, IDS_INVITE_CONFIRMATION_TITLE, &input, IDS_INVITE_CONFIRMATION_BUTTON_YES, IDS_INVITE_CONFIRMATION_BUTTON_NO );
		}
		else
		{
		// we have confirmation
			XuiDialogReturnStruct r;
			r.m_resultEnum = XuiDialogReturnStruct::DIALOG_RESULT_OK;
			InviteConfirmDialogCallback( r );
		}
	}
}

//

void  NetworkClass::InviteConfirmDialogCallback( XuiDialogReturnStruct & r )
{
	if ( r.m_resultEnum == XuiDialogReturnStruct::DIALOG_RESULT_OK )
	{
	// Tell game to enter title mode
		if( Global.GetActiveMode()->GetClassId() != TitleMode::StaticClassId() )
		{
			Global.ChangeGameMode( TitleMode::StaticClassId() );
		}

	// TODO: gotta wait for title mode, then switch to lobby mode, and join the appropriate game
	}
}

//

void NetworkClass::GPTransferCallback( GPConnection * connection, void * arg, void * param )
{
	GPTransferCallbackArg * response = (GPTransferCallbackArg*) arg;
}

//

void NetworkClass::GPBuddyAuthCallback( GPConnection * connection, void * arg, void * param )
{
	GPRecvBuddyAuthArg * response = (GPRecvBuddyAuthArg*) arg;
}

//

void NetworkClass::GPBuddyRevokeCallback( GPConnection * connection, void * arg, void * param )
{
	GPRecvBuddyRevokeArg * response = (GPRecvBuddyRevokeArg*) arg;
}

//

#include <shlobj.h>
#include <io.h>
#include <direct.h>

//

void SaveProfileInfo( const std::wstring & nickName, const std::wstring & email, const std::wstring & password )
{
	char path[MAX_PATH];
	if ( SHGetSpecialFolderPath( g_hWnd, path, CSIDL_APPDATA, TRUE ) )
	{
		strcat( path, "\\AgeOfBooty" );

		if ( _access( path, 0 ) == -1 )
		{
			_mkdir( path );
		}

		//std::string snick( nickName.begin(), nickName.end() );
		char fileName[MAX_PATH];
		sprintf( fileName, "%s\\profile.txt", path );

		FILE * f = fopen( fileName, "wt" );
		if ( f )
		{
			fwprintf( f, nickName.c_str() );
			fwprintf( f, L"\n" );
			fwprintf( f, email.c_str() );
			fwprintf( f, L"\n" );
			fwprintf( f, password.c_str() );
			fwprintf( f, L"\n" );

			fclose( f );
		}
	}
}

//

void NetworkClass::GamespyResetInvites( void )
{
	GamespyBuddyList::iterator it = mGamespyBuddies.begin();
	for ( ; it != mGamespyBuddies.end(); ++it )
	{
		(*it).mInvited = false;
	}
}

//

void NetworkClass::GPConnectCallback( GPConnection * connection, void * arg, void * param )
{
	GPConnectResponseArg * response = (GPConnectResponseArg*) arg;

	NetworkClass * nc = (NetworkClass*) param;
	if ( nc )
	{
		if ( response->result == GP_NO_ERROR )
		{
			int numBuddies;
			gpGetNumBuddies( &(nc->mGPConnection), &numBuddies );

			nc->mGamespyBuddies.clear();
			nc->mGamespyBuddies.resize( numBuddies );

			nc->mGPProfile = response->profile;

			Debug::Print( "MP - Successfully signed into Gamespy account.\n" );
			gpSetStatus( connection, GP_ONLINE, (const gsi_char*) L"Online", (const gsi_char*) L"Playing AGE OF BOOTY!" );

			//DialogBox( g_hInstance, MAKEINTRESOURCE(IDD_FORMVIEW), g_hWnd, CDKeyDialogProc );

			SaveProfileInfo( nc->mGPNickname, nc->mGPEmail, nc->mGPPassword );
			XUserSetName( 0, nc->mGPNickname.c_str(), eXUserSigninState_SignedInToLive );
		}
		else
		{
			nc->mGPProfile = NULL;
			nc->mGPNickname.clear();
			nc->mGPEmail.clear();
			nc->mGPPassword.clear();
		}

		nc->mGPSignInComplete = true;
	}
}

//

bool NetworkClass::GamespyProfileIsBuddy( int profile ) const
{
	bool result = false;

	GamespyBuddyList::const_iterator it = mGamespyBuddies.begin();
	for ( ; it != mGamespyBuddies.end(); ++it )
	{
		const GamespyBuddyInfo & b = *it;
		if ( b.mProfile == profile )
		{
			result = true;
			break;
		}
	}

	return result;
}

//

bool NetworkClass::GamespySignInComplete( void ) const
{
	return mGPSignInComplete;
}


bool NetworkClass::GamespyIsSignedIn( void ) const
{
	return mGPSignInComplete && ( mGPProfile != NULL );
}

//

bool NetworkClass::GamespyInvitePlayer( GPProfile profile, const gsi_char* locationString )
{
	bool result = false;
	if ( mGPConnection )
	{
		GPResult r = gpInvitePlayer( &mGPConnection, profile, GamespyProductID, locationString );
		result = ( r == GP_NO_ERROR );

		if ( result )
		{
			GamespyBuddyInfo bi;
			bi.mProfile = profile;

			GamespyBuddyList::iterator it = std::find( mGamespyBuddies.begin(), mGamespyBuddies.end(), bi );
			if ( it != mGamespyBuddies.end() )
			{
				GamespyBuddyInfo & buddy = *it;
				buddy.mInvited = true;
			}
		}
	}
	return result;
}

//

bool NetworkClass::GamespyAddBuddy( const gsi_char* nickname )
{
	mGPSearchNickname = (const wchar_t*) nickname;

	gsi_char blank[] = { 0 };
	GPResult r = gpProfileSearch( &mGPConnection, nickname, blank, blank, blank, blank, 0, GP_NON_BLOCKING, GPProfileSearchCallback, this );
	return r == GP_NO_ERROR;
}

//

bool NetworkClass::GamespySendBuddyMessage( const std::wstring & buddyNickname, const std::wstring & messageText )
{
	bool result = false;

	GamespyBuddyInfo bi;
	bi.mNickname = buddyNickname;

	GamespyBuddyList::const_iterator it = std::find( mGamespyBuddies.begin(), mGamespyBuddies.end(), bi );
	if ( it != mGamespyBuddies.end() )
	{
		GPResult r = gpSendBuddyMessage( &mGPConnection, it->mProfile, (const gsi_char*) messageText.c_str() );
		if ( r == GP_NO_ERROR )
		{
			result = true;
		}
	}

	return result;
}

//

void NetworkClass::GPProfileSearchCallback( GPConnection * connection, void * arg, void * param )
{
	GPProfileSearchResponseArg * response = (GPProfileSearchResponseArg*) arg;
	NetworkClass * nc = (NetworkClass*) param;

	if ( response->result == GP_NO_ERROR )
	{
		GPProfileSearchMatch * m = response->matches;
		int i;
		for ( i = 0; i < response->numMatches; i++, m++ )
		{
			std::wstring matchNick( (const wchar_t*) m->nick );
			if ( matchNick.compare( nc->mGPSearchNickname ) == 0 )
			{
				break;
			}
		}

		if ( i < response->numMatches )
		{
			gpSendBuddyRequest( &nc->mGPConnection, m->profile, (const gsi_char*) L"" );

		// TODO: notify caller somehow so appropriate UI can be displayed...
		}
	}
}

//


void NetworkClass::GamespySignIn( const gsi_char * nick, const gsi_char * email, const gsi_char * password )
{
// gotta do availability check
	const gsi_char * gameTitle = (const gsi_char*) L"plunderpc";
	const gsi_char * secretKey = (const gsi_char*) L"NmLqNN";

	GSIStartAvailableCheck( gameTitle );
	GSIACResult acResult;
	do
	{
		acResult = GSIAvailableCheckThink();
		
	} while ( acResult == GSIACWaiting );

	if ( acResult == GSIACAvailable )
	{
		mGPError = GP_GENERAL;
		mGPSignInComplete = false;

		GPResult r = gpInitialize( &mGPConnection, GamespyProductID, 0, GP_PARTNERID_GAMESPY );

		if ( r == GP_NO_ERROR )
		{
			r = gpSetCallback( &mGPConnection, GP_ERROR,				GPErrorCallback,		this );
			r = gpSetCallback( &mGPConnection, GP_RECV_BUDDY_REQUEST,	GPBuddyRequestCallback,	this );
			r = gpSetCallback( &mGPConnection, GP_RECV_BUDDY_STATUS,	GPBuddyStatusCallback,	this );
			r = gpSetCallback( &mGPConnection, GP_RECV_BUDDY_MESSAGE,	GPBuddyMessageCallback,	this );
			r = gpSetCallback( &mGPConnection, GP_RECV_BUDDY_UTM,		GPBuddyUTMCallback,		this );
			r = gpSetCallback( &mGPConnection, GP_RECV_GAME_INVITE,		GPGameInviteCallback,	this );
			r = gpSetCallback( &mGPConnection, GP_TRANSFER_CALLBACK,	GPTransferCallback,		this );
			r = gpSetCallback( &mGPConnection, GP_RECV_BUDDY_AUTH,		GPBuddyAuthCallback,	this );
			r = gpSetCallback( &mGPConnection, GP_RECV_BUDDY_REVOKE,	GPBuddyRevokeCallback,	this );

			mGPNickname = (wchar_t*) nick;
			mGPEmail	= (wchar_t*) email;
			mGPPassword = (wchar_t*) password;

			r = gpConnect( &mGPConnection, nick, email, password, GP_FIREWALL, GP_NON_BLOCKING, GPConnectCallback, this );

			if ( r != GP_NO_ERROR )
			{
			// failure
				mGPSignInComplete = true;
			}
		}
		else
		{
			mGPSignInComplete = true;
		}
	}
	else
	{
	// set failure case
		mGPSignInComplete = true;
	}
}

//

void NetworkClass::GamespySignOut( void )
{
	if ( mGPConnection )
	{
		gpDisconnect( &mGPConnection );
		mGPConnection = NULL;
		mGPProfile = NULL;
		mGPSignInComplete = false;
		Debug::Print( "MP signed out of Gamespy account.\n" );
	}
}

//

NetworkClass::NetworkClass()
{
	assert(this == &Network); // Enforce single instance!
	m_enableHosting = false;
	m_gameSession = NULL;
	m_partySession = NULL;
	m_sequence = 0;
	ZeroMemory( &m_xna, sizeof(m_xna) );

	mGPConnection	= 0;
	mGPProfile		= 0;
	mGPSignInComplete	= false;

}

//-----------------------------------------------------------------------------

NetworkClass::Status NetworkClass::GetStatus()
{
	if (m_gameSession != NULL)
	{
		if (m_gameSession->IsServer())
		{
			return Hosting;
		}
		else if (m_gameSession->IsJoining() || Network.GetSession()->IsConnecting() || m_gameSession->IsCreatingSession())
		{
			return Joining;
		}
		else if (m_gameSession->IsJoined())
		{
			return Joined;
		}
	}
	return Offline;
}

//-----------------------------------------------------------------------------

NetConnection* NetworkClass::GetServer()
{
	const ConnectionList &connections = GetConnections();
	FOREACH_const (ConnectionList, connections, it)
	{
		NetConnection* con = *it;
		if (con->GetRole() == NetConnection::Role::Server)
		{
			return con;
		}
	}
	return NULL;
}

const ConnectionList& NetworkClass::GetConnections()
{
	return GetSession()->GetConnections();
}

//-----------------------------------------------------------------------------

NetConnection* NetworkClass::FindConnection(const XNADDR& xna)
{
	const ConnectionList &connections = GetConnections();
	FOREACH_const (ConnectionList, connections, it)
	{
		NetConnection* con = *it;
		if (Equals(xna,con->GetAddress()))
		{
			return con;
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

NetConnection* NetworkClass::FindConnection( const gsi_char * nick )
{
	const ConnectionList &connections = GetConnections();
	FOREACH_const(ConnectionList, connections, it)
	{
		NetConnection* con = *it;
		if ( con->GetNickName().compare( std::wstring( (const wchar_t *) nick ) ) == 0 )
		{
			return con;
		}
	}
	return NULL;
}

NetConnection* NetworkClass::FindConnection(in_addr ina)
{
	const ConnectionList &connections = GetConnections();
	FOREACH_const (ConnectionList, connections, it)
	{
		NetConnection* con = *it;
		if( ina.S_un.S_addr == con->GetInAddr().S_un.S_addr )
		{
			return con;
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

NetConnection* NetworkClass::NewConnection( GT2Socket gsSock, GT2Connection gsConn, const gsi_char * nick )
{
	NetConnection * result = NULL;

	if ( nick != NULL )
	{
		NetConnection * con = FindConnection( nick );
		if ( con == NULL )
		{
			con = new NetConnection( gsSock, gsConn, nick );
		}
		else
		{
			ERROR("NewConnection: already exists?\n");
		}

		result = con;
	}

	return result;
}

//-----------------------------------------------------------------------------

NetConnection* NetworkClass::NewConnection(SOCKET tcpSock, SOCKET vdpSock, const XNADDR& xna, const XNKID& kid)
{
	if (tcpSock != INVALID_SOCKET)
	{
		NetConnection* con = FindConnection(xna);
		if (con == NULL)
		{
			NetConnection* con = new NetConnection(tcpSock,vdpSock,xna,kid);
			return con;
		}
		else
		{
			ERROR("NewConnection: already exists?");
			return con;
		}
	}
	return NULL;
}


//-----------------------------------------------------------------------------


/*
const int MachineBits = 32;

void NetworkClass::ResetMachineId()
{
	ASSERT( m_connectionList.size() == 0 );
	m_machineBits = 0;
	Machine = AllocMachineId();
}

MachineId NetworkClass::AllocMachineId()
{
	for (unsigned shift=0; shift<MachineBits; ++shift)
	{
		unsigned bit = 1<<shift;
		if ((m_machineBits & bit) == 0)
		{
			return MachineId::FromInt(shift);
		}
	}
	return MachineId::Invalid;
}

void NetworkClass::FreeMachineId(MachineId id)
{
	if (id != MachineId::Invalid && (id != MachineId::Default))
	{
		unsigned int shift = id.Id;
		if (shift < MachineBits)
		{
			m_machineBits -= m_machineBits & (1<<shift);
		}
		else
		{
			ERROR("MachineId has invalid value?");
		}
	}
}
*/

//-----------------------------------------------------------------------------

void NetworkClass::SendToAll(const BasePacket& packet)
{
	RawPacket data;
	data.Write( &packet, packet.GetMemberList() );
	SendToAll( data );
}

void NetworkClass::SendToAll(const RawPacket& data)
{
	if (!Network.IsServer())
	{
		ERROR("I don't think clients should use this?");
	}

	// Warning: SetMapPacket wants to happen on clients before server?
	// Warning: this needs to happen before local handler or LeaveGamePacket will destroy connections?
	SendToOthers( data );

	// simulate locally
	HandleAnyPacket(data, NULL);
}

//-----------------------------------------------------------------------------

void NetworkClass::SendToServer(const BasePacket& packet)
{
	RawPacket raw;
	packet.Write(raw);
	SendToServer( raw );
}

void NetworkClass::SendToServer(const RawPacket& packet)
{
#ifndef RETAIL_BUILD
	if (Global.ShowPacketsSent)
	{
		const char* name = GetPacketName( packet.GetId() );
		Debug::Print("[%d] SendToServer %s\n", Timing.FrameCounter, name);
	}
#endif

	switch ( GetStatus() )
	{
		case Hosting:
		{
			HandleAnyPacket(packet, NULL);
			break;
		}
		case Joining:
		{
			// Quietly ignore VDP packets before officially joining a game,
			// but complain if we try to send TCP data.
			if(packet.IsTcp())
			{
				ERROR( "Tried to send packet (%s) to server before joining game", GetPacketName(packet.GetId()) );
			}
			break;
		}
		case Joined:
			{
				NetConnection *con = GetServer();
				if( con != NULL )
				{
					con->SendRawPacket(packet);
				}
				else
				{
#if 1
					// If in matchmaking, return to lobby and continue matchmaking
					if( Matchmaking.IsStarted() )
					{
						// Thic call will return us to the lobby if needed
						Matchmaking.Restart();

						// If we're in the middle of a game, show message
						// telling players they lost connection to server.
						// (If we were in the lobby, this won't be shown)
						if( Global.GetActiveMode()->GetClassId() == PlayMode::StaticClassId() )
						{
							DisplayAlertDialog(
								XUSER_INDEX_ANY,
								NULL,
								AlertDialogStyle::OK,
								IDS_ALERT_LOST_CONNECTION_TO_SERVER);
						}
					}
					else // If not in matchmaking, return to title menu
					{
						// Lost connection to the server...
						// Display a dialog telling the players what happened
						if( Xui.IsAlertQueued() == false )
						{
							DisplayAlertDialog(
								XUSER_INDEX_ANY,
								NULL,
								AlertDialogStyle::OK,
								IDS_ALERT_LOST_CONNECTION_TO_SERVER);
						}

						Global.ChangeGameMode( TitleMode::StaticClassId() );
					}
#else
					// If we were to support migration, use this block
					if( GetSession()->IsLive() )
					{
						// TODO: Fix this.
						ERROR( "Server went away... Migrate!" );

						// If in matchmaking, return to lobby and continue matchmaking
						if( Matchmaking.IsStarted() )
						{
							if( Global.GetActiveMode()->GetClassId() == LobbyMode::StaticClassId() )
							{
								GameMode *mode = Global.GetActiveMode();
								mode->End();
								mode->Begin();
								Matchmaking.Restart();
							}
							else
							{
								World.Reset();
								Global.ChangeGameMode( LobbyMode::StaticClassId() );
								Matchmaking.Restart();
							}
						}
					}
					else // If not playing on Live, return to title menu
					{
						Global.ChangeGameMode( TitleMode::StaticClassId() );
					}
#endif
				}
			}
			break;
		default: // should not communicate while waiting for server response
		{
			const char* name = GetPacketName( packet.GetId() );
			ERROR("Attempted to send a packet (%s) to the server without being connected; packet ignored", name);
			break;
		}
	}
}

void NetworkClass::SendToOthers(const BasePacket& packet)
{
	RawPacket raw;
	packet.Write(raw);
	SendToOthers( raw );
}

void NetworkClass::SendToOthers(const RawPacket& raw)
{
	switch ( GetStatus() )
	{
		case Hosting:
			SendToClients(raw,NULL);
			break;
		case Joined:
		{
#ifndef RETAIL_BUILD
			if (Global.ShowPacketsSent)
			{
				const char* name = GetPacketName( raw.GetId() );
				Debug::Print("[%d] SendToOthers %s\n", Timing.FrameCounter, name);
			}
#endif
			NetConnection *con = GetServer();
			if( con != NULL )
			{
				con->SendRawPacket(raw);
			}
			else
			{
				WARNING( "There is no connection to a server" );
			}
			break;
		}
		case Joining:
			// should not communicate while waiting for server response
			ASSERT(false);
			break;
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::SendToClients(const RawPacket& packet, NetConnection* ignore)
{
#ifndef RETAIL_BUILD
	if (Global.ShowPacketsSent)
	{
		const char* name = GetPacketName( packet.GetId() );
		Debug::Print("[%d] SendToClients %s\n", Timing.FrameCounter, name);
	}
#endif

	if (GetStatus() == Hosting)
	{
		const ConnectionList &connections = GetConnections();
		FOREACH_const (ConnectionList, connections, it)
		{
			NetConnection* con = *it;
			if (con != ignore)
			{
				if (!con->IsDead())
				{
					con->SendRawPacket( packet );
				}
			}
		}
	}
	else
	{
		ERROR("Invalid command for clients");
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::FlushSendBuffers()
{
	const ConnectionList& connections = Network.GetConnections();
	FOREACH_const( ConnectionList, connections, it )
	{
		NetConnection* con = *it;
		con->FlushSendBuffers();
	}
}

//-----------------------------------------------------------------------------
// Returns how long to wait between sends in seconds. Affects packet
// compaction. The longer we wait, the less bandwidth we use.
float NetworkClass::GetSendInterval()
{
	float update_interval = (1.0f / 10.0f); // default to 10hz
	if( Network.GetSession()->IsSysLink() )
	{
		return (1.0f / 20.0f);		// go up to 20hz for sys-link games
	}
	return update_interval;
}

//-----------------------------------------------------------------------------

void NetworkClass::VDPSendToServer(const VDPPacket& packet)
{
	switch ( GetStatus() )
	{
		case Hosting:
		{
			Voice.HandleVDPPacket( packet );
			break;
		}
		case Joined:
		{
			NetConnection *con = GetServer();
			if( con != NULL )
			{
				con->VDPSendPacket(packet);
			}
			else
			{
				WARNING( "There is no connection to a server" );
			}
			break;
		}
		default:
			// It is okay for this to happen, we don't send VDP packets to server until we've heard a response
			WARNING( "Trying to send voice data to server while still waiting for server response" );
			break;
	}
}

void NetworkClass::VDPSendToPlayer(Player* player, const VDPPacket& packet)
{
	if (player)
	{
		if (player->IsLocal())
		{
			Voice.HandleVDPPacket( packet );
			return;
		}
		else
		{
			NetConnection* con = FindConnection( player->GetPlayerId() );
			if (con)
			{
				con->VDPSendPacket( packet );
				return;
			}
		}
	}
	ERROR("VDPSendToPlayer failed?");
}

//-----------------------------------------------------------------------------

NetConnection* NetworkClass::FindConnection(PlayerId playerId)
{
	const ConnectionList &connections = GetConnections();
	FOREACH_const (ConnectionList, connections, it)
	{
		NetConnection* con = *it;
		if( !con->IsDead() )
		{
			if (con->IsPlayerLocal( playerId ))
			{
					return con;
			}
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

void NetworkClass::SendToPlayer(Player* player, const RawPacket& packet )
{
	if (player)
	{
		if (player->IsLocal())
		{
			Network.HandleAnyPacket( packet, NULL );
			return;
		}
		else
		{
			NetConnection* con = FindConnection( player->GetPlayerId() );
			if (con)
			{
				con->SendRawPacket( packet );
				return;
			}
		}
	}
	ERROR("SendToPlayer failed?");
}

//-----------------------------------------------------------------------------

void  NetworkClass::SendToPlayer(Player* player, const BasePacket& packet)
{
	if (player)
	{
		if (player->IsLocal())
		{
			Network.HandleAnyPacket( packet, NULL );
			return;
		}
		else
		{
			NetConnection* con = FindConnection( player->GetPlayerId() );
			if (con)
			{
				con->SendPacket( packet );
				return;
			}
		}
	}
	ERROR("SendToPlayer failed?");
}

//-----------------------------------------------------------------------------

// NOTE: sent to new clients in the lobby before game begins
void NetworkClass::SendLobbyInfo(NetConnection& client)
{
	PlayerList plist = PlayerManager.GetPlayerList();
	FOREACH(PlayerList, plist, it)
	{
		Player* player = *it;
		if (!client.IsPlayerLocal( player->GetPlayerId() )) // they already know their player info
		{
			InitPlayerPacket set(player);
			client.SendPacket( set );

			// Todo: is combat info important in lobby?
			// (it might be if we can upgrade and visualize ships)
			CombatFacet* combat = player->GetShip()->GetFacet<CombatFacet>();
			if (combat != NULL)
			{
				// Todo: this sends to all instead of the specific connection?
				UpdateCombatFacetPacket update( combat->GetParent() );
				client.SendPacket(update);
			}
		}
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::SendWorldInfo()
{
	ASSERT( IsServer() );

	// Send the Team owner of all bases
    BuildingList& blist = EntityManager.GetBuildings();
	FOREACH(BuildingList, blist, it)
	{
		BuildingFacet* building = *it;
		BaseEntity* parent = building->GetParent(); 
		if (building->GetShape() == BuildingFacet::ShapeEnum::PirateBase)
		{
			TeamId team = parent->GetTeam();
			SetTeamPacket set( parent->GetId(), team ); 
			SendToClients(set);
		}
		CombatFacet* combat = parent->GetFacet<CombatFacet>();
		if (combat != NULL)
		{
			// clear update flags since we're about to send world to everyone
			// otherwise we resend updates when the game starts
			combat->InitWorld();
		}
	}

	PlayerList plist = PlayerManager.GetPlayerList();
	FOREACH(PlayerList, plist, it)
	{
		Player* player = *it;
		BaseEntity* ship = player->GetShip();
		CombatFacet* combat = ship->GetFacet<CombatFacet>();
		if (combat != NULL)
		{
			// clear update flags since we're about to send world to everyone
			// otherwise we resend updates when the game starts
			combat->InitWorld();
		}
	}

	const ConnectionList &connections = GetConnections();
	FOREACH_const (ConnectionList, connections, it)
	{
		NetConnection* con = *it;
		SendWorldInfo( *con );
	}
}

//-----------------------------------------------------------------------------

// sent to all clients after lobby when game starts
void NetworkClass::SendWorldInfo(NetConnection& client)
{
	PlayerList plist = PlayerManager.GetPlayerList();
	FOREACH(PlayerList, plist, it)
	{
		Player* player = *it;
		BaseEntity* ship = player->GetShip();
		RelocatePlayerPacket set(player, ship->GetHexPosition());
		client.SendPacket(set);

		CombatFacet* combat = ship->GetFacet<CombatFacet>();
		if (combat != NULL)
		{
			// clear all flags since we're sending to all
			combat->InitWorld();

			UpdateCombatFacetPacket packet( ship );
			client.SendPacket( packet );
		}

		// Todo: should InitPlayerPacket include this info?
		UpdatePlayerPacket packet(player);
		client.SendPacket( packet );
	}

	// Send cargo once per team (shared by players)
	TeamList teamList = Team::GetActiveTeams();
	FOREACH(TeamList, teamList, it)
	{
		TeamId team = *it;
		Cargo* cargo = Team::GetCargo( team );
		if (cargo != NULL)
		{
			UpdateCargoPacket packet(
				team,
				cargo->GetCount(ResourceType::Gold),
				cargo->GetCount(ResourceType::Wood),
				cargo->GetCount(ResourceType::Rum)
				);
			client.SendPacket( packet );
		}
	}

	BuildingList blist = EntityManager.GetBuildings();
	for (unsigned i=0; i<blist.size(); ++i)
	{
		BuildingFacet* bldg = blist[i];
		if (bldg != NULL)
		{
			// Todo: InitBuildingPacket that contains all info?
			byte bits = bldg->GetWorkerBits();
			Point hexPos = bldg->GetParent()->GetHexPosition();
			HexDirectionList dirList;
			dirList.FromBits( bldg->GetWorkerBits() );
			UpdateWorkersPacket packet(hexPos, dirList);
			client.SendPacket( packet );

			SetBuildingUpgradeLevelPacket upgradePacket(bldg, bldg->GetUpgradeLevel());
			client.SendPacket( upgradePacket );

			BaseEntity* entity = bldg->GetParent();
			CombatFacet* combat = entity->GetFacet<CombatFacet>();
			if (combat != NULL)
			{
				UpdateCombatFacetPacket packet( entity );
				client.SendPacket( packet );
			}
		}
	}
/* TODO?

	BaseEntity[] elist = Global.Map.GetEntities();
	foreach (BaseEntity entity in elist)
	{
		if (entity is Crate)
		{
			// Todo: does the client need the actual type... if the server handles pickup?
			ResourceType res = ResourceType.Gold;
			SpawnCratePacket spawn = new SpawnCratePacket(entity.Id, entity.Position, res, 1);
			client.SendPacket(spawn);
		}
		else if (entity is Frigate)
		{
			SpawnEntityPacket spawn = new SpawnEntityPacket(entity.Id, entity.Position, SpawnEntityPacket.SpawnType.Frigate);
			client.SendPacket(spawn);
			UpdateCombatFacetPacket health = new UpdateCombatFacetPacket(entity);
			client.SendPacket(health);
		}
		else
		{
			// ignore ResourceEntity etc?
		}
	}
*/
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle( const HeartbeatPacket &packet, NetConnection* source )
{
	source->Handle( packet );
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const JoinRequestPacket& packet, NetConnection* source)
{
	ASSERT(source != NULL);
	JoinDenyReason deny_reason = JoinDenyReason::None;

	if( deny_reason == JoinDenyReason::None )
	{
#ifdef RETAIL_BUILD
		// Deny join request if they're playing a different version than us
		if( packet.GetVersion() != GetVersionId() )
		{
			deny_reason = JoinDenyReason::WrongVersion;
		}
#endif
	}

	if( deny_reason == JoinDenyReason::None )
	{
		// Deny join request if we're in play mode
		if(Global.GetActiveMode()->GetClassId() == PlayMode::StaticClassId())
		{
			deny_reason = JoinDenyReason::GameStarted;
		}
	}

	int num_new_players = 0;
	if( deny_reason == JoinDenyReason::None )
	{
		// Deny join request if everyone is already in the game
		for( int i = 0; i < XUSER_MAX_COUNT; i++ )
		{
			if( packet.m_xuid[i] != INVALID_XUID )
			{
				if (PlayerManager.FindPlayer(packet.m_xuid[i]) == NULL)
				{
					num_new_players++;
				}
			}
		}
		if( num_new_players == 0 )
		{
			deny_reason = JoinDenyReason::AlreadyJoined;
		}
	}

	if( deny_reason == JoinDenyReason::None )
	{
		// Deny join request if there isn't enough room for the new players
		int player_cap = PlayerManager.MaxPlayers;
		if( Matchmaking.IsStarted() )
		{
			player_cap = Matchmaking.GetNumPlayersToHost();
		}
		if( PlayerManager.NumPlayers() + num_new_players > player_cap )
		{
			deny_reason = JoinDenyReason::LobbyFull;
		}
	}

	// There's a chance the client that sent this join request is no longer
	// accessible.  If the connection is no longer good, sending a packet
	// will make the source invalid.  We want this to know if this will
	// happen before creating a player, so we try to send a benign no-op
	// message to the client to catch this case before player creation
	source->SendMessage(NetMessage::NoOp);
	if( !source->IsValid() )
	{
		deny_reason = JoinDenyReason::NoConnection;
	}

	if( deny_reason == JoinDenyReason::None )
	{
		for( int i = 0; i < XUSER_MAX_COUNT; i++ )
		{
			if( (packet.m_xuid[i] != INVALID_XUID) && (PlayerManager.FindPlayer(packet.m_xuid[i]) == NULL) )
			{
				num_new_players++;
			}
		}

		PlayerList new_players = PlayerManager.NewPlayers(packet);
		if( new_players.empty() )
		{
			ERROR( "Why were no new players created?" );
			deny_reason = JoinDenyReason::Unknown;
		}
		else
		{
			FOREACH( PlayerList, new_players, it )
			{
				Player *player = *it;

				source->AddPlayer( player->GetPlayerId() );

				// Acknowledge request approved and player has been created
				DEBUG_SEND("JoinGame");
				JoinGamePacket join( player );
				source->SendPacket( join );

				DEBUG_SEND("GameSettings");
				Player* host = PlayerManager.FindPlayer( Game.GetLobbyOwner() );
				ASSERT(host != NULL);
				TitleProfileSettings* title = host->GetProfileSettings();
//			ASSERT(title != NULL);
				const ProfileSettings& profile = title->GetProfileSettings();
				MapId map = MapManager.CurrentMap();
				GameSettingsPacket set( map, Game.Settings);
				// Todo: more settings?
				source->SendPacket( set );

				// sends new player to existing clients
				InitPlayerPacket init(player);
				RawPacket raw;
				raw.Write( &init, init.GetMemberList() );
				SendToClients(raw, source);
			}
			// send old player list to new client
			SendLobbyInfo( *source );
		}
	}

	// See if the join request was denied for any reason
	if( deny_reason != JoinDenyReason::None )
	{
		DEBUG_SEND("JoinDeny");
		JoinDenyPacket deny_reply( packet.GetJoinRequestType(), deny_reason );
		source->SendPacket( deny_reply );
		source->FlushSendBuffers();
		if (source->GetPlayers().empty())
		{
			source->SetDead();
		}
	}
}

//

void NetworkClass::Handle( const class CDKeyChallengePacket & packet, NetConnection * source )
{
	source->Handle( packet );
}

//

void NetworkClass::Handle( const class CDKeyResponsePacket & packet, NetConnection * source )
{
	source->Handle( packet );
}

//

void NetworkClass::Handle( const class CDKeyReauthChallengePacket & packet, NetConnection * source )
{
	source->Handle( packet );
}

//

void NetworkClass::Handle( const class CDKeyReauthResponsePacket & packet, NetConnection * source )
{
	source->Handle( packet );
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const RequestSessionModifyPacket& packet, NetConnection* source)
{
	// TODO: Can we make sure we're giving info on the session requested for?
	XSESSION_LOCAL_DETAILS *details = GetSession()->GetDetails();
	if( details != NULL )
	{
		SessionModifyPacket response( details->sessionInfo.sessionID,
									  details->dwFlags,
									  details->dwMaxPublicSlots,
									  details->dwMaxPrivateSlots ); 
		source->SendPacket( response );
	}
	else
	{
		WARNING( "Couldn't find session info" );
	}

	PlayerList players = source->GetPlayers();
	FOREACH( PlayerList, players, it )
	{
		Player *player = *it;
		Matchmaking.RemotePlayerReady( player );
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const ArbitrationRegisterResultPacket &packet, NetConnection* source)
{
	if( Matchmaking.GetStatus() == MatchmakingStatus::HostWaitForArbitrationResponse )
	{
		PlayerList players = source->GetPlayers();
		FOREACH( PlayerList, players, it )
		{
			Player *player = *it;
			Matchmaking.PlayerArbitrationResult( player, packet.m_success );
		}
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::DisconnectAll()
{
// Todo: why are we disconnecting?
// Todo: transfer party leader to another member?

	ERROR( "This function hasn't been used in a while.  Make sure it does what you want" );

//	if (m_status == Joined)
//	{
//		m_status = Offline;
//
//		FOREACH(ConnectionList, m_connectionList, it)
//		{
//			NetConnection* con = *it;
//			con->Shutdown();
//		}
//		m_connectionList.clear();
//
//#if 0 // Todo?
//		PlayerManager.FlushRemotePlayers();
//#endif
//
//		// release all MachineId's allocated
//		//ResetMachineId();
//	}
//	else
//	{
//		ASSERT(false, "not playing a network game?");
//	}
}

//-----------------------------------------------------------------------------
NetSession* NetworkClass::GetSession()
{
	if (m_gameSession == NULL)
	{
		m_gameSession = new NetSession();
	}
	return m_gameSession;
}

NetSession* NetworkClass::GetPartySession()
{
	return m_partySession;
}

void NetworkClass::DestroySession()
{
	GetSession()->RequestDestroySession();
	m_sequence = 0;

	// Destroy all connections immediately
	const ConnectionList &connections = GetConnections();
	FOREACH_const (ConnectionList, connections, it)
	{
		NetConnection* con = *it;
		con->Destroy();
	}
}

//-----------------------------------------------------------------------------

const XNADDR& NetworkClass::GetXna()
{
/*
	DWORD status = XNET_GET_XNADDR_PENDING;
	while (status == XNET_GET_XNADDR_PENDING)
	{
		status = XNetGetTitleXnAddr(&m_xna);
	}
	ASSERT(status != XNET_GET_XNADDR_NONE);
*/
	return m_xna;
}

//

void NetworkClass::Initialize()
{
	//GetXna();

	SignIn.Initialize();

	WSADATA wsaData;

	WORD version = (2<<8) | 2;
	int err = WSAStartup( version, &wsaData );
	if ( err != 0 )
	{
		char msgText[256];
		sprintf( msgText, "WSAStartup() failed, err = %d\n", err );
		ASSERT_MESSAGE( 0, msgText );
	}

	char hostName[80];
	if ( gethostname( hostName, sizeof( hostName ) ) != SOCKET_ERROR )
	{
		hostent * phe = gethostbyname( hostName );
		if ( phe != NULL )
		{
			in_addr localAddr;
			localAddr.s_addr = 0;

		// if there are multiple net adapters, i.e. multiple non-loopback IP addresses, we should
		// probably let the player choose which one to use.

			for ( int i = 0; phe->h_addr_list[i] != 0; i++ )
			{
				in_addr addr;
				memcpy( &addr, phe->h_addr_list[i], sizeof( addr ) );

				char * localAddress = inet_ntoa( addr );
				if ( strcmp( localAddress, "127.0.0.1" ) != 0 )
				{
					localAddr = addr;
					break;
				}
			}
			
			if ( localAddr.s_addr == 0 )
			{
			// ERROR, no valid network connections available
			}
			else
			{
				m_xna.ipAddress = localAddr.s_addr;
				m_xna.port		= gGameTCPPort;
			}			
		}
	}

	int dummy = 1;
}

//

void NetworkClass::Shutdown( void )
{
	if ( mGPConnection )
	{
		gpDisconnect( &mGPConnection );
		mGPConnection = NULL;
		mGPProfile = NULL;
	}

	if ( m_gameSession )
	{
		m_gameSession->RequestDestroySession();
		m_gameSession->Update();
		delete m_gameSession;
		m_gameSession = NULL;
	}
}

//-----------------------------------------------------------------------------

bool NetworkClass::IsServer()
{
	if (m_gameSession != NULL)
	{
		return m_gameSession->IsServer();
	}
	return true;
}

//-----------------------------------------------------------------------------
// Keep the old session around, but stop treating it like the main game session
// This is done when transitioning from a Private match to an Official match
void NetworkClass::DemoteGameSessionToParty()
{
	ASSERT( (m_partySession == NULL) && (m_gameSession != NULL) );
	m_partySession = m_gameSession;
	m_gameSession = NULL;
}

//-----------------------------------------------------------------------------

NatTypeEnum::Enum NetworkClass::GetNatType()
{
//	return (NatType)XOnlineGetNatType();
	return NatTypeEnum::Enum::Open;
}

//-----------------------------------------------------------------------------

bool m_destroySession = false;

void NetworkClass::Update()
{
	if ( mGPError == GP_FORCED_DISCONNECT )
	{
		DisplayAlertDialog(
			XUSER_INDEX_ANY,
			NULL,
			AlertDialogStyle::OK,
			IDS_GAMESPY_FORCED_SIGNOUT);

		mGPError		= GP_GENERAL;
		mGPProfile		= 0;
		mGPConnection	= NULL;

		// Changing back to title mode will clean up session
		if ( Global.GetActiveMode()->GetClassId() == TitleMode::StaticClassId() )
		{
		// TODO: navigate back to title menu?	
		}
		else
		{
			Global.ChangeGameMode( TitleMode::StaticClassId() );
		}
	}

	if ( mGPConnection )
	{
		gpProcess( &mGPConnection );
	}

	// Todo: initialize and only call when sign-in changes?
	GetXna();

	SignIn.Update(); // Todo: request update event?

	if (m_destroySession)
	{
		DestroySession();
		m_destroySession = false;
	}
	GetSession()->Update();
	Voice.Update();
}

void NetworkClass::PostUpdate()
{
	// Send all player updates as one block to reduce overhead
	// regular interval so UDP packet loss does not degrade experience
	static float m_nextTime = 0;
	if (IsServer() && (Game.GetStatus() == Game.Playing))
	{
		float time = Global.GetTime();
		if (time >= m_nextTime)
		{
			// MapEditorMode gets in here, safely ignore.
			if ( Global.GetActiveMode()->GetClassId() == PlayMode::StaticClassId() )
			{
				PlayMode *play_mode = static_cast<PlayMode*>(Global.GetActiveMode());
				if (play_mode->IsGameStarted())
				{
					Router.UpdateAllPlayers();
					m_nextTime = time + GetPlayerUpdateInterval();
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::HandleGSVoicePacket( const RawPacket & packet, NetConnection * source )
{
	Voice.HandleGSVoicePacket( packet );
}

//

void NetworkClass::HandleVDPPacket(const VDPPacket& packet, NetConnection* source)
{
	ASSERT_MESSAGE( NULL, "no VDP packets!" );
/*
	ASSERT_MESSAGE( source != NULL, "HandleVDPPacket called with a NULL source connection" );

	// First, extract all game packets out and handle them normally
	const BYTE *game_data = packet.GetGameData();
	int game_data_size = packet.GetGameDataSize();
	int index = 0;
	while( index < game_data_size )
	{
		// First byte of game packet is always the NetMessage::Id
		NetMessage::Id msg = (NetMessage::Id)game_data[index];
		int psize = GetPacketSize(msg);		// packet size includes 1 byte header
		if( psize <= (game_data_size - index) )
		{
			RawPacket packet;
			packet.WriteBlock( game_data + index, psize );
			HandleAnyPacket( packet, source );
		}
		else
		{
			ERROR( "Mismatch in VDP game data packet id and packet size" );
			break;
		}
		index += psize;
	}
	ASSERT_MESSAGE( index == game_data_size, "Error encountered while extracting game data from VDP packet" );

	// Then, pass packet on to voice class to deal with voice data
	Voice.HandleVDPPacket( packet );
*/
}

//-----------------------------------------------------------------------------

void NetworkClass::HandleAnyPacket(const RawPacket& packet, NetConnection* source)
{
	switch ( GetStatus() )
	{
	case Hosting:
		HandleServerPacket( packet, source );
		break;

	case Joined:
		HandleClientPacket( packet, source );
		break;
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const UpdateWorkersPacket& packet, NetConnection* source)
{
    Point pos = packet.m_entityXY;
	BuildingFacet* bldg = EntityManager.FindBuilding(pos); // Todo: EntityId?
	if (bldg != NULL)
	{
		bldg->HandlePacket( packet );
		return;
	}
	ERROR("UpdateWorkerPacket failed?");
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const SetTeamPacket& packet, NetConnection* source)
{
	BaseEntity* entity = EntityManager.FindEntity(packet.m_entityId);
    if (entity != NULL)
	{
		CombatFacet* combat = entity->GetFacet<CombatFacet>();
		ASSERT(combat != NULL);
		if (combat != NULL)
		{
			TeamId team = packet.m_teamId;
			combat->SetTeam( team );
		}
	}
}

//-----------------------------------------------------------------------------

#include "Facets\PathFindFacet.h"

void NetworkClass::Handle(const SetWaypointPacket& packet, NetConnection* source)
{
	BaseEntity* entity = EntityManager.FindEntity( packet.m_entityId );
	if (entity != NULL)
	{
		PathFindFacet* path_facet = entity->GetFacet<PathFindFacet>();
		if (path_facet != NULL)
		{
			path_facet->HandlePacket( packet );
		}
		else
		{
			ERROR("SetWaypoint: no path facet?");
		}
	}
	else
	{
		ERROR("SetWaypoint: entity not found?");
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const SetMovementPacket& packet, NetConnection* source)
{
	BaseEntity* entity = EntityManager.FindEntity( packet.m_entityId );
	if (entity != NULL)
	{
		PathFindFacet* path_facet = entity->GetFacet<PathFindFacet>();
		if (path_facet != NULL)
		{
			path_facet->HandlePacket( packet );
		}
		else
		{
			ERROR("SetMovement: no path facet?");
		}
	}
	else
	{
		ERROR("SetMovement: entity not found?");
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const UnresolvedAttackPacket& packet, NetConnection* source)
{
	BaseEntity* entity = EntityManager.FindEntityById( packet.m_attacker );
	if (entity != NULL)
	{
		CombatFacet *combat = entity->GetFacet<CombatFacet>();
		if( combat != NULL )
		{
			combat->HandlePacket(packet);
		}
	}
}

void NetworkClass::Handle(const DamagePacket& packet, NetConnection* source)
{
	BaseEntity* entity = EntityManager.FindEntityById( packet.m_attacker );
	if (entity != NULL)
	{
		CombatFacet *combat = entity->GetFacet<CombatFacet>();
		if( combat != NULL )
		{
			combat->HandlePacket(packet);
		}
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const UpdateCombatFacetPacket& packet, NetConnection* source)
{
	BaseEntity* entity = EntityManager.FindEntity(packet.m_entityId);
	ASSERT(entity != NULL);
    if (entity != NULL)
	{
		CombatFacet* combat = entity->GetFacet<CombatFacet>();
		ASSERT(combat != NULL);
		if (combat != NULL)
		{
			combat->HandlePacket(packet);
		}
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const UpdateCargoPacket& packet, NetConnection* source)
{
	Team::HandlePacket( packet );
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const RemoveEntityPacket& packet, NetConnection* source)
{
	BaseEntity* entity = EntityManager.FindEntity(packet.m_entityId);
	if (entity != NULL)
	{
		BuildingFacet* bldg = entity->GetFacet<BuildingFacet>();
		if (bldg != NULL)
		{
			// make sure it gets removed from target lists
			entity->SetDead();
			// un-hide land tile after village is destroyed
			World.Map.SetDirty();
		}
		EntityManager.Delete( entity );
	}
	else
	{
		ERROR("RemoveEntity failed?");
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const class InitPlayerPacket& packet, NetConnection* source)
{
	Player* player = PlayerManager.FindPlayer( packet.m_playerId );
	if (player == NULL)
	{
		Player* player = PlayerManager.NewRemotePlayer( packet );
		Network.GetSession()->PlayerJoin( player );

		// Fixup AI (non-standard) gamertags
		player->Handle( packet.m_characterId );

		// Todo: can a player even start with a card? left-over from join-in-progress?

#if 0 // Todo?
		if (packet.m_waypoint.x != 255) // valid?
		{
			// Simulate locally
			//SetWaypointPacket work = new SetWaypointPacket();
			//work.m_entityId = player.Id;
			//work.m_pointX = packet.m_waypointX;
			//work.m_pointY = packet.m_waypointY;
			//player.HandlePacket(work);
		}
#endif
	}
	else
	{
		// This happens when split screen players join a network game.
		WARNING("player already exists?");
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const UpdateEntityPacket& packet, NetConnection* source)
{
	BaseEntity* ship = EntityManager.FindEntity( packet.m_entityId );
	if (ship != NULL)
	{
		ship->HandlePacket(packet);
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const RelocatePlayerPacket& packet, NetConnection* source)
{
	Player* player = PlayerManager.FindPlayer( packet.m_playerId );
	if (player != NULL)
	{
		player->HandlePacket( packet );
	}
}

void NetworkClass::Handle(const TeleportPacket& packet, NetConnection* source)
{
	BaseEntity* entity = EntityManager.FindEntity( packet.m_entityId );
	if (entity != NULL)
	{
		Point dest = packet.m_position;
		PlayerFacet* pf = entity->GetFacet<PlayerFacet>();
		if (pf != NULL)
		{
			// player needs special handling to update camera etc.
			pf->GetPlayer()->JumpTo( dest );
		}
		else // normal entity
		{
			MovementFacet* mover = entity->GetFacet<MovementFacet>();
			if (mover != NULL)
			{
				// frigates need to interrupt path find
				mover->JumpTo( dest );
			}
			else // crates etc.
			{
				entity->SetHexPosition( dest );
			}
		}
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const UpdatePlayerPacket& packet, NetConnection* source)
{
	Player* player = PlayerManager.FindPlayer( packet.m_playerId );
	if (player)
	{
		player->HandlePacket(packet);
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const ShoppingResponsePacket& packet, NetConnection* source)
{
	Player* player = PlayerManager.FindPlayer( packet.m_shopperId );
	if (player != NULL)
	{
		player->HandlePacket(packet);
	}
	else
	{
		ERROR("ShoppingResponse: unknown player?");
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const SetBuildingUpgradeLevelPacket& packet, NetConnection* source)
{
	BaseEntity* ent = EntityManager.FindBuildingById( packet.m_entityId );
	if (ent != NULL)
	{
		BuildingFacet* building = ent->GetFacet<BuildingFacet>();
		if (building != NULL)
		{
			building->HandlePacket(packet);
		}
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const UseCardPacket& packet, NetConnection* source)
{
	Player* player = PlayerManager.FindPlayer( packet.m_playerId );
	if (player)
	{
		player->HandlePacket(packet);
	}
	else
	{
		ERROR("UseCard: unknown player?");
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const UpdateStatsPacket& packet, NetConnection* source)
{
	Player* player = PlayerManager.FindPlayer( packet.m_playerId );
	if (player)
	{
		player->Stats.HandlePacket( packet );
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const GameOverPacket& packet, NetConnection* source)
{
	Game.HandlePacket( packet );
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const RequestLeaveGamePacket &packet, NetConnection *source)
{
	//There has been a request to remove someone from the game, only the server
	//can decide if this is a valid request.
	if(Network.IsServer())
	{
		//if thet player is valid, we send LeaveGame to everyone letting them know that
		//this particular player should be removed locally.
		Player* player = PlayerManager.FindPlayer( packet.m_playerId );
		if( player )
		{
			Router.LeaveGame( packet.m_playerId );
		}
	}
	else
	{
		ERROR("Nobody else should recieve RequestLeaveGamePackets.");
	}
}

//-----------------------------------------------------------------------------D

void NetworkClass::Handle(const LeaveGamePacket& packet, NetConnection* source)
{
	Player* player = PlayerManager.FindPlayer( packet.m_playerId );
	if( player )
	{
		//if we are the server we have the extra responsibility to close connections
		//here, we check if the player is a human, if so, remove that player from the
		//connection's list.  If that connection is empty, then close it.
		if( Network.IsServer() )
		{
			if( player->IsHuman() )
			{
				if( player->IsLocal() )
				{
					Network.GetSession()->PlayerLeave( player );
				}
				else
				{
					NetConnection *con = Network.FindConnection( packet.m_playerId );
					if( con )
					{
						if(con->RemovePlayer( packet.m_playerId ))
						{
							if( con->NumPlayers() == 0 )
							{
								con->SendMessage(NetMessage::Disconnect);
							}
						}
						else
						{
							ERROR("Handle LeaveGamePacket: Failed to remove player from connection.");
						}
					}
				}
			}
		}
		else
		{
			Network.GetSession()->PlayerLeave( player );
		}

		//everyone should remove the player from their PlayerList.
		player->SetQuit();
		//PlayerManager.RemovePlayer(player);
	}
	
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const SetInvisiblePacket& packet, NetConnection* source)
{
	Player* player = PlayerManager.FindPlayer( packet.m_playerId );
	if( player )
	{
		player->HandlePacket( packet );
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const SessionModifyPacket& packet, NetConnection* source)
{
	Network.GetSession()->HandlePacket( packet );
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const JoinNewSessionPacket& packet, NetConnection* source)
{
	ERROR( "Server started a new session and told us to join it, but that isn't implemented yet" );
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const MuteListPacket& packet, NetConnection *source )
{
	if( IsServer() )
	{
		PlayerList players;
		if( source == NULL )
		{
			// Received packet from ourselves, update local players...
			players = PlayerManager.GetLocalPlayers();
		}
		else
		{
			// Update mute lists of players on the connection that sent this
			players = source->GetPlayers();
		}

		FOREACH( PlayerList, players, it )
		{
			Player *player = *it;
			player->SetMuteGrid( packet.GetMuteGrid() );
		}

		MuteGrid combined;
		players = PlayerManager.GetPlayerList();
		FOREACH( PlayerList, players, it )
		{
			Player *player = *it;
			MuteGrid mute = player->GetMuteGrid();
			unsigned __int64 player_flags = mute.GetMuteFlags();
			unsigned __int64 combined_flags = combined.GetMuteFlags();
			combined_flags = combined_flags | player_flags;
			combined.SetMuteFlags( combined_flags );
		}

		MuteListPacket mute_packet( combined );

		// simulate locally...
		Voice.Handle(combined);

		// Send to clients
		Network.SendToClients( mute_packet );
	}
	else
	{
		Voice.Handle(packet);
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const CargoStolenPacket& packet, NetConnection* source)
{
	Signal::CargoStolen signal(packet.m_team, packet.m_resourceType, packet.m_count);
	XuiHud::Signal(signal);
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const VisualFxPacket& packet, NetConnection* source)
{
	// Todo: should this packet have an EntityId if it's required for playback?
	Point pos = (Point)packet.m_point;
	// some effects are for static resource tiles
	BaseEntity *entity = World.Map.GetEntity( pos );
	if (entity == NULL)
	{
		// other effects are for dynamic entities (ie. bombs)
		EntityVector elist;
		EntityManager.FindEntities(pos, elist);
		if (!elist.empty())
		{
			entity = elist[0];
			if (elist.size() != 1)
			{
				// Todo: this can happen if you place a bomb on a frigate!
				// we don't have any effects that care right now...
				WARNING("VisualFx created from ambiguous entity?");
			}
		}
	}
	if( entity != NULL )
	{
		entity->HandlePacket(packet);
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const RepairFxPacket& packet, NetConnection* source)
{
	BaseEntity* repair = EntityManager.FindEntity( packet.m_repairId );
	if (repair != NULL)
	{
		RepairYardFacet* yard = repair->GetFacet<RepairYardFacet>();
		if (yard != NULL)
		{
			yard->Handle( packet );
		}
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const UpdateCapturePacket &packet)
{
	BaseEntity* entity = EntityManager.FindEntity(packet.m_entityId);
	if (entity != NULL)
	{
		BuildingFacet* bldg = entity->GetFacet<BuildingFacet>();
		if (bldg != NULL)
		{
			bldg->HandlePacket( packet );
		}
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const ResourceProductionPacket &packet, NetConnection *source )
{
	Team::HandlePacket( packet );
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle( const class AwardAchievementPacket & packet )
{
	Player * player = PlayerManager.FindPlayer( packet.m_playerId );
	if( player && player->IsLocal() && player->IsHuman() )
	{
		player->AwardAchievement( static_cast<Achievement>( packet.m_Achievement.ToByte() ) );
	}
}

//-----------------------------------------------------------------------------

#include "UI\HudEvent.h"

extern EventSourceType<HudMessage&> HudMessages;

void NetworkClass::Handle(const HudMessagePacket& packet)
{
	HudMessage msg;
	msg.m_icon = (HudMessage::IconEnum)packet.m_icon.ToByte();
	msg.m_teamId = packet.m_teamId;
	msg.m_idsYou = packet.m_idsYou;
	msg.m_idsPlayer = packet.m_idsPlayer;
	msg.m_entity1 = packet.m_entity1;
	msg.m_entity2 = packet.m_entity2;

	HudMessages.Send( msg );
}

//-----------------------------------------------------------------------------

// Note: values near top/bottom of range are closer despite their mathematical difference 
// return  0 if values are equal
// return -1 if value1 < value2 (with wrap-around)
// return +1 if value1 > value2 (with wrap-around)
// Range = 0 .. 2^(bits) - 1
int CompareWrapAround(int value1, int value2, int bits)
{
	if (value1 != value2)
	{
		ASSERT(bits > 0 && bits < 32);
		unsigned mask = (1 << bits) - 1;
		unsigned a = value1 & mask;
		unsigned b = value2 & mask;
		unsigned half = (1<<(bits-1));
		unsigned low = (value2 - half) & mask;
		bool older = false;
		if (low < b)
		{
			older = (a > low) && (a < b);
		}
		else // wrap-around
		{
			older = (a > low) || (a < b);
		}
		return older ? -1 : +1; // less or greater
	}
	return 0; // equal
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle( const AllPlayerPacket& packet )
{
	// Compare wrap-around sequence index
	int seq = (int)packet.m_sequence;
	int cmp = CompareWrapAround(seq, m_sequence, 8);
	if (cmp < 0)
	{
		return; // ignore older (out-of-order) packet
	}
	m_sequence = seq;

	for (int i=0; i<AllPlayerPacket::MaxPlayers; ++i)
	{
		ShipData ship;
		const NetShipData& data = packet.m_player[i];
		if (data.IsValid())
		{
			// Unpack the bits.
			data.GetShipData( ship );

			PlayerId pid = PlayerId::FromInt(i);
			Player* player = PlayerManager.FindPlayer( pid );
			if (player != NULL)
			{
				BaseEntity* entity = player->GetShip();
				PathFindFacet* path_facet = entity->GetFacet<PathFindFacet>();
				if (path_facet != NULL)
				{
					path_facet->HandlePacket( ship );
				}
				CombatFacet* combat = entity->GetFacet<CombatFacet>();
				if (combat != NULL)
				{
					SetHealthPacket repack(entity->GetId(), ship.m_health);
					combat->HandlePacket( repack );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::HandleEnterPlayModeMessage()
{
	Game.SetStatus( GameClass::Starting );
	if( !Network.IsServer() ||
	   (Matchmaking.GetStatus() == MatchmakingStatus::HostingGame) ||
	   (Matchmaking.GetStatus() == MatchmakingStatus::JoinSucceeded) )
	{
		// If we're not a matchmaking host set map and init players
		// (host should have done this elsewhere)
		if( (Matchmaking.GetStatus() != MatchmakingStatus::HostingGame) )
		{
			// map should already be set?
			bool ok = MapManager.IsLoaded( Game.Settings.Map );
			ASSERT_MESSAGE( ok, "Bug 915 - Why are we getting this?  It looks like Game.Settings.Map isn't loaded." );

			PlayerList plist;
			PlayerManager.GetPlayerList( plist );

			// Bring all players into the game
			for (unsigned i=0; i<plist.size(); ++i)
			{
				Player* player = plist[i];
				player->Activate();
				//player->JoinMap();
			}
		}
	}



	PlayMode *play_mode = static_cast<PlayMode*>(Global.FindGameMode( PlayMode::StaticClassId() ));
	play_mode->PreInitialize();

	Global.ChangeGameMode( PlayMode::StaticClassId() );

	if( Network.IsServer() )
	{
		Network.GetSession()->StopListen();

		PlayerList plist = PlayerManager.GetPlayerList();

		// Bring all players into the game
		for (unsigned i=0; i<plist.size(); ++i)
		{
			Player* player = plist[i];
			player->Activate();
			// choose pirate base and send out initial position
			player->JoinMap();
		}

		// give all teams starting cargo
		Game.InitializeTeamCargo();

		// Team cargo is set in Activate()
		// send cargo list to all clients
		Network.SendWorldInfo();
	}
}

void NetworkClass::HandleBeginGameplayMessage()
{
	GameMode *mode = Global.GetActiveMode();
	if( mode->GetClassId() == PlayMode::StaticClassId() )
	{
		PlayMode *play_mode = static_cast<PlayMode*>(mode);
		play_mode->HandleGameStartMessage();
	}
	else
	{
		ERROR( "Received NetMessage::BeginGameplay when not in Play Mode" );
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::Handle(const class SetFullLobbyMemberPacket& packet, NetConnection *source)
{
	Player *player = PlayerManager.FindPlayer( packet.m_playerId );
	if( player != NULL )
	{
		player->HandlePacket( packet );
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::HandleClientPacket(const RawPacket& raw, NetConnection* source)
{
	// Early out if our connection to the sender of this packet is dead
	if( (source != NULL) && (source->IsDead() || (source->IsValid() == false)) )
	{
		return;
	}

	NetMessage::Id msg = raw.GetId();

#ifndef RETAIL_BUILD
	if (Global.ShowPacketsReceived)
	{
		const char* name = GetPacketName( msg );
		Debug::Print("[%d] HandleClientPacket %s\n", Timing.FrameCounter, name);
	}
#endif

	switch (msg)
	{
	case NetMessage::NoOp:
		// Do Nothing
		break;

	case NetMessage::AllPlayer:
		Handle( AllPlayerPacket(raw) );
		break;

	case NetMessage::SetInvisible:
		Handle( SetInvisiblePacket(raw), source );
		break;

	case NetMessage::SessionModify:
		Handle( SessionModifyPacket(raw), source );
		break;

	case NetMessage::StartArbitration:
		Matchmaking.Handle( StartArbitrationPacket(raw) );
		break;


	case NetMessage::JoinNewSession:
		Handle( JoinNewSessionPacket(raw), source );
		break;

	case NetMessage::EnterPlayMode:
		HandleEnterPlayModeMessage();
		break;

	case NetMessage::JoinGame:
		{
			JoinGamePacket packet(raw);
			BYTE controller = packet.m_userIndex;

			if( Game.GetStatus() != Game.Lobby )
			{
				// If searching for a game, we aren't in the lobby yet
				Global.ChangeGameMode( LobbyMode::StaticClassId() );
			}

			// Make sure the server and the client both agree on whether or not
			// they're in matchmaking
			MatchType server_match_type = (MatchType)packet.m_matchmakingMatchType.ToByte();
			if (server_match_type == MatchType::None)
			{
// BB - we get here if we're joining a Friends-only game via matchmaking search, which seems reasonable?
//
//				ASSERT_MESSAGE(Matchmaking.IsStarted() == false, "Trying to join a non-matchmaking game when we're in matchmaking.");
			}
			else
			{
				if (Matchmaking.IsStarted() == false)
				{
					bool ranked_match = false;
					Matchmaking.Start( controller, server_match_type, ranked_match );
				}
			}

			TeamId team = packet.m_teamId;
			EntityId entity = packet.m_entityId;
			Player* newPlayer = PlayerManager.NewPlayer(controller, packet.m_playerId, entity, team);

			// Make sure the lobby owner is a valid player
			Player* owner = PlayerManager.FindPlayer( Game.GetLobbyOwner() );
			if (owner == NULL)
			{
				Game.SetLobbyOwner( packet.m_playerId );
			}

			if( source->GetTask() == NetConnection::Task::Joining )
			{
				source->SetTask( NetConnection::Task::Joined );

				// PCI - used to call Update() which could process new packets
				// now just calling UpdateMode() which is a little better
				// not sure if anything still requires Session to be fully Joined?

				// Give the session object an extra update to push it into Joined status
				GetSession()->UpdateMode();
				ASSERT( GetSession()->IsJoined() );
			}
			else
			{
				ASSERT_MESSAGE( source->GetTask() == NetConnection::Task::Joined, "Received a join game packet in a strange state.  Not sure if this is okay or not." );
			}

			Player *player = PlayerManager.FindPlayer( packet.m_playerId );
			if( player != NULL )
			{
				Network.GetSession()->PlayerJoin( player );
			}
		}
		break;

	case NetMessage::JoinDeny:
		{
			JoinDenyPacket packet(raw);

			// If there are any players when we receive a Join Deny, that means
			// some local players are still in the game and we shouldn't sever
			// connections to the server.
			if( (PlayerManager.NumPlayers() == 0) ||
				(packet.GetJoinRequestType() == JoinRequestType::DisconnectIfFail) )
			{
				JoinDenyReason deny_reason = packet.GetJoinDenyReason();
				switch( deny_reason )
				{
					// Default behavior for a join failure is to disconnect
					default:
						source->SetDead();

						// If processing an invite, pass on the deny reason
						if( Invite.IsStarted() )
						{
							Invite.SetJoinDenyReason( deny_reason );
						}
						break;

					// If there is no reason for the join deny or if we were
					// denied because we're already joined, do nothing
					case JoinDenyReason::None:
					case JoinDenyReason::AlreadyJoined:
						break;
				}
			}
		}
		break;

	case NetMessage::LeaveGame:
		Handle( LeaveGamePacket(raw), source );
		break;

	case NetMessage::ReturnToLobby:
		Global.ChangeGameMode( LobbyMode::StaticClassId() );
		break;

	case NetMessage::TeamChange:
		{
			TeamChangePacket packet(raw);
			Player* player = PlayerManager.FindPlayer( packet.m_playerId );
			if (player != NULL)
			{
				if ((player->GetTeam() != packet.m_teamId) && packet.m_teamId.m_value.IsValid())
				{
					player->HandlePacket( packet );
				}
				else
				{
					// TODO: Play audio cue that team change failed?
					WARNING( "Team change failed" );
				}
			}
		}
		break;
	
	case NetMessage::MuteListChange:
		Handle( MuteListPacket(raw), source );
		break;

	case NetMessage::VoiceDeviceChange:
	{
		VoiceDeviceChangePacket packet(raw);
		Player *player= PlayerManager.FindPlayer(packet.m_playerId);
		
		if (player!=NULL)
		{
			player->HandlePacket(packet);
		}
		break;
	}
	
	case NetMessage::PlayerBooted:
	{
		PlayerBootedPacket packet(raw);
		Player *player= PlayerManager.FindPlayer(packet.m_playerId);
		
		if (player!=NULL)
		{
			player->HandlePacket(packet);
		}
		break;
	}

	case NetMessage::SetTeam:
		Handle( SetTeamPacket(raw), source);
		break;

	case NetMessage::InitPlayer:
		Handle( InitPlayerPacket(raw), source );
		break;

	case NetMessage::SetHealth:
		//Handle( SetHealtPacket(raw), source );
		{
			SetHealthPacket packet(raw);
			BaseEntity* entity = EntityManager.FindEntity(packet.m_entityId);
			if (entity != NULL)
			{
				CombatFacet* combat = entity->GetFacet<CombatFacet>();
				ASSERT(combat != NULL);
				if (combat != NULL)
				{
					combat->HandlePacket( packet );
				}
			}
		}
		break;

	case NetMessage::UpdateCombatFacet:
		Handle( UpdateCombatFacetPacket(raw), source );
		break;

	case NetMessage::UpdateWorkers:
		Handle( UpdateWorkersPacket(raw), source );
		break;

	case NetMessage::UpdateCargo:
		Handle( UpdateCargoPacket(raw), source );
		break;

	case NetMessage::RelocatePlayer:
		Handle(RelocatePlayerPacket(raw), source);
		break;

	case NetMessage::Teleport:
		Handle(TeleportPacket(raw), source);
		break;

	case NetMessage::SetMap:
		Game.HandlePacket( SetMapPacket(raw) );
		break;
	case NetMessage::SendMap:
		MapManager.HandlePacket( SendMapPacket(raw) );
		break;

	case NetMessage::GameSettings:
		{
			GameSettingsPacket packet(raw);
			Game.Settings.HandlePacket(packet);
			MapId mapId = packet.m_mapFile;
			// if map does not exist locally, request it from server.
			SetMapPacket set( mapId );
			Game.HandlePacket( set );
		}
		break;

	case NetMessage::SetWaypoint:
		Handle( SetWaypointPacket(raw), source);
		break;

	case NetMessage::SetMovement:
		// Todo: disconnect frigates? (players now use AllPlayerPacket)
		Handle( SetMovementPacket(raw), source );
		break;

	case NetMessage::UnresolvedAttack:
		Handle( UnresolvedAttackPacket(raw), source);
		break;

	case NetMessage::Damage:
		Handle( DamagePacket(raw), source);
		break;

	case NetMessage::RemoveEntity:
		Handle( RemoveEntityPacket(raw), source );
		break;

	case NetMessage::SoundCue:
		Audio.Instance.HandlePacket( SoundCuePacket(raw) );
		break;

	case NetMessage::UpdateEntity:
        Handle( UpdateEntityPacket(raw), source );
		break;

	case NetMessage::SetBuildingUpgradeLevel:
        Handle( SetBuildingUpgradeLevelPacket(raw), source );
		break;

	case NetMessage::ShoppingResponse:
		Handle( ShoppingResponsePacket(raw), source );
		break;

	case NetMessage::PickupCargo:
		{
			PickupCargoPacket packet(raw);
			Player* player = PlayerManager.FindPlayer(packet.m_playerId);
			if (player != NULL)
			{
				player->HandlePacket(packet);
			}
		}
		break;

	case NetMessage::CargoStolen:
		Handle( CargoStolenPacket(raw), source );
		break;

	case NetMessage::VisualFx:
		Handle( VisualFxPacket(raw), source );
		break;

	case NetMessage::RepairFx:
		Handle( RepairFxPacket(raw), source );
		break;

	case NetMessage::UpdateCapture:
		Handle( UpdateCapturePacket(raw) );
		break;

	case NetMessage::UpdatePlayer:
		Handle( UpdatePlayerPacket(raw), source );
		break;

	case NetMessage::UseCard:
		Handle( UseCardPacket(raw), source );
		break;

	case NetMessage::UpdateStats:
		Handle( UpdateStatsPacket(raw), source );
		break;

	case NetMessage::GameOver:
		Handle( GameOverPacket(raw), source );
		break;

	case NetMessage::SpawnVillage:
		SpawnManager.HandlePacket( SpawnVillagePacket(raw) );
		break;

	case NetMessage::SpawnCrate:
		SpawnManager.HandlePacket( SpawnCratePacket(raw) );
		break;

	case NetMessage::SpawnEntity:
		SpawnManager.HandlePacket( SpawnEntityPacket(raw) );
		break;
	
	case NetMessage::HeartbeatAck:
		Network.GetSession()->HandlePacket( HeartbeatAckPacket(raw), source );
		break;

	case NetMessage::MigrateSession:
		Network.GetSession()->HandlePacket( MigrateSessionPacket(raw) );
		break;

	case NetMessage::DesignateSuccessor:
		Network.GetSession()->HandlePacket( DesignateSuccessorPacket(raw) );
		break;

	case NetMessage::QosRequest:
		Network.GetSession()->HandlePacket( QosRequestPacket(raw) );
		break;

	case NetMessage::Disconnect:
		{
			ERROR("PCI wants to know how this DISCONNECT message happens?");

			NetConnection* con = Network.GetServer();
			if (con != NULL)
			{
				con->Destroy();
				con->SetDead();
			}
			// PISAAC do not immediately destroy the Session or the
			// connection pointers will be deleted while still in use.
			m_destroySession = true;
			//Network.DestroySession();

			// We only get here when intentionally disconnecting, so there's
			// no need to display a dialog explaining why we're going back
			// to the title menu.
			Global.ChangeGameMode( TitleMode::StaticClassId() );
		}
		break;
	case NetMessage::ResourceProduction:
		{
			Handle( ResourceProductionPacket( raw ), source );
		}
		break;

	case NetMessage::AwardAchievement:
		Handle( AwardAchievementPacket( raw ) );
		break;

	case NetMessage::HudMessage:
		Handle( HudMessagePacket( raw ) );
		break;

	case NetMessage::GSVoice:
		HandleGSVoicePacket( raw, source );
		break;

	case NetMessage::Chat:
		HandleChatPacket( raw, source );
		break;
	case NetMessage::BeginGameplay:
		HandleBeginGameplayMessage();
		break;

	case NetMessage::SetFullLobbyMember:
		Handle(SetFullLobbyMemberPacket(raw), source);
		break;

	case NetMessage::CDKeyChallenge:
		Handle( CDKeyChallengePacket( raw ), source );
		break;

	case NetMessage::CDKeyReauthChallenge:
		Handle( CDKeyReauthChallengePacket( raw ), source );
		break;

	default:
		ERROR("NetMessage %s(#%d) not supported on client?", GetPacketName(msg), (int)msg);
		break;
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::HandleServerPacket(const RawPacket& raw, NetConnection* source)
{
	NetMessage::Id msg = raw.GetId();

	if (Game.GetStatus() == GameClass::Lobby)
	{
		HandleLobbyPacket( raw, source );
		return;
	}

#ifndef RETAIL_BUILD
	if (Global.ShowPacketsReceived)
	{
		const char* name = GetPacketName( msg );
		Debug::Print("[%d] HandleServerPacket %s\n", Timing.FrameCounter, name);
	}
#endif

	switch (msg)
	{
		case NetMessage::Heartbeat:
			Handle( HeartbeatPacket(raw), source );
			break;

		case NetMessage::NoOp:
			// do nothing
			break;

		case NetMessage::SetInvisible:
			Handle( SetInvisiblePacket(raw), source );
			break;

		case NetMessage::SpawnVillage:
			SpawnManager.HandlePacket( SpawnVillagePacket(raw) );
			break;

		case NetMessage::SpawnCrate:
			SpawnManager.HandlePacket( SpawnCratePacket(raw) );
			break;

		case NetMessage::SpawnEntity:
			SpawnManager.HandlePacket( SpawnEntityPacket(raw) );
			break;

		case NetMessage::UpdatePlayer:
			Handle( UpdatePlayerPacket(raw), source );
			break;

		case NetMessage::UnresolvedAttack:
			Handle( UnresolvedAttackPacket(raw), source);
			break;

		case NetMessage::Damage:
			Handle( DamagePacket(raw), source);
			break;

		case NetMessage::SoundCue:
			Audio.Instance.HandlePacket( SoundCuePacket(raw) );
			break;

		case NetMessage::SetBuildingUpgradeLevel:
			Handle( SetBuildingUpgradeLevelPacket(raw), source);
			break;

		case NetMessage::UpdateWorkers: // aka SetWorkers
			Handle( UpdateWorkersPacket(raw), source );
			break;

		case NetMessage::UpdateEntity:
			Handle( UpdateEntityPacket(raw), source );
			break;

		case NetMessage::RemoveEntity:
			Handle( RemoveEntityPacket(raw), source );
			break;

		case NetMessage::SetTeam:
		{
			SetTeamPacket packet(raw);
			Handle( packet, source ); // received from 1 client
			// server forwards to other clients
			SendToClients( packet, source );
			break;
		}

		case NetMessage::SetWaypoint:
		{
			SetWaypointPacket packet(raw);
			Handle(packet, source);
			// server forwards to all clients
			SendToClients( packet, NULL ); // don't ignore source because path is not set locally?
			break;
		}

		case NetMessage::SetMovement:
			Handle(SetMovementPacket(raw), source);
			break;

		case NetMessage::UpdateCargo:
			Handle( UpdateCargoPacket(raw), source);
			break;

		case NetMessage::RelocatePlayer:
			Handle(RelocatePlayerPacket(raw), source);
			break;

		case NetMessage::Teleport:
			Handle(TeleportPacket(raw), source);
			break;

		case NetMessage::CargoStolen:
			Handle( CargoStolenPacket(raw), source );
			break;

		case NetMessage::VisualFx:
			Handle( VisualFxPacket(raw), source );
			break;

		case NetMessage::RepairFx:
			Handle( RepairFxPacket(raw), source );
			break;

		case NetMessage::UpdateCapture:
			Handle( UpdateCapturePacket(raw) );
			break;

		case NetMessage::RequestShopPurchase:
			{
				RequestShopPurchasePacket packet(raw);
				Player* player = PlayerManager.FindPlayer( packet.m_shopperId );
				if (player != NULL)
				{
					player->HandlePacket(packet);
				}
				else
				{
					ERROR("RequestShopPurchase: player not found?");
				}
			}
			break;

		case NetMessage::ShoppingResponse:
			Handle( ShoppingResponsePacket(raw), source );
			break;

		case NetMessage::RequestUseCard:
			{
				RequestUseCardPacket packet(raw);
				Player* player = PlayerManager.FindPlayer( packet.m_playerId );
				if (player != NULL)
				{
					player->HandlePacket(packet);
				}
				else
				{
					ERROR("RequestUseCard: unknown player?");
				}
			}
			break;

		case NetMessage::UseCard:
			Handle( UseCardPacket(raw), source );
			break;

		case NetMessage::UpdateStats:
			Handle( UpdateStatsPacket(raw), source );
			break;

		case NetMessage::MuteListChange:
			Handle( MuteListPacket(raw), source );
			break;

		case NetMessage::VoiceDeviceChange:
		{
			VoiceDeviceChangePacket packet(raw);
			Player *player= PlayerManager.FindPlayer(packet.m_playerId);
			
			if (player!=NULL)
			{
				player->HandlePacket(packet);
			}
			break;
		}

		case NetMessage::GameOver:
			if (source == NULL)
			{
				Handle( GameOverPacket(raw), source );
			}
			else
			{
				ERROR("Client trying to end the game?");
			}
			break;

		case NetMessage::LeaveGame:
			Handle( LeaveGamePacket(raw), source);
			break;

		case NetMessage::RequestLeaveGame:
			Handle( RequestLeaveGamePacket(raw), source);
			break;

		case NetMessage::QosResults:
			Network.GetSession()->HandlePacket( QosResultsPacket(raw) );
			break;
		case NetMessage::ResourceProduction:
			Handle( ResourceProductionPacket(raw), source );
			break;

		case NetMessage::AwardAchievement:
			Handle( AwardAchievementPacket( raw ) );
			break;

		case NetMessage::HudMessage:
			Handle( HudMessagePacket( raw ) );
			break;

		case NetMessage::GSVoice:
			HandleGSVoicePacket( raw, source );
			break;

		case NetMessage::Chat:
			HandleChatPacket( raw, source );
			break;

		case NetMessage::EnterPlayMode:
			HandleEnterPlayModeMessage();
			break;

		case NetMessage::PlayModeEntered:
			{
				GameMode *mode = Global.GetActiveMode();
				if( mode->GetClassId() == PlayMode::StaticClassId() )
				{
					PlayMode *play_mode = static_cast<PlayMode*>(mode);
					PlayerList players = source->GetPlayers();
					FOREACH( PlayerList, players, it)
					{
						Player *player = *it;
						play_mode->SetPlayerReady( player );
					}
				}
				else
				{
					ERROR( "Server received NetMessage::PlayModeEntered when not in Play Mode" );
				}
			}
			break;
		case NetMessage::BeginGameplay:
			HandleBeginGameplayMessage();
			break;

		case NetMessage::TeamChange:
			// We can receive team change packets on the server when we
			// have moved out of the lobby and into play mode but the
			// clients have old team change requests pending.
			// The server will simply ignore these packets.
			WARNING("Received Team Change packet on the server.");
			break;

		case NetMessage::JoinRequest:
			// Server must handle join requests but does so by rejecting them
			Handle(JoinRequestPacket(raw), source);
			break;

		case NetMessage::ArbitrationRegisterResult:
			// Server must handle these to avoid error messages caused by
			// network delay.
			Handle(ArbitrationRegisterResultPacket(raw), source);
			break;

		case NetMessage::CDKeyResponse:
			Handle( CDKeyResponsePacket( raw ), source );
			break;

		case NetMessage::CDKeyReauthResponse:
			Handle( CDKeyReauthResponsePacket( raw ), source );
			break;

		default:
			ERROR("NetMessage %s(#%d) not supported on server?", GetPacketName(msg), (int)msg);
			break;
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::HandleLobbyPacket(const RawPacket& raw, NetConnection* source)
{
	NetMessage::Id msg = raw.GetId();

#ifndef RETAIL_BUILD
	if (Global.ShowPacketsReceived)
	{
		const char* name = GetPacketName( msg );
		Debug::Print("[%d] HandleLobbyPacket %s\n", Timing.FrameCounter, name);
	}
#endif

	switch (msg)
	{
	case NetMessage::Heartbeat:
		Handle( HeartbeatPacket(raw), source );
		break;
	case NetMessage::NoOp:
		// Do nothing
		break;

	case NetMessage::JoinRequest:
		Handle(JoinRequestPacket(raw), source);
		break;

	case NetMessage::RequestSessionModify:
		Handle(RequestSessionModifyPacket(raw), source);
		break;

	case NetMessage::ArbitrationRegisterResult:
		Handle(ArbitrationRegisterResultPacket(raw), source);
		break;

	case NetMessage::TeamChange:
		{
			TeamChangePacket packet(raw);
			Player* player = PlayerManager.FindPlayer( packet.m_playerId );
			if (player != NULL)
			{
				// Matchmaking has restrictions about which teams players can join
				if (Matchmaking.IsStarted())
				{
					if (!player->IsFullLobbyMember())
					{
						// Players that aren't full lobby members get assigned to the neutral team
						packet.m_teamId = TeamId::Neutral;
					}
					else
					{
						// Fully lobby memembers can switch to whatever team they want
						if (packet.m_teamId.m_value.IsValid())
						{
							// Check if the requested team is full
							if (Matchmaking.IsTeamFull( packet.m_teamId ))
							{
								// abort team change if it's full
								packet.m_teamId = player->GetTeam();
							}
						}
						else	// invalid team id tells us to use forward flag
						{
							int old_team = player->GetTeam().Id;
							int delta = (packet.m_searchForward ? +1 : -1);
							for (int i = 1; i < TeamId::MaxNumTeams; i++)
							{
								int value = (old_team + (i * delta) + TeamId::MaxNumTeams) % TeamId::MaxNumTeams;
								TeamId new_team = TeamId::FromInt(value);
								if (new_team != TeamId::Neutral && !Matchmaking.IsTeamFull(new_team))
								{
									packet.m_teamId = new_team;
									break;
								}
							}

							// If packet's team id is invalid or neutral, we're not allowed to change teams
							if (!packet.m_teamId.m_value.IsValid() || (packet.m_teamId == TeamId::Neutral))
							{
								packet.m_teamId = player->GetTeam();
							}
						}
					}
				}
				else if (!packet.m_teamId.m_value.IsValid())
				{
					// invalid team id means use forward flag...
					int new_id = player->GetTeam().Id + (packet.m_searchForward ? +1 : -1);
					if (new_id < 0)
					{
						new_id = TeamId::NeutralValue - 1;
					}
					else if (new_id >= TeamId::NeutralValue)
					{
						new_id = 0;
					}
					packet.m_teamId = TeamId::FromInt(new_id);
				}
				player->HandlePacket( packet );
				// client sent request directly to server
				// must pass it on to all clients (including source)
				SendToClients( packet, NULL );
			}
		}
		break;
	
	case NetMessage::MuteListChange:
		Handle( MuteListPacket(raw), source );
		break;

	case NetMessage::VoiceDeviceChange:
	{
		VoiceDeviceChangePacket packet(raw);
		Player *player= PlayerManager.FindPlayer(packet.m_playerId);
		
		if (player!=NULL)
		{
			player->HandlePacket(packet);
		}
		break;
	}
	
	case NetMessage::PlayerBooted:
	{
		PlayerBootedPacket packet(raw);
		Player *player= PlayerManager.FindPlayer(packet.m_playerId);
		
		if (player!=NULL)
		{
			player->HandlePacket(packet);
		}
		break;
	}

	case NetMessage::LeaveGame:
		Handle( LeaveGamePacket(raw), source );
		break;

	case NetMessage::SetMap:
		Game.HandlePacket( SetMapPacket(raw) );
		break;

	case NetMessage::RequestMap:
		{
			RequestMapPacket packet(raw);
			const MapInfo* info = MapManager.Find( packet.m_mapId );
			if (info != NULL)
			{
				SendMapPacket reply_packet( info->GetId(), info->GetMapFile() );
				if (reply_packet.IsValid())
				{
					source->SendPacket( reply_packet );
				}
				else
				{
					// Todo: how to handle invalid map?
				}
			}
			else
			{
				ERROR("client requested unknown map?");
			}
		}
		break;

	case NetMessage::RequestLeaveGame:
		Handle( RequestLeaveGamePacket(raw), source );
		break;

	case NetMessage::EnterPlayMode:
		HandleEnterPlayModeMessage();
		break;

// These are needed to load the map?

	case NetMessage::UpdateWorkers:
		Handle( UpdateWorkersPacket(raw), source);
		break;

	case NetMessage::SetBuildingUpgradeLevel:
        Handle( SetBuildingUpgradeLevelPacket(raw), source );
		break;

	case NetMessage::QosResults:
		Network.GetSession()->HandlePacket( QosResultsPacket(raw) );
		break;

	case NetMessage::SoundCue:
		Audio.Instance.HandlePacket( SoundCuePacket(raw) );
		break;

	case NetMessage::SetWaypoint:
		// nop...
		// It's okay for the lobby to get this message even though it doesn't
		// do anything with it.  This is because after the server sends the
		// message to return to the lobby and before the clients receive it,
		// they are still in the game and can legitimately send waypoint packets.
		break;

	case NetMessage::SetFullLobbyMember:
		Handle(SetFullLobbyMemberPacket(raw), source);
		break;

	case NetMessage::GSVoice:
		HandleGSVoicePacket( raw, source );
		break;

	case NetMessage::Chat:
		HandleChatPacket( raw, source );
		break;

	case NetMessage::CDKeyResponse:
		Handle( CDKeyResponsePacket(raw), source );
		break;

	case NetMessage::CDKeyReauthResponse:
		Handle( CDKeyReauthResponsePacket(raw), source );
		break;

	default:
		ERROR("NetMessage %s(#%d) not supported in lobby?", GetPacketName(msg), (int)msg);
		break;
	}
}

//-----------------------------------------------------------------------------

void NetworkClass::HandleChatPacket( const RawPacket & data, NetConnection * source )
{
	unsigned int offset = 0;
	data.ReadByte( offset );	// msg
	int packetSize;
	data.ReadBlock( (byte *) &packetSize, sizeof( packetSize ), offset );
	int length;
	data.ReadBlock( (byte *) &length, sizeof( length ), offset );

	int textLength = length * sizeof( wchar_t );

	wchar_t textBuffer[1024];
	data.ReadBlock( (byte *) textBuffer, textLength, offset );
	textBuffer[textLength>>1] = 0;
	std::wstring str( textBuffer );

	PlayerList players = source->GetPlayers();
	if ( players.empty() )
	{
		if ( source->GetRole() == NetConnection::Role::Server )
		{
			PlayerList plist = PlayerManager.GetPlayerList();
			for ( int i = 0; i < plist.size(); i++ )
			{
				if ( plist[i]->IsLeader() )
				{
					Chat.ReceiveLine( textBuffer, plist[i] );
					break;
				}
			}
		}
		else
		{
			Chat.ReceiveLine( textBuffer, NULL );
		}
	}
	else
	{
		Chat.ReceiveLine( textBuffer, players[0] );
	}
}

//