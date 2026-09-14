#pragma once

#include "NetSocket.h"
#include "NetMessage.h"
#include "Player\PlayerManager.h"
#include "BasePacket.h"

// Todo: certain port numbers on Xbox are optimized?
// Note: Port 1000 has no extra overhead per packet
//       Ports 1001 - 1255 have 2 bytes of overhead
//       All other ports 1 - 65535 have 4 bytes of overhead
#define PORT_TCP_GAME	1000
#define PORT_VDP_VOICE	1000		// VDP socket can use the same port as TCP and save 2 bytes too.
#define PORT_UDP_GAME	1001
#define PORT_UDP_LOGIN	1002

extern void DebugNetworkDataSentTcp( int packetSize );
extern void DebugNetworkDataSentVdp( int packetSize );

//-----------------------------------------------------------------------------

inline bool Equals(const XNADDR& a, const XNADDR& b)
{
	return memcmp(&a,&b,sizeof(a)) == 0;
}

//-----------------------------------------------------------------------------

template <int BufferSize> struct NetBuffer
{
private:

	int m_size;
	byte m_buffer[ BufferSize ];

public:

	NetBuffer()
	{
		m_size = 0;
	}

	const byte* Buffer() const
	{
		return m_buffer;
	}
	int Size() const
	{
		return (int)m_size;
	}

	void Clear()
	{
		m_size = 0;
	}

	int FreeSpace() const
	{
		return BufferSize - m_size;
	}

	bool HasSpace( int more ) const
	{
		ASSERT(more >= 0);
		return more <= FreeSpace();
	}

	void Add(const void* data, int data_size)
	{
		ASSERT(data_size >= 0);
		if (data_size > 0)
		{
			ASSERT(data != NULL);
			if (data_size <= FreeSpace())
			{
				XMemCpy(m_buffer + m_size, data, data_size);
				m_size += data_size;
			}
			else
			{
				ERROR("NetBuffer overflow! (%d + %d)", m_size, data_size);
			}
		}
	}
};

//-----------------------------------------------------------------------------
// A connection is between two remote machines.
// There can be multiple players (split-screen) at a single machine.
//-----------------------------------------------------------------------------

struct QosStats
{
	int Score;
	float Time;
};
// maps from machine id to QosStats
typedef std::map<ULONGLONG,QosStats> QosMap;

class NetConnection
{
public:

	struct Role
	{
		enum Enum
		{
			None,
			Client,
			Server,
//			Lobby, // potential client
		};
	};

	struct Task
	{
		enum Enum
		{
			None,
			Connecting, // socket may not be writable yet?
			Joining,
			Joined,
			Terminate,
		};
	};

private:

	BYTE m_playerPrefix; // used by Server to make PlayerId values (machine index)

	Role::Enum m_role;		// who is this connection to? (if Server, then we are Client)
	Task::Enum m_task;

	NetSocket m_tcpSocket;	// tcp connection to a remote machine
	NetSocket m_vdpSocket;	// vdp connection to a remote machine
	XNADDR m_address;
	sockaddr_in m_tcpSendAddr;
	sockaddr_in m_vdpSendAddr;

	QosMap m_qosStats;

	XNKID m_sessionId;

	std::vector<PlayerId> m_playerList;

	// data waiting to be carved into packets
	int m_bufferPos; // offset into packetBuffer of next unused byte
	char m_packetBuffer[MAX_PACKET_SIZE];

	float m_nextPacketSendTime;

	NetBuffer<   1264     > m_tcpSendBuffer;

	NetBuffer< (1264-2)/2 > m_vdpGameSendBuffer;

	NetBuffer< (1264-2)/2 > m_vdpVoiceSendBuffer;
// GAMESPY
	std::wstring	mNickName;
	GT2Socket		mGSSock;
	GT2Connection	mGSConnection;

	std::string		m_gcdChallenge;
	int				m_clientIndex;
	bool			m_clientAuthenticated;
	float			m_timeSinceChallenged;

	float			m_timeSinceHeartbeat;

private:

	friend class NetSession;
	friend class NetworkClass;

public:

