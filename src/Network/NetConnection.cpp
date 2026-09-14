#include "stdafx.h"
#include "NetConnection.h"
#include "Packets.h"
#include "Modes\LobbyMode.h"
#include "NetSession.h"
#include <Gamespy/gcdkey/gcdkeyc.h>
#include <Gamespy/gcdkey/gcdkeys.h>

#include <boost/lexical_cast.hpp>
#ifndef RETAIL_BUILD
	extern void DebugNetworkDataReceivedTcp( int );
	extern void DebugNetworkDataSentTcp( int );
#else
	#define DebugNetworkDataReceivedTcp(x)
	#define DebugNetworkDataSentTcp(x)
	#define DebugNetworkDataSentVdp(x)
#endif

void GetUserName(BYTE user, WCHAR* name, int nameSize);

//-----------------------------------------------------------------------------

NetConnection::NetConnection(SOCKET tcpSock, SOCKET vdpSock, const XNADDR& xna, const XNKID& kid)
{
	m_playerPrefix = 0xF0; // Todo?
	m_role = Role::None;
	m_task = Task::None;
	m_tcpSocket = tcpSock;
	m_vdpSocket = vdpSock;
	ZeroMemory( &m_tcpSendAddr, sizeof(m_tcpSendAddr) );
	ZeroMemory( &m_vdpSendAddr, sizeof(m_vdpSendAddr) );
	m_address = xna;
	m_sessionId = kid;
	m_bufferPos = 0;

	m_nextPacketSendTime = 0.0f;

	FunctorSignal<NetConnection> func(this, &NetConnection::OnPlayerEvent);
	PlayerEvents.Request( func );
}

NetConnection::NetConnection( GT2Socket gsSock, GT2Connection gsConn, const gsi_char * nick )
{
	m_playerPrefix = 0xF0; // Todo?
	m_role = Role::None;
	m_task = Task::None;
	m_tcpSocket = INVALID_SOCKET;
	m_vdpSocket = INVALID_SOCKET;

	memset( &m_address, 0, sizeof( m_address ) );
	m_sessionId = NULL;
	m_bufferPos = 0;
	m_nextPacketSendTime = 0.0f;

	FunctorSignal<NetConnection> func(this, &NetConnection::OnPlayerEvent);
	PlayerEvents.Request( func );

	mNickName		= (const wchar_t*) nick;
	mGSSock			= gsSock;
	mGSConnection	= gsConn;

	m_clientAuthenticated = false;
	m_timeSinceChallenged = -1.0f;

	m_timeSinceHeartbeat = 0.0f;
}

NetConnection::~NetConnection()
{
	m_vdpSocket.ReleaseHandle();

	FunctorSignal<NetConnection> func(this, &NetConnection::OnPlayerEvent);
	PlayerEvents.Cancel( func );
	if ( mGSConnection )
	{
	// clear out the user data - ConnectionClosed callback may occur after this destructor
		gt2SetConnectionData( mGSConnection, NULL );

		gt2CloseConnection( mGSConnection );
		mGSConnection = NULL;
	}

	if ( !Network.IsServer() )
	{
	/*
		if ( mGSSock )
		{
			gt2CloseSocket( mGSSock );
			mGSSock = NULL;
		}
	*/
	}
}

//-----------------------------------------------------------------------------

bool NetConnection::HasPinged( const XNADDR &address )
{
	return true;
/*
	ULONGLONG machine_id = 0;
	XNetXnAddrToMachineId( &address, &machine_id );
	QosMap::iterator it = m_qosStats.find( machine_id );
	return it != m_qosStats.end();
*/
}

void NetConnection::SetQosScore( const XNADDR &address, int score )
{
	QosStats stats;
	stats.Score = score;
	stats.Time = Global.GetTime();
/*
	ULONGLONG machine_id = 0;
	XNetXnAddrToMachineId( &address, &machine_id );
	m_qosStats[machine_id] = stats;
*/
}

float NetConnection::GetQosAge( const XNADDR &address )
{
	float seconds_since_qos_ping = 24*60*60;	// unpinged addresses are considered one day old
/*
	ULONGLONG machine_id = 0;
	XNetXnAddrToMachineId( &address, &machine_id );

	QosMap::iterator it = m_qosStats.find( machine_id );
	if( it != m_qosStats.end() )
	{
		seconds_since_qos_ping = Global.GetTime() - it->second.Time;
	}
*/
	return seconds_since_qos_ping;
}

