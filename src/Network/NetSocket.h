#pragma once

struct SocketStateEnum
{
	enum Enum
	{
		Error,
		Pending,
		Okay
	};
};
typedef SocketStateEnum::Enum SocketState;

//-----------------------------------------------------------------------------

class NetSocket
{
private:

	SOCKET m_socket;

	sockaddr_in BroadcastAddress;

public:

	NetSocket(SOCKET sock=INVALID_SOCKET);
	~NetSocket();

	void operator= (SOCKET sock);
	operator SOCKET () const;
	bool IsNull() const;
	bool IsValid() const;
	void Destroy();
	void ReleaseHandle();

	// create a new socket
	bool Create(int af, int type, int protocol);
	bool CreateVDP();
	bool CreateUDP();
	bool CreateTCP();

	bool Bind(u_short port, u_long address=INADDR_ANY);

	// Mark the socket as non-blocking (asynchronous)
	void SetNonBlocking(bool async=true);

	void SetBroadcast(bool broad);

	SOCKET Accept(XNADDR& xna);
	void Listen();

	SocketState GetWritableState();
	SocketState GetReadableState();

	// Todo: result for failed vs. waiting?
	bool Connect(sockaddr_in& addr);

	int SendTo(const void* data, int dataSize, const sockaddr_in& addr);

	int Recv(char* buffer, int bufferSize);
	int RecvFrom(char* buffer, int bufferSize, sockaddr *from, int *fromlen);

	void InitBroadcast(u_short port);
	int Broadcast(const char* data, int dataSize);
};


//-----------------------------------------------------------------------------
// Inline implementation
//-----------------------------------------------------------------------------
inline int NetSocket::Recv(char* buffer, int bufferSize)
{
	return RecvFrom(buffer, bufferSize, NULL, NULL);
}

inline void NetSocket::InitBroadcast(u_short port)
{
	ZeroMemory(&BroadcastAddress, sizeof(BroadcastAddress));
	BroadcastAddress.sin_family      = AF_INET;
	BroadcastAddress.sin_addr.s_addr = INADDR_BROADCAST;   // 255.255.255.255 means "broadcast"
	BroadcastAddress.sin_port        = htons(port);
}

inline int NetSocket::Broadcast(const char* data, int dataSize)
{
	assert(BroadcastAddress.sin_family != AF_UNSPEC);
	return SendTo(data,dataSize,BroadcastAddress);
}
