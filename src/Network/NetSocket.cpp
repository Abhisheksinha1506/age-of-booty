#include "stdafx.h"
#include "NetSocket.h"
#include "Util\DebugChannel.h"

//-----------------------------------------------------------------------------

#define CASE_RETURN_TEXT(tag) case tag: return #tag;

const char* GetSocketCode( int wsa_code )
{
	switch (wsa_code)
	{
	CASE_RETURN_TEXT( NO_ERROR )
	CASE_RETURN_TEXT( WSA_INVALID_HANDLE )
	CASE_RETURN_TEXT( WSA_INVALID_PARAMETER )
	CASE_RETURN_TEXT( WSAEACCES )
	CASE_RETURN_TEXT( WSAEINVAL )
	CASE_RETURN_TEXT( WSAENOTCONN )
	CASE_RETURN_TEXT( WSAEHOSTUNREACH )
	CASE_RETURN_TEXT( WSAENOTSOCK )
	CASE_RETURN_TEXT( WSAECONNRESET )
	CASE_RETURN_TEXT( WSAEWOULDBLOCK )
	CASE_RETURN_TEXT( WSAETIMEDOUT )
	CASE_RETURN_TEXT( WSAEINPROGRESS )
	}
	return NULL;
}

void ERROR_SOCKET(const char* string, int wsa_error)
{
	char msg[1024];
	const char* decode = GetSocketCode(wsa_error);
	if (decode != NULL)
	{
		sprintf(msg, "%s  error = %s \n", string, decode);
	}
	else
	{
		sprintf(msg, "%s  error = %d \n", string, wsa_error);
	}
	ERROR(msg);
}

//-----------------------------------------------------------------------------

NetSocket::NetSocket(SOCKET sock)
{
	m_socket = sock;
	ZeroMemory(&BroadcastAddress, sizeof(BroadcastAddress));
	BroadcastAddress.sin_family = AF_UNSPEC; // not initiailized
}

NetSocket::~NetSocket()
{
	Destroy();
}

//-----------------------------------------------------------------------------

void NetSocket::operator= (SOCKET sock)
{
	assert( IsNull() );
	m_socket = sock;
}

NetSocket::operator SOCKET () const
{
	return m_socket;
}

//-----------------------------------------------------------------------------

bool NetSocket::IsNull() const
{
	return m_socket == INVALID_SOCKET;
}
bool NetSocket::IsValid() const
{
	return m_socket != INVALID_SOCKET;
}

//-----------------------------------------------------------------------------

void NetSocket::Destroy()
{
	if (IsValid())
	{
		Debug::Print("Socket destroyed.\n");
		int r1 = shutdown(m_socket, SD_BOTH);
		if (r1 == SOCKET_ERROR)
		{
			int err = WSAGetLastError();
			assert(err == WSAENOTCONN); // server may not have connected to anyone yet
		}
		int r2 = closesocket( m_socket );
		assert(r2 == 0);

		m_socket = INVALID_SOCKET;
	}
}

//-----------------------------------------------------------------------------

void NetSocket::ReleaseHandle()
{
	// Warning: only call this if you are passing ownership to another class
	m_socket = INVALID_SOCKET;
}

//-----------------------------------------------------------------------------

// create a new socket
bool NetSocket::Create(int af, int type, int protocol)
{
	if (IsValid())
	{
		Destroy();
	}
	m_socket = socket( af, type, protocol );
	return IsValid();
}

bool NetSocket::CreateVDP()
{
	return Create( AF_INET, SOCK_DGRAM, IPPROTO_VDP );
}
bool NetSocket::CreateUDP()
{
	return Create( AF_INET, SOCK_DGRAM, IPPROTO_UDP );
}
bool NetSocket::CreateTCP()
{
	return Create( AF_INET, SOCK_STREAM, IPPROTO_TCP );
}

//-----------------------------------------------------------------------------

bool NetSocket::Bind(u_short port, u_long address)
{
	SOCKADDR_IN sa;
	sa.sin_family      = AF_INET;			// IP family
	sa.sin_addr.s_addr = address;			// Accept all IP addresses
	sa.sin_port        = htons( port );

	if( bind( m_socket, (SOCKADDR*)&sa, sizeof(sa) ) != 0 )
	{
		int err = WSAGetLastError();
		if (err == WSAEADDRINUSE)
		{
			ERROR( "Failed to bind socket, error = WSAEADDRINUSE.\n" );
		}
		else
		{
			ERROR_SOCKET("Bind() socket failed?", err);
		}
		return false;
	}
	return true;
}

//-----------------------------------------------------------------------------

// Mark the socket as non-blocking (asynchronous)
void NetSocket::SetNonBlocking(bool async)
{
	DWORD dwNonblocking = async ? 1 : 0;
	if( ioctlsocket( m_socket, FIONBIO, &dwNonblocking ) != 0 )
	{
		ERROR( "SetNonBlocking() failed.\n" );
	}
}

void NetSocket::SetBroadcast(bool broad)
{
	BOOL value = broad ? 1 : 0;
	int res = setsockopt(m_socket, SOL_SOCKET, SO_BROADCAST, (char*)&value, sizeof(value));
	if (res != 0)
	{
		ERROR( "SetBroadcast() failed.\n" );
	}
}

//-----------------------------------------------------------------------------