int NetConnection::GetTotalQosScore()
{
	int score = 0;
	FOREACH( QosMap, m_qosStats, it )
	{
		score += it->second.Score;
	}
	return score;
}

//-----------------------------------------------------------------------------

void NetConnection::Destroy()
{
	//m_tcpSocket.Destroy();
	//m_vdpSocket.ReleaseHandle();

	if ( mGSConnection )
	{
		if ( mGSSock )
		{
		// FLUSH?
			gt2Think( mGSSock );
		}
		gt2CloseConnection( mGSConnection );
		mGSConnection = NULL;
	}

// don't close socket if we're the server...other connections are using it
	if ( !Network.IsServer() )
	{
		if ( mGSSock )
		{
			gt2CloseSocket( mGSSock );
			mGSSock = NULL;
		}
	}

	m_role = Role::None;

	SetDead(); // task = Terminate

	if (Network.IsServer())
	{
		for (unsigned i=0; i<m_playerList.size(); ++i)
		{
			PlayerId pid = m_playerList[i];
			Player* player = PlayerManager.FindPlayer( pid );
			if (player != NULL)
			{
				// ToDo: Does this ever happen? Should this be request leave?
				Router.LeaveGame(pid);

				// The call to LeaveGame doesn't end up propagating a leave
				// game message back to this connection because the connection
				// is already dead.  Because of that, this call to PlayerLeave
				// is needed to clean up voice and session registration.
				Network.GetSession()->PlayerLeave( player );
			}
		}
	}
	m_playerList.clear();
}

//-----------------------------------------------------------------------------

void NetConnection::AddPlayer(PlayerId pid)
{
	if (!IsPlayerLocal(pid))
	{
		m_playerList.push_back(pid);
	}
	Player *player = PlayerManager.FindPlayer( pid );
	if( player != NULL )
	{
		Network.GetSession()->PlayerJoin( player );
		player->SetGamerTag( mNickName.c_str() );
	}
}