	NetConnection(SOCKET tcpSock, SOCKET vdpSock, const XNADDR& xna, const XNKID& kid);
	NetConnection( GT2Socket gsSock, GT2Connection gsConn, const gsi_char * nick );
	~NetConnection();

	//-------------------------------------------------------------------------
	bool HasPinged( const XNADDR &address );
	void SetQosScore( const XNADDR &address, int score );
	float GetQosAge( const XNADDR &address );
	int GetTotalQosScore();
	//-------------------------------------------------------------------------

	bool IsDead()
	{
		return m_task == Task::Terminate;
	}
	void SetDead()
	{
		m_task = Task::Terminate;
	}

	bool IsValid()
	{
		return !IsDead() /* && m_tcpSocket.IsValid() */;
	}

	void Destroy();

	bool Equals(const NetConnection& con) const
	{
		return ::Equals(m_address, con.m_address);
	}

	const XNADDR& GetAddress() const
	{
		return m_address;
	}

	in_addr GetInAddr() const
	{
		return m_tcpSendAddr.sin_addr;
	}

	int NumPlayers() const
	{
		return m_playerList.size();
	}

	bool IsPlayerLocal( PlayerId pid ) const
	{
		for (unsigned i=0; i<m_playerList.size(); ++i)
		{
			if (m_playerList[i] == pid)
			{
				return true;
			}
		}
		return false;
	}
	void AddPlayer(PlayerId pid);
	bool RemovePlayer(PlayerId pid);

	Role::Enum GetRole()
	{
		return m_role;
	}
	void SetRole(Role::Enum role)
	{
		m_role = role;
	}

	void SetTask(Task::Enum task)
	{
		m_task = task;
	}
	Task::Enum GetTask()
	{
		return m_task;
	}

	Role::Enum LocalRole()
	{
		if (m_role == Role::Server)
			return Role::Client;
		if (m_role == Role::Client)
			return Role::Server;
		return Role::None;
	}

	void Shutdown()
	{
		// Todo?
		m_role = Role::None;
	}

	// support multiple (split-screen) players per machine
	PlayerList GetPlayers()
	{
		PlayerList plist;
		for (unsigned i=0; i<m_playerList.size(); ++i)
		{
			Player* player = PlayerManager.FindPlayer( m_playerList[i] );
			ASSERT(player);
			if (player)
				plist.push_back(player);
		}
		return plist;
	}

	void BindTcp(sockaddr_in& addr)
	{
		ASSERT( addr.sin_port == htons(gGameTCPPort) );
		m_tcpSendAddr = addr;
	}

	void BindVdp(sockaddr_in& addr)
	{
		ASSERT( addr.sin_port == htons(PORT_VDP_VOICE) );
		m_vdpSendAddr = addr;
	}

	bool ReceivePacket(RawPacket& packet);

	void SendPacket(const BasePacket& packet);
	void SendRawPacket(const RawPacket& packet);
	void SendMessage(NetMessage::Enum msg);
	void VDPSendPacket(const RawPacket& packet);
	void VDPSendPacket(const VDPPacket& packet);

	// Sends whatever is in the send buffers right now.  Used internally and
	// to force something to be sent if a connection is know to be closing
	void FlushSendBuffers()
	{
		FlushTcpBuffer();
		FlushVdpBuffer();
	}

	void FlushTcpBuffer();
	void FlushVdpBuffer();

	void Update();
	void Handle( const class HeartbeatPacket &packet );
	void Handle( const class CDKeyChallengePacket & packet );
	void Handle( const class CDKeyResponsePacket & packet );
	void Handle( const class CDKeyReauthChallengePacket & packet );
	void Handle( const class CDKeyReauthResponsePacket & packet );

	const std::wstring & GetNickName( void ) const
	{
		return mNickName;
	}

	void GSReceive( GT2Byte * message, int len, GT2Bool reliable );
	void GSConnectionClosed( void )
	{
		mGSConnection = 0;
		SetDead();
	}

private:

	void __fastcall OnPlayerEvent(BaseSignal* data);

};