SOCKET NetSocket::Accept(XNADDR& xna)
{
	assert( IsValid() );
	sockaddr_in addr;
	int size = sizeof(addr);
	SOCKET sock = ::accept(m_socket, (sockaddr*)&addr, &size);
	if (sock != INVALID_SOCKET)
	{
		Debug::Print("NetSocket:: accepted connection.\n");
		assert(size <= sizeof(addr));
		XNKID kid; // Todo: compare this to our sessionKid?
		HRESULT hr = XNetInAddrToXnAddr(addr.sin_addr, &xna, &kid);
		assert(hr == 0);
	}
	return sock;
}

void NetSocket::Listen()
{
	assert( IsValid() );
	int err = ::listen(m_socket, SOMAXCONN);
	if (err != 0)
	{
		HRESULT hr = WSAGetLastError();
		if (hr != 0)
		{
			ERROR_SOCKET( "Listen failed?", hr );
		}
	}
}

//-----------------------------------------------------------------------------

SocketState NetSocket::GetWritableState()
{
	SocketState status = SocketState::Error;

	if (IsValid())
	{
		// Use time of zero so call is non-blocking
		struct timeval tv;
		tv.tv_sec = 0;
		tv.tv_usec = 0;

		fd_set myset; 
		FD_ZERO(&myset); 
		FD_SET(m_socket, &myset); 

		// Test if socket is writable?
		int res = select(m_socket, NULL, &myset, NULL, &tv); 

		switch( res )
		{
			case 0:
				status = SocketState::Pending;
				break;

			case 1:
				status = SocketState::Okay;
				break;

			default:
				status = SocketState::Error;
				break;
		}
	}
	
	return status;
}

SocketState NetSocket::GetReadableState()
{
	SocketState status = SocketState::Error;

	if (IsValid())
	{
		// Use time of zero so call is non-blocking
		struct timeval tv;
		tv.tv_sec = 0;
		tv.tv_usec = 0;

		fd_set readList; 
		FD_ZERO(&readList); 
		FD_SET(m_socket, &readList); 

		// Test if socket is readable?
		int res = select(m_socket, &readList, NULL, NULL, &tv); 

		switch( res )
		{
			case 0:
				status = SocketState::Pending;
				break;

			case 1:
				status = SocketState::Okay;
				break;

			default:
				status = SocketState::Error;
				break;
		}
	}

	return status;
}

//-----------------------------------------------------------------------------

// Todo: result for failed vs. waiting?
bool NetSocket::Connect(sockaddr_in& addr)
{
	int res = ::connect(m_socket, (sockaddr*)&addr, sizeof(addr));
	if (res != 0)
	{
		HRESULT hr = WSAGetLastError();

		// WouldBlock is okay to get as an error, but anything else
		// represents a failure to connect
		if (hr != WSAEWOULDBLOCK)
		{
			return false;
		}
	}
	return true;
}

//-----------------------------------------------------------------------------

int NetSocket::SendTo(const void* data, int dataSize, const sockaddr_in& addr)
{
	int res = sendto(m_socket, (const char*)data, dataSize, 0, (const sockaddr*)&addr, sizeof(addr));
	if (res < 0)
	{
		HRESULT err = WSAGetLastError();
		switch( err )
		{
			case WSAENOTCONN:
				WARNING( "SendTo failed - WSAENOTCONN - A request to send or receive data was disallowed because the socket is not connected and (when sending on a datagram socket using a sendto call) no address was supplied." );
				break;
			case WSAEHOSTUNREACH:
				WARNING( "SendTo failed - WSAEHOSTUNREACH - A socket operation was attempted to an unreachable host." );
				break;
			case WSAENOTSOCK:
				WARNING( "SendTo failed - WSAENOTSOCK - An operation was attempted on something that is not a socket." );
				break;
			case WSAECONNRESET:
				WARNING("SendTo failed - WSAECONNRESET - An existing connection was forcibly closed by the remote host.");
				break;
			default:
				ERROR_SOCKET("SendTo() failed?", err);
				break;
		}
		this->Destroy();
	}
	else
	{
		if (res != dataSize)
		{
			ERROR("SendTo incomplete?\n");
		}
	}
	return res;
}

//-----------------------------------------------------------------------------

int NetSocket::RecvFrom(char* buffer, int bufferSize, sockaddr *from, int *fromlen)
{
	// If someone tries to recv from on an invalid socket, early out
	if (IsNull())
	{
		return -1;
	}

	assert(IsValid() && buffer != NULL && bufferSize > 0);
	int res = recvfrom(m_socket, buffer, bufferSize, 0, from, fromlen);
	if (res <= 0)
	{
		HRESULT err = WSAGetLastError();
		switch (err)
		{
		case WSAEWOULDBLOCK:
			// Returning early here prevents the socket from being destroyed later in this function
			return res; // SOCKET_ERROR = no data yet?

		case NO_ERROR:
			WARNING("Socket was gracefully closed by the peer.");
			break;
		case WSAETIMEDOUT:
			WARNING("RecvFrom failed - WASETIMEDOUT - A established connection failed because connected host has failed to respond.\n");
			break;
		case WSAECONNRESET:
			WARNING("RecvFrom failed - WSAECONNRESET - An existing connection was forcibly closed by the remote host.\n");
			break;
		case WSAENOTSOCK:
			WARNING("RecvFrom failed - WSAENOTSOCK - An operation was attempted on something that is not a socket.\n");
			break;
		case WSAENOTCONN:
			WARNING("RecvFrom failed - WSAENOTCONN - A request to send or receive data was disallowed because the socket is not connected and (when sending on a datagram socket using a sendto call) no address was supplied.\n");
			break;
		default:
			ERROR_SOCKET("RecvFrom() failed?", err);
			break;
		}
		this->Destroy();
	}
	return res;
}