bool NetConnection::RemovePlayer(PlayerId pid)
{
	std::vector<PlayerId>::iterator it;
	for (it=m_playerList.begin(); it!=m_playerList.end(); ++it)
	{
		if (*it == pid)
		{
			Player *player = PlayerManager.FindPlayer( pid );
			if( player != NULL )
			{
				Network.GetSession()->PlayerLeave( player );
			}
			m_playerList.erase( it );
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------

void NetConnection::OnPlayerEvent(BaseSignal* data)
{
	if (data != NULL)
	{
		BaseSignal& sig = *(BaseSignal*)data;
		if (sig.GetClassId() == PlayerEventSignal::StaticClassId())
		{
			PlayerEventSignal& pev = *(PlayerEventSignal*)data;
			if (pev.IsRemove())
			{
				PlayerId pid = PlayerId::FromInt( (int)data );
				RemovePlayer( pid );
			}
		}
	}
}

//-----------------------------------------------------------------------------

void NetConnection::Update()
{
	if (IsDead())
	{
		return;
	}

	if ( mGSSock )
	{
		gt2Think( mGSSock );
	}

	m_timeSinceHeartbeat += Global.GetDT();
	if ( m_timeSinceHeartbeat > HEARTBEAT_INTERVAL*4 )
	{
		SetDead();
		return;
	}

	Role::Enum self = LocalRole();
	if (self == Role::Client)
	{
		// Make sure NetSession has finished creating the session before trying to join
		if (m_task == Task::Connecting && Network.GetSession()->IsJoining())
		{
			if ( mGSSock )
			{
				Debug::Print("Sent JoinRequestPacket\n");
				m_task = Task::Joining;

				// Send join request for all eligible players
				UserList user_list;
				for( BYTE user = 0; user < XUSER_MAX_COUNT; user++ )
				{
					bool try_join = (GameLobby::Get().GetLobbyOwnerIndex() == user);
					if( try_join == false )
					{
						UserData *user_data = UserManager.GetUser( user );
						bool signed_in = (user_data != NULL) && user_data->IsSignedIn();

							// users must be signed-in and not ghosted to join
							if( signed_in && !user_data->IsHidden() )
						{
							if( Network.GetSession()->IsLive() )
							{
								// If we're on LIVE, only join users that are allowed multiplayer
								ASSERT_MESSAGE( user_data->IsAllowedMultiplayer(), "Trying to join LIVE game with a user signed in that can't play multiplayer.  Should joining be prevented?" );
								try_join = user_data->IsAllowedMultiplayer();
							}
							else
							{
								try_join = true;
							}
						}
					}

					if( try_join )
					{
						user_list.push_back( user );
					}
				}

				if( !user_list.empty() )
				{
					WCHAR tag[32];
					BYTE user = GameLobby::Get().GetLobbyOwnerIndex();
					GetUserName(user, tag, countof(tag));
					XUID xuid = 0;
					XUserGetXUID( user, &xuid );
					JoinRequestPacket packet( user_list, m_sessionId, Network.GetXna(), JoinRequestType::DisconnectIfFail );

				//XXX
			//JoinRequestPacket packet( user, m_sessionId, Network.GetXna(), xuid, tag );

					SendPacket( packet );
				}
			}
		}
		else
		{
			RawPacket packet;
			while (ReceivePacket(packet))
			{
				unsigned index = 0;
				while ((index < packet.GetSize()) && (IsDead() == false))
				{
					const byte *data = packet.GetData() + index;
					NetMessage::Id msg = (NetMessage::Id)(*data);
					int packet_size;
					if ( msg == NetMessage::GSVoice || msg == NetMessage::Chat )
					{
					// actual size of packet is stored right after message.
						packet_size = *( (int *) ( data+1 ) );
					}
					else
					{
						packet_size = GetPacketSize( msg );
					}
					RawPacket __pack;
					__pack.WriteBlock( data, packet_size );
					index += packet_size;
					Network.HandleClientPacket( packet, this );
				}
			}
		}
	}
	else if (self == Role::Server)
	{
		RawPacket packet;
		while (ReceivePacket(packet))
		{
			unsigned index = 0;
			while ((index < packet.GetSize()) && (IsDead() == false))
			{
				const byte *data = packet.GetData() + index;
				NetMessage::Id msg = (NetMessage::Id)(*data);
				int packet_size;
				if ( msg == NetMessage::GSVoice || msg == NetMessage::Chat )
				{
				// actual size of packet is stored right after message.
					packet_size = *( (int *) ( data+1 ) );
				}
				else
				{
					packet_size = GetPacketSize( msg );
				}
				RawPacket __pack;
				__pack.WriteBlock( data, packet_size );
				index += packet_size;
				Network.HandleAnyPacket( packet, this );
			}
		}
	}

	if ( 0 )//m_tcpSocket.IsNull())
	{
		Debug::Print("Socket closed.\n");
		Destroy();
	}
	else
	{
		float now = Global.GetTime();
		if (now > m_nextPacketSendTime)
		{
			m_nextPacketSendTime = now + Network.GetSendInterval();
			FlushSendBuffers();
		}
	}
}

//-----------------------------------------------------------------------------

void NetConnection::Handle( const HeartbeatPacket &packet )
{
	// Send the response
	HeartbeatAckPacket ack( packet.m_heartbeatId );
	SendPacket( ack );

	m_timeSinceHeartbeat = 0.0f;
}

//

//char m_cdKey[] = "XNKE-UTQY-X8C4-5HAN";
extern std::string g_CDKey;

//

void NetConnection::Handle( const class CDKeyChallengePacket & packet )
{
	Debug::Print( "MP client received CD key challenge, responding\n" );
	char response[128];

// goddamn gcd function should take a const char* 
	const char* packetString = (const char* ) packet.m_string;

	const char * cdKey = g_CDKey.c_str();
	if ( !cdKey )
	{
		cdKey = "this_is_an_error";
	}
	gcd_compute_response( (char*)cdKey, const_cast<char*>(packetString), response, CDResponseMethod_NEWAUTH );
	
	CDKeyResponsePacket responsePacket( response );
	SendPacket( responsePacket );
}

//

void NetConnection::Handle( const class CDKeyResponsePacket & packet )
{
	Debug::Print( "MP server received CD key challenge response, sending to validation server\n" );
	const char * packetString = (const char*) packet.m_string;

	int ip = gt2GetRemoteIP( mGSConnection );
	gcd_authenticate_user( 2064, m_clientIndex, ip, m_gcdChallenge.c_str(), packetString, &NetSession::ClientAuthorizeCallback, &NetSession::ClientRefreshAuthorizeCallback, Network.GetSession() );
}

//

void NetConnection::Handle( const class CDKeyReauthChallengePacket & packet )
{
	Debug::Print( "MP client received CD key reauthorization challenge, responding\n" );

	const char * packetString = (const char*) packet.m_string;

	char response[128];
	char hint[9];
	memcpy(hint, packetString, 8); // 8 characters are a hint
	hint[8] = '\0';

	const char * cdkey = g_CDKey.c_str();
	if ( !cdkey )
	{
		cdkey = "this is an error";
	}
	gcd_compute_response( (char*) cdkey, const_cast<char*>(packetString+8), response, CDResponseMethod_REAUTH);
	char responseMessage[128];
	sprintf( responseMessage, "%s%s", hint, response );
	
	CDKeyReauthResponsePacket responsePacket( responseMessage );
	SendPacket( responsePacket );
}

//

void NetConnection::Handle( const class CDKeyReauthResponsePacket & packet )
{
	Debug::Print( "MP server received CD key reauthorization response, sending to validation server\n" );
	const char* packetString = packet.m_string;

	char hintstr[9];

	memcpy(hintstr, packetString, 8); // first 8 characters are the hint
	hintstr[8] = '\0';
	int hint = atoi(hintstr);

	gcd_process_reauth( 2064, m_clientIndex, hint, packetString+8 );
}

//-----------------------------------------------------------------------------

bool NetConnection::ReceivePacket(RawPacket& packet)
{
	if (IsDead() || Global.IsChangingModes())
	{
		return false;
	}

	packet.Clear();

// data is received asynchronously, and stuffed into packet buffer
/*
	int more = sizeof(m_packetBuffer) - m_bufferPos;
	if (more > 0)
	{
		int size = m_tcpSocket.Recv(m_packetBuffer+m_bufferPos,more);
		if (size > 0)
		{
			// pcarter - On Xbox LIVE, XNetXnAddrToInAddr doesn't give us the
			// same address as what's returned by recvfrom.  For tcp that's
			// okay, because it's a connection dependent socket, so it doesn't
			// matter what address we tell it to send to, the data will still
			// get to it's destination.  Vdp, however is connectionless and
			// needs a valid address.  Without knowing exactly why our computed
			// addresses are wrong we can still find the right address to send
			// to by looking at what recvfrom returns as the sender's address.
			// So, the first time we receive tcp data here, we update our tcp
			// and vdp send addresses to be the address the socket layer told
			// us about.
			m_tcpSendAddr.sin_addr = sa.sin_addr;
			m_vdpSendAddr.sin_addr = sa.sin_addr;
			m_bufferPos += size;

			extern void DebugNetworkDataReceived( int );
			DebugNetworkDataReceived( size );
		}
	}
*/
	if (m_bufferPos > 0)
	{
	// TODO: how to handle variable length packets?
		NetMessage::Id msg = (NetMessage::Id)m_packetBuffer[0];
		int psize;
		if ( msg == NetMessage::GSVoice || msg == NetMessage::Chat )
		{
		// actual size of packet is stored right after message.
			psize = *( (int *) ( m_packetBuffer+1 ) );
		}
		else
		{
			psize = GetPacketSize(msg);
		}

		ASSERT_MESSAGE(psize <= sizeof(m_packetBuffer), "packetBuffer is not big enough!");
		if (m_bufferPos >= psize) // packet is fully received
		{
			packet.WriteBlock( m_packetBuffer, psize );

			// shift remaining bytes to front of buffer
			int extra = m_bufferPos - psize;
			if (extra > 0)
			{
				// Note: Can't use memcpy or XMemCpy here because src and dst may overlap.
				memmove(m_packetBuffer, m_packetBuffer+psize, extra);
				m_bufferPos = extra;
			}
			else
			{
				m_bufferPos = 0;
			}
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------

void NetConnection::SendPacket(const BasePacket& packet)
{
#ifndef RETAIL_BUILD
	if (Global.ShowPacketsSent)
	{
		const char* name = GetPacketName( packet.GetId() );
		Debug::Print("[%d] SendPacket %s\n", Timing.FrameCounter, name);
	}
#endif

	RawPacket raw;
	packet.Write(raw);
	SendRawPacket( raw );
}

void NetConnection::SendRawPacket(const RawPacket& packet)
{
	if( packet.IsTcp() )
	{
		if ( mGSConnection )
		{
			gt2Send( mGSConnection, packet.GetData(), packet.GetSize(), GT2True );
			DebugNetworkDataSentTcp( packet.GetSize() );
		}
		else
		{
			Destroy();
		}
/*
		if ( m_tcpSocket.IsValid() )
		{
			m_tcpSocket.SendTo( packet.GetData(), packet.GetSize(), m_tcpSendAddr );
			DebugNetworkDataSentTcp( packet.GetSize() );
		}
		else // disconnected
		{
			Destroy(); // connection will get removed from list
		}
	*/
	}
	else	// packet should be sent over VDP
	{
		//VDPSendPacket(packet);
		gt2Send( mGSConnection, packet.GetData(), packet.GetSize(), GT2False );
	}
}

void NetConnection::SendMessage(NetMessage::Enum msg)
{
	char data[1] = { msg };
	ASSERT( GetPacketSize(msg) == 1 );
	//m_tcpSocket.SendTo( data, sizeof(data), m_tcpSendAddr );
	ASSERT( mGSConnection != 0 );
	if ( IsPacketTcp( msg ) )
	{
		gt2Send( mGSConnection, (GT2Byte *) data, sizeof(data), GT2True );
	}
	else
	{
		gt2Send( mGSConnection, (GT2Byte *) data, sizeof(data), GT2False );
	}
	DebugNetworkDataSentTcp( sizeof(data) );
}

void NetConnection::VDPSendPacket(const RawPacket& packet)
{
	VDPPacket vdp(packet.GetData(), packet.GetSize(), NULL, 0);
	VDPSendPacket( vdp );
}

//-----------------------------------------------------------------------------

void NetConnection::FlushTcpBuffer()
{
	if (m_tcpSendBuffer.Size() > 0)
	{
		int sent = m_tcpSocket.SendTo( m_tcpSendBuffer.Buffer(), m_tcpSendBuffer.Size(), m_tcpSendAddr );
		DebugNetworkDataSentTcp( sent );
		m_tcpSendBuffer.Clear();
	}
}

void NetConnection::FlushVdpBuffer()
{
	if ((m_vdpGameSendBuffer.Size() + m_vdpVoiceSendBuffer.Size()) > 0)
	{
		VDPPacket combined_packet(m_vdpGameSendBuffer.Buffer(), m_vdpGameSendBuffer.Size(), m_vdpVoiceSendBuffer.Buffer(), m_vdpVoiceSendBuffer.Size());
		int sent = m_vdpSocket.SendTo(combined_packet.GetRawData(), combined_packet.GetRawDataSize(), m_vdpSendAddr);
		DebugNetworkDataSentVdp( sent );
		m_vdpGameSendBuffer.Clear();
		m_vdpVoiceSendBuffer.Clear();
	}
}

//-----------------------------------------------------------------------------

#ifndef RETAIL_BUILD
static int s_vdpDropPercent = 0;
#endif

void NetConnection::VDPSendPacket(const VDPPacket& packet)
{
	#ifndef RETAIL_BUILD
	if( s_vdpDropPercent > Global.Random.Next(100) )
	{
		return;
	}
	#endif

	ASSERT( m_vdpSocket.IsValid() );

	int game_size = packet.GetGameDataSize();
	int voice_size = packet.GetVoiceDataSize();

	// Send buffer right now if next packet won't fit
	if ( !m_vdpGameSendBuffer.HasSpace(game_size) ||
		 !m_vdpVoiceSendBuffer.HasSpace(voice_size))
	{
		FlushVdpBuffer();
	}

	// Send packet immediately if it won't fit in send buffer
	if (game_size > m_vdpGameSendBuffer.FreeSpace() ||
		voice_size > m_vdpVoiceSendBuffer.FreeSpace())
	{
		int sent = m_vdpSocket.SendTo( packet.GetRawData(), packet.GetRawDataSize(), m_vdpSendAddr );
		DebugNetworkDataSentVdp( packet.GetRawDataSize() );
	}
	else // Copy packet data into buffers to be sent once per frame
	{
#ifndef RETAIL_BUILD
		if (m_vdpGameSendBuffer.Size() + m_vdpVoiceSendBuffer.Size() > 0)
		{
			if (game_size > 0)
			{
				Debug::Print("Compacting vdp packet [%s]\n", GetPacketName((NetMessage::Id)(*packet.GetGameData())));
			}
			if (voice_size > 0)
			{
				Debug::Print("Compacting vdp packet voice data\n");
			}
		}
#endif

		m_vdpGameSendBuffer.Add( packet.GetGameData(), game_size );

		m_vdpVoiceSendBuffer.Add( packet.GetVoiceData(), voice_size );
	}
}

//

void NetConnection::GSReceive( GT2Byte * message, int len, GT2Bool reliable )
{
	if ( len > 0 )
	{
	/*
		int bytesConsumed = 0;
		if ( len > 2 ) 
		{
			if ( message[0] == 'c' && message[1] == ':' )
			{
			// CD Key challenge
				char response[128];
				gcd_compute_response( m_cdKey, (char*) message+2, response, CDResponseMethod_NEWAUTH );

				char responseMessage[256];
				sprintf( responseMessage, "r:%s", response );
				gt2Send( this->mGSConnection, (const GT2Byte*) responseMessage, strlen(responseMessage), GT2True );
				bytesConsumed = 2 + 10;
			}
			else if ( message[0] == 'r' && message[1] == ':' )
			{
			// challenge response, or reauth request...
				if ( Network.IsServer() )
				{
				// challenge response
				// XXX 2064
					int ip = gt2GetRemoteIP(mGSConnection);
					gcd_authenticate_user( 11377, m_clientIndex, ip, m_gcdChallenge.c_str(), (const char*) message+2, &NetSession::ClientAuthorizeCallback, &NetSession::ClientRefreshAuthorizeCallback, Network.GetSession() );				

					bytesConsumed = strlen((char*)message);
				}
				else
				{
				// reauth
					char response[128];
					char hint[9];
					memcpy(hint, message+2, 8); // 8 characters are a hint
					hint[8] = '\0';

					gcd_compute_response( m_cdKey, (char*) message+10, response, CDResponseMethod_REAUTH);
					char responseMessage[256];
					sprintf( responseMessage, "p:%s%s", hint, response );
					gt2Send( mGSConnection, (GT2Byte*) responseMessage, strlen(responseMessage), GT2True );
					bytesConsumed = strlen((char*)message);
				}
			}
		}

		len -= bytesConsumed;
		message += bytesConsumed;
*/
		int more = sizeof(m_packetBuffer) - m_bufferPos;
		if (more > 0)
		{
			if ( more >= len )
			{
				memcpy( m_packetBuffer + m_bufferPos, message, len );
				m_bufferPos += len;

				if ( m_bufferPos < 0 )
				{
					int dummy = 1;
				}
			}
			else
			{
				ERROR( "out of room in packet buffer" );
			}

			//DebugNetworkDataReceivedTcp( len );
		}
		else
		{
			ERROR( "out of room in packet buffer" );
		}
	}
}

//

//-----------------------------------------------------------------------------
#ifndef RETAIL_BUILD
#include "Util\DebugChannel.h"

void VdpDropPercent( int argc, char* argv[] )
{
	if (!Network.IsServer())
	{
		DebugChannel.Printf( "ERROR: Server only command." );
		return;
	}

	if( argc == 2 )
	{
		s_vdpDropPercent = atoi(argv[1]);
		s_vdpDropPercent = Math::Clamp( s_vdpDropPercent, 0, 100 );
		DebugChannel.Printf( "Packet loss = %d%%", s_vdpDropPercent );
	}
	else
	{
		DebugChannel.Printf( "Bad syntax:  Write something like (VdpDropPercent 40)" );
	}
}

void VDrop_shortcut( int argc, char* argv[] ) { VdpDropPercent(argc,argv); }
CONSOLE("vdrop",VDrop_shortcut,"Shortcut for VdpDropPercent");

CONSOLE("VdpDropPercent",VdpDropPercent,"What percent of VDP packets will we neglect to send (0..100)");
#endif
