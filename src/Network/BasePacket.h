#pragma once
#include "IdManager.h"
#include "NetMessage.h"
#include "World\Hex.h"
#include "World\MapManager.h"

#include <Gamespy/Voice2/gv.h>

extern int GetPacketSize( NetMessage::Id msg );
extern bool IsPacketTcp( NetMessage::Id msg );

// TODO: max packet size?
#define MAX_PACKET_SIZE (8192) // note: SendMapPacket is currently 4096+ bytes?

//-----------------------------------------------------------------------------

inline byte ToByte (int num)
{
	ASSERT(num >= 0 && num <= 255);
	return (byte)num;
}

//-----------------------------------------------------------------------------

class BasePacket
{
public:
	virtual NetMessage::Id GetId() const = 0;

	virtual const struct NetType* GetMemberList() const// Todo: pure virtual?
	{
		return NULL;
	}

	inline void Write(RawPacket& packet) const;
	inline void Read(const RawPacket& packet);
};

//-----------------------------------------------------------------------------

class ByteStream
{
private:

	std::vector<byte> m_data;

public:

	void Clear()
	{
		m_data.clear();
	}

	unsigned GetSize() const
	{
		return m_data.size();
	}

	const byte* GetData() const
	{
		if (m_data.size() > 0)
		{
			return &m_data[0];
		}
		return NULL;
	}

	byte GetByte(unsigned index) const
	{
		if (index < m_data.size())
		{
			return m_data[ index ];
		}
		return 0;
	}

	void WriteByte(byte b)
	{
		m_data.push_back(b);
	}
	void WriteShort(short val)
	{
		const byte* ptr = (byte*)&val;
		m_data.push_back( ptr[0] );
		m_data.push_back( ptr[1] );
	}
	void WriteInt(int val)
	{
		const byte* ptr = (byte*)&val;
		m_data.push_back( ptr[0] );
		m_data.push_back( ptr[1] );
		m_data.push_back( ptr[2] );
		m_data.push_back( ptr[3] );
	}
	void WriteBlock(const void* data, unsigned dataSize)
	{
		for (unsigned i=0; i<dataSize; ++i)
		{
			m_data.push_back( ((byte*)data)[i] );
		}
	}

	byte ReadByte(unsigned& offset) const
	{
		if (offset+1 <= m_data.size())
		{
			return m_data[ offset++ ];
		}
		return 0;
	}
	short ReadShort(unsigned& offset) const
	{
		if (offset+2 <= m_data.size())
		{
			byte num[2];
			num[0] = m_data[ offset+0 ];
			num[1] = m_data[ offset+1 ];
			offset += 2;
			return *(short*)num;
		}
		return 0;
	}
	int ReadInt(unsigned& offset) const
	{
		if (offset+4 <= m_data.size())
		{
			byte num[4];
			num[0] = m_data[ offset+0 ];
			num[1] = m_data[ offset+1 ];
			num[2] = m_data[ offset+2 ];
			num[3] = m_data[ offset+3 ];
			offset += 4;
			return *(int*)num;
		}
		return 0;
	}
	void ReadBlock(byte* data, unsigned dataSize, unsigned& offset) const
	{
		if (offset+dataSize <= m_data.size())
		{
			for (unsigned i=0; i<dataSize; ++i)
			{
				data[i] = m_data[ offset++ ];
			}
		}
		else
		{
			ERROR("?");
		}
	}
};

//-----------------------------------------------------------------------------

struct NetType
{
	enum Enum
	{
		Void, Bool, Byte, Int, Int64, Short, Float, Point, Entity, Direction, Player, Team, Resource, ShipData, GamerTag, Xuid, SessionId, XNKEY, Map, Address, RawData, String
	};
	static int GetTypeSize( Enum type );

	const char*		Name;
	unsigned		Offset;
	Enum			Type;
};

struct NetBase // Todo: not used?
{
};

#define STREAM_READ(item,offset)	stream.ReadBlock((byte*)&item,sizeof(item),offset)
#define STREAM_WRITE(item)			stream.WriteBlock((byte*)&item,sizeof(item))

//-----------------------------------------------------------------------------

struct NetByte : NetBase
{
	byte m_value;
	NetByte() { m_value = 0; }
	static NetType::Enum GetType() { return NetType::Byte; }
	static int GetSize() { return 1; }
	inline void operator= (byte v)
	{
		m_value = v;
	}
	inline operator byte () const
	{
		return m_value;
	}
	inline void operator= (int v)
	{
		m_value = ::ToByte(v);
	}
	byte ToByte() const
	{
		return m_value;
	}
	void Read(const ByteStream& stream, unsigned& offset)
	{
		m_value = stream.ReadByte(offset);
	}
	void Write(ByteStream& stream)
	{
		stream.WriteByte( m_value );
	}
};

//-----------------------------------------------------------------------------

struct NetBool : public NetByte
{
	//bool m_value;
	NetBool() { m_value = FALSE; }
	static NetType::Enum GetType() { return NetType::Bool; }
	static int GetSize() { return NetByte::GetSize(); }
	inline void operator= (bool v)
	{
		m_value = v ? TRUE : FALSE;
	}
	inline operator bool () const
	{
		return (m_value != FALSE);
	}
};

//-----------------------------------------------------------------------------

struct NetDirection : NetByte
{
	//Hex::DirectionEnum m_value;
	NetDirection() { m_value = Hex::DirectionEnum::Invalid; }
	static NetType::Enum GetType() { return NetType::Direction; }
	static int GetSize() { return NetByte::GetSize(); }
	inline void operator= (Hex::Direction v)
	{
		m_value = (byte)v;
	}
	inline operator Hex::Direction () const
	{
		return (Hex::Direction) m_value;
	}
};

//-----------------------------------------------------------------------------

struct NetInteger : NetBase
{
	int m_value;
	NetInteger() { m_value = 0; }
	static NetType::Enum GetType() { return NetType::Int; }
	static int GetSize() { return 4; }
	inline void operator= (int v)
	{
		m_value = v;
	}
	inline operator int () const
	{
		return m_value;
	}
	int ToInt() const
	{
		return m_value;
	}
	void Read(const ByteStream& stream, unsigned& offset)
	{
		m_value = stream.ReadInt(offset);
	}
	void Write(ByteStream& stream)
	{
		stream.WriteInt( m_value );
	}
};

//-----------------------------------------------------------------------------

struct NetInt64 : NetBase
{
	LONGLONG m_value;
	NetInt64() { m_value = 0; }
	static NetType::Enum GetType() { return NetType::Int64; }
	static int GetSize() { return 8; }
	inline void operator= (LONGLONG v)
	{
		m_value = v;
	}
	inline operator LONGLONG () const
	{
		return m_value;
	}
	inline operator ULONGLONG () const
	{
		return (ULONGLONG)m_value;
	}
	LONGLONG ToInt64() const
	{
		return m_value;
	}
	void Read(const ByteStream& stream, unsigned& offset)
	{
		stream.ReadBlock((byte*)&m_value,GetSize(),offset);
	}
	void Write(ByteStream& stream)
	{
		stream.WriteBlock((byte*)&m_value,GetSize());
	}
};

//-----------------------------------------------------------------------------

struct NetShort : NetBase
{
	short m_value;
	NetShort() { m_value = 0; }
	static NetType::Enum GetType() { return NetType::Short; }
	static int GetSize() { return 2; }
	inline void operator= (short v)
	{
		m_value = v;
	}
	inline void operator= (int v)
	{
		ASSERT(v >= -32768 && v <= 32767);
		m_value = v;
	}
	inline operator short () const
	{
		return m_value;
	}
	short ToShort() const
	{
		return m_value;
	}
	unsigned short ToUnsignedShort() const
	{
		return (unsigned short)m_value;
	}
	void Read(const ByteStream& stream, unsigned& offset)
	{
		m_value = stream.ReadShort(offset);
	}
	void Write(ByteStream& stream)
	{
		stream.WriteShort( m_value );
	}
};

//-----------------------------------------------------------------------------

struct NetFloat : NetBase
{
	float m_value;
	NetFloat() { m_value = 0; }
	static NetType::Enum GetType() { return NetType::Float; }
	static int GetSize() { return 4; }
	inline void operator= (float v)
	{
		m_value = v;
	}
	inline operator float () const
	{
		return m_value;
	}
	int ToInt() const
	{
		return *(int*)(&m_value); // same size
	}
	void Read(const ByteStream& stream, unsigned& offset)
	{
		int data = stream.ReadInt(offset);
		m_value = *(float*)&data;
	}
	void Write(ByteStream& stream)
	{
		int data = *(int*)&m_value;
		stream.WriteInt( data );
	}
};

//-----------------------------------------------------------------------------

struct NetPoint : NetBase
{
	byte x,y;
	NetPoint() { x = y = 0; }
	static NetType::Enum GetType() { return NetType::Point; }
	static int GetSize() { return 2; }
	static const byte INVALID = 255;
	inline void operator= (const Point& p)
	{
		if (p == Point::Invalid)
		{
			x = y = INVALID; // special case to translate invalid positions
		}
		else
		{
			x = ToByte(p.X);
			y = ToByte(p.Y);
		}
	}
	inline operator Point () const
	{
		if (x == INVALID)
		{
			return Point::Invalid;
		}
		return Point(x,y);
	}
	void Read(const ByteStream& stream, unsigned& offset)
	{
		x = stream.ReadByte(offset);
		y = stream.ReadByte(offset);
	}
	void Write(ByteStream& stream)
	{
		stream.WriteByte(x);
		stream.WriteByte(y);
	}
};

//-----------------------------------------------------------------------------

struct NetEntityId : NetBase
{
	EntityId m_value;
	static NetType::Enum GetType() { return NetType::Entity; }
	static int GetSize() { return 4; }
	inline void operator= (EntityId v)
	{
		m_value = v;
	}
	inline operator EntityId () const
	{
		return m_value;
	}
	int ToInt() const
	{
		return m_value.Id;
	}
	void Read(const ByteStream& stream, unsigned& offset)
	{
		m_value.Id = stream.ReadInt(offset);
	}
	void Write(ByteStream& stream)
	{
		stream.WriteInt( m_value.Id );
	}
};

//-----------------------------------------------------------------------------

struct NetPlayer : NetBase
{
	PlayerId m_value;
	static NetType::Enum GetType() { return NetType::Player; }
	static int GetSize() { return 1; }
	inline void operator= (PlayerId v)
	{
		m_value = v;
	}
	inline operator PlayerId () const
	{
		return m_value;
	}
	byte ToByte() const
	{
		if (m_value == PlayerId::Invalid)
		{
			return 255; // Todo: change Invalid to 255 to avoid special case?
		}
		assert(m_value.Id < 128); // PlayerId's are supposed to be getting recycled?
		return ::ToByte(m_value.Id);
	}
	void Read(const ByteStream& stream, unsigned& offset)
	{
		byte id = stream.ReadByte(offset);
		if (id == 255)
		{
			m_value = PlayerId::Invalid;
		}
		else
		{
			m_value.Id = (int)id;
		}
	}
	void Write(ByteStream& stream)
	{
		stream.WriteByte( ToByte() );
	}
};

//-----------------------------------------------------------------------------
// THIS IS USED FOR CD KEY CHALLENGE/RESPONSE. The response string is 72 characters long.
//
struct NetString : NetBase
{
	static const int LENGTH = 80;
	char m_value[LENGTH];
	static NetType::Enum GetType() { return NetType::String; }
	static int GetSize() { return LENGTH; }
	inline void operator = (const char * v)
	{
		memset( m_value, 0, LENGTH );
		strcpy_s( m_value, LENGTH, v );		
	}	
	inline operator const char* () const
	{
		return m_value;
	}
	void Read(const ByteStream& stream, unsigned& offset)
	{
		stream.ReadBlock((byte*)m_value,sizeof(m_value),offset);

	}
	void Write(ByteStream& stream)
	{
		stream.WriteBlock((byte*)m_value,sizeof(m_value));
	}
};

//

struct NetTeam : NetBase
{
	TeamId m_value;
	static NetType::Enum GetType() { return NetType::Team; }
	static int GetSize() { return 1; }
	inline void operator= (TeamId v)
	{
		m_value = v;
	}
	inline operator TeamId () const
	{
		return m_value;
	}
	byte ToByte() const
	{
		if (m_value == TeamId::Invalid)
		{
			return 255; // Todo: change Invalid to 255 to avoid special case?
		}
		assert(m_value.Id < 128); // PlayerId's are supposed to be getting recycled?
		return ::ToByte(m_value.Id);
	}
	void Read(const ByteStream& stream, unsigned& offset)
	{
		byte id = stream.ReadByte(offset);
		if (id == 255)
		{
			m_value = TeamId::Invalid;
		}
		else
		{
			m_value.Id = (int)id;
		}
	}
	void Write(ByteStream& stream)
	{
		stream.WriteByte( ToByte() );
	}
};

//-----------------------------------------------------------------------------

struct NetResource : NetByte
{
	static NetType::Enum GetType() { return NetType::Resource; }
	static int GetSize() { return 1; }
	NetResource()
	{
		m_value = ResourceType::None;
	}
	inline void operator= (ResourceType v)
	{
		m_value = ResourceManager::ToIndex(v);
	}
	inline operator ResourceType () const
	{
		return ResourceManager::FromIndex(m_value);
	}
};

//-----------------------------------------------------------------------------

// Todo: Xbox Live is the only thing that has XUID?
// Todo: other systems need to resolve name collisions and re-assign?
struct NetGamerTag : NetBase
{
	#define MAX_CHARS 16
	WCHAR m_value[MAX_CHARS];
	static NetType::Enum GetType() { return NetType::GamerTag; }
	static int GetSize() { return sizeof(WCHAR) * MAX_CHARS; }
	NetGamerTag()
	{
		m_value[0] = 0;
	}
	inline void operator= (const WCHAR* v)
	{
		wcsncpy_s(m_value, MAX_CHARS, v, MAX_CHARS-1);
	}
	inline operator const WCHAR* () const
	{
		return m_value;
	}
	void Read(const ByteStream& stream, unsigned& offset)
	{
		stream.ReadBlock((byte*)m_value,sizeof(m_value),offset);
	}
	void Write(ByteStream& stream)
	{
		stream.WriteBlock((byte*)m_value,sizeof(m_value));
	}
};

//-----------------------------------------------------------------------------

struct NetXuid : NetBase
{
	XUID m_xuid;
	NetXuid() { m_xuid = INVALID_XUID; }
	static NetType::Enum GetType() { return NetType::Xuid; }
	static int GetSize() { return sizeof(XUID); }
	inline void operator = (XUID id) { m_xuid = id; }
	inline operator XUID() const { return m_xuid; }
	void Read(const ByteStream& stream, unsigned& offset)
	{
		stream.ReadBlock( (byte*)&m_xuid, GetSize(), offset );
	}
	void Write(ByteStream& stream)
	{
		stream.WriteBlock( (byte*)&m_xuid, GetSize() );
	}
};

//-----------------------------------------------------------------------------

struct NetSessionId : NetBase
{
	XNKID m_sessionId;
	NetSessionId() { ZeroMemory( &m_sessionId, sizeof(m_sessionId) ); }
	static NetType::Enum GetType() { return NetType::SessionId; }
	static int GetSize() { return sizeof(XNKID); }
	inline void operator = (XNKID id) { m_sessionId = id; }
	inline operator XNKID() const { return m_sessionId; }
	void Read(const ByteStream& stream, unsigned& offset)
	{
		stream.ReadBlock( (byte*)&m_sessionId, GetSize(), offset );
	}
	void Write(ByteStream& stream)
	{
		stream.WriteBlock( (byte*)&m_sessionId, GetSize() );
	}
};

//-----------------------------------------------------------------------------

struct NetXNKEY : NetBase
{
	XNKEY m_keyExchangeKey;
	NetXNKEY() { ZeroMemory( &m_keyExchangeKey, sizeof(m_keyExchangeKey) ); }
	static NetType::Enum GetType() { return NetType::XNKEY; }
	static int GetSize() { return sizeof(XNKEY); }
	inline void operator = (XNKEY key) { m_keyExchangeKey = key; }
	inline operator XNKEY() const { return m_keyExchangeKey; }
	void Read(const ByteStream& stream, unsigned& offset)
	{
		stream.ReadBlock( (byte*)&m_keyExchangeKey, GetSize(), offset );
	}
	void Write(ByteStream& stream)
	{
		stream.WriteBlock( (byte*)&m_keyExchangeKey, GetSize() );
	}
};

//-----------------------------------------------------------------------------

struct NetMap : NetBase
{
	MapId m_value;
	static NetType::Enum GetType() { return NetType::Map; }
	static int GetSize() { return sizeof(MapId); }
	inline void operator= (const MapId& id)
	{
		m_value = id;
	}
	inline operator const MapId& () const
	{
		return m_value;
	}
	void Read(const ByteStream& stream, unsigned& offset)
	{
		stream.ReadBlock((byte*)&m_value,sizeof(m_value),offset);
	}
	void Write(ByteStream& stream)
	{
		stream.WriteBlock((byte*)&m_value,sizeof(m_value));
	}
};

//-----------------------------------------------------------------------------

struct NetRawData : NetBase
{
	static const int MaxSize = 4096;
	static NetType::Enum GetType() { return NetType::RawData; }
	static int GetSize() { return sizeof(unsigned) + MaxSize; }

	unsigned m_size; // bytes of valid data in buffer
	byte m_buffer[ MaxSize ];

	NetRawData()
	{
		m_size = 0;
	}
	inline void operator= (byte data[MaxSize])
	{
		XMemCpy(m_buffer,data,sizeof(m_buffer));
	}
	inline operator const byte* () const
	{
		return m_buffer;
	}
	const byte* Buffer() const
	{
		return m_buffer;
	}
	int Size() const
	{
		return m_size;
	}
	void Copy(const void* src, unsigned size)
	{
		if (size <= MaxSize)
		{
			XMemCpy(m_buffer, src, size);
			int extra = MaxSize - size;
			if (extra > 0)
			{
				ZeroMemory(m_buffer+size,extra);
			}
			m_size = size;
		}
		else
		{
			ERROR("too large for buffer");
		}
	}
	void Read(const ByteStream& stream, unsigned& offset)
	{
		m_size = stream.ReadInt(offset);
		stream.ReadBlock(m_buffer,sizeof(m_buffer),offset);
	}
	void Write(ByteStream& stream)
	{
		stream.WriteInt(m_size);
		stream.WriteBlock(m_buffer,sizeof(m_buffer));
	}
};

//-----------------------------------------------------------------------------

struct NetAddress : NetBase
{
	XNKID	m_kid;
	XNADDR	m_xna;

	static NetType::Enum GetType() { return NetType::Address; }
	static int GetSize() { return sizeof(XNKID) + sizeof(XNADDR); }
	NetAddress()
	{
	}
	inline void operator= (const XNKID& kid)
	{
		m_kid = kid;
	}
	inline void operator= (const XNADDR& xna)
	{
		m_xna = xna;
	}
	inline operator const XNKID& () const
	{
		return m_kid;
	}
	inline operator const XNADDR& () const
	{
		return m_xna;
	}
	void Read(const ByteStream& stream, unsigned& offset)
	{
		STREAM_READ(m_kid,offset);
		STREAM_READ(m_xna,offset);
	}
	void Write(ByteStream& stream)
	{
		STREAM_WRITE(m_kid);
		STREAM_WRITE(m_xna);
	}
};

//-----------------------------------------------------------------------------

class ShipData
{
public:
	int				m_health;
	Point			m_position;
	float			m_movement;		// 0..1
	Hex::Direction	m_direction1;
	Hex::Direction	m_direction2;
	bool			m_blocked;
};

#define NET_FLOAT_BITS 6

template <int Bits> struct Percentage
{
protected:
	int m_value;
public:
	static const int MaxValue = (1<<Bits)-1;
public:
	Percentage()
	{
		m_value = 0;
	}
	void Init(int value)
	{
		ASSERT(value >= 0 && value <= MaxValue);
		m_value = value;
	}
	void operator= (float val)
	{
		ASSERT(val >= 0 && val <= 1.0f);
		m_value = int( val * MaxValue );
	}
	operator float() const
	{
		return GetFloat();
	}
	int GetInt() const
	{
		return m_value;
	}
	float GetFloat() const
	{
		return float(m_value)/MaxValue;
	}
};

struct NetShipData : NetBase
{
	union
	{
		unsigned m_data; // packed bit field

		struct // anonymous
		{
			unsigned x		: 6; // enough for 0..63 which is plenty for 48x48 maps
			unsigned y		: 6;
			unsigned dir1	: 3; // enough for 0..6 for hex directions
			unsigned dir2	: 3;
			unsigned move	: NET_FLOAT_BITS;
			unsigned health	: 5; // enough for 0..31 good for MaxHealth = 30
			unsigned blocked: 1; // 1 if movement is blocked by another entity, 0 if not
			unsigned unused	: 2;
		};
	};

	static NetType::Enum GetType() { return NetType::ShipData; }
	static int GetSize() { return sizeof(unsigned); }

	NetShipData()
	{
		m_data = 0;
	}
	bool IsValid() const
	{
		return (m_data != 0);
	}
	void operator= (const ShipData& data)
	{
		ASSERT(data.m_health >= 0 && data.m_health < 32); // 5-bits
		this->health = data.m_health;
		ASSERT(data.m_position.X < 64); // 6-bits
		this->x = data.m_position.X;
		ASSERT(data.m_position.Y < 64); // 6-bits
		this->y = data.m_position.Y;
		int d1 = Hex::ToInt( data.m_direction1 );
		ASSERT((unsigned)d1 <= 6);
		this->dir1 = d1;
		int d2 = Hex::ToInt( data.m_direction2 );
		ASSERT((unsigned)d2 <= 6);
		this->dir2 = d2;
		ASSERT(data.m_movement >= 0 && data.m_movement <= 1.0f);
		Percentage< NET_FLOAT_BITS > pct;
		pct = data.m_movement;
		this->move = pct.GetInt();
		this->blocked = data.m_blocked ? 1 : 0;
	}
	void GetShipData(ShipData& data) const
	{
		data.m_health = this->health;
		data.m_position = Point(this->x, this->y);
		Percentage<NET_FLOAT_BITS> pct;
		pct.Init(this->move);
		data.m_movement = pct.GetFloat();
		data.m_direction1 = Hex::ToDirection( this->dir1 );
		data.m_direction2 = Hex::ToDirection( this->dir2 );
		data.m_blocked = (this->blocked == 1);
	}
	void Read(const ByteStream& stream, unsigned& offset)
	{
		STREAM_READ(m_data,offset);
	}
	void Write(ByteStream& stream)
	{
		STREAM_WRITE(m_data);
	}
};

//-----------------------------------------------------------------------------

#define NET_BEGIN(Class) \
	template <typename Type> static const NetType* MemberList( Type* ptr ) \
	{ \
		static NetType list[] = \
		{

#define NET_REFLECT(Name) { #Name, CLASS_OFFSET(Type,Name), ptr->Name.GetType() },

#define NET_END(Class) \
			{ 0,0,NetType::Void } \
		}; \
		return list; \
	}; \
	virtual const NetType* GetMemberList() const\
	{ \
		return MemberList(this); \
	} \
	static int ComputeRawSize() \
	{ \
		int size = 1; \
		##Class *ptr = NULL; \
		const NetType* member = MemberList(ptr); \
		while( member->Type != NetType::Void ) \
		{ \
			size += NetType::GetTypeSize( member->Type ); \
			member++; \
		} \
		return size; \
	} \
	public:


//-----------------------------------------------------------------------------

// TODO: Does this function really need to be inline?
inline int NetType::GetTypeSize( Enum type )
{
	switch( type )
	{
	case Void: return 0;
	case Bool: return NetBool::GetSize();			// 1 byte
	case Byte: return NetByte::GetSize();			// 1 byte
	case Short: return NetShort::GetSize();			// 16 bit int (2 bytes)
	case Int: return NetInteger::GetSize();			// 32 bit int (4 bytes)
	case Int64: return NetInt64::GetSize();			// 64 bit int (8 bytes)
	case Float: return NetFloat::GetSize();			// 32 bit float (4 bytes)
	case Point: return NetPoint::GetSize();			// Two 1 byte values for (x,y)
	case Entity: return NetEntityId::GetSize();		// 32 bit int (4 bytes)
	case Direction: return NetDirection::GetSize();	// 1 byte (0..7)
	case Player: return NetPlayer::GetSize();		// 1 byte (0..7)
	case Team: return NetTeam::GetSize();			// 1 byte (0..7)
	case Resource: return NetResource::GetSize();	// 1 byte
	case GamerTag: return NetGamerTag::GetSize();	// 32 byte string (16 wchars)
	case Xuid: return NetXuid::GetSize();			// 8 byte id
	case SessionId: return NetSessionId::GetSize();	// 8 byte id
	case XNKEY: return NetXNKEY::GetSize();			// 16 byte security key
	case Map: return NetMap::GetSize();				// 32 byte string (32 chars)
	case Address: return NetAddress::GetSize();		// 44 bytes = XNKID + XNADDR
	case RawData: return NetRawData::GetSize();		// 4KB or variable size?
	case ShipData: return NetShipData::GetSize();
	case String: return NetString::GetSize();
	default: ERROR( "Unhandled NetType" );
		return -1;
	}
}

class RawPacket : public ByteStream
{
public:

	RawPacket()
	{
	}

	RawPacket(const BasePacket& packet)
	{
		Write( &packet, packet.GetMemberList() );
	}

	NetMessage::Id GetId() const
	{
		if (GetSize() > 0)
		{
			byte msg = GetByte(0);
			return (NetMessage::Id)msg;
		}
		return NetMessage::Invalid;
	}

	bool IsTcp() const
	{
		return IsPacketTcp( GetId() );
	}

	// read from this RawPacket and initialize BasePacket
	void Read(BasePacket* packet, const NetType* memberList) const
	{
		if (memberList == NULL)
		{
			ERROR("Packet has NULL member list!\n");
			return;
		}
		unsigned offset = 0;
		NetMessage::Id msg = (NetMessage::Id)ReadByte(offset);
		if (msg == packet->GetId())
		{
			const ByteStream& stream = *this;
			for (const NetType* item = memberList; true; ++item)
			{
				unsigned ptr = unsigned(packet) + item->Offset;
				switch (item->Type)
				{
					case NetType::Bool:
						((NetBool*)ptr)->Read(stream,offset);
						break;
					case NetType::Byte:
						((NetByte*)ptr)->Read(stream,offset);
						break;
					case NetType::Short:
						((NetShort*)ptr)->Read(stream,offset);
						break;
					case NetType::Int:
						((NetInteger*)ptr)->Read(stream,offset);
						break;
					case NetType::Int64:
						((NetInt64*)ptr)->Read(stream,offset);
						break;
					case NetType::Float:
						((NetFloat*)ptr)->Read(stream,offset);
						break;
					case NetType::Resource:
						((NetResource*)ptr)->Read(stream,offset);
						break;
					case NetType::Entity:
						((NetEntityId*)ptr)->Read(stream,offset);
						break;
					case NetType::Direction:
						((NetDirection*)ptr)->Read(stream,offset);
						break;
					case NetType::Player:
						((NetPlayer*)ptr)->Read(stream,offset);
						break;
					case NetType::Team:
						((NetTeam*)ptr)->Read(stream,offset);
						break;
					case NetType::Point:
						((NetPoint*)ptr)->Read(stream,offset);
						break;
					case NetType::GamerTag:
						((NetGamerTag*)ptr)->Read(stream,offset);
						break;
					case NetType::Xuid:
						((NetXuid*)ptr)->Read(stream,offset);
						break;
					case NetType::SessionId:
						((NetSessionId*)ptr)->Read(stream,offset);
						break;
					case NetType::XNKEY:
						((NetXNKEY*)ptr)->Read(stream,offset);
						break;
					case NetType::Map:
						((NetMap*)ptr)->Read(stream,offset);
						break;
					case NetType::Address:
						((NetAddress*)ptr)->Read(stream,offset);
						break;
					case NetType::RawData:
						((NetRawData*)ptr)->Read(stream,offset);
						break;
					case NetType::ShipData:
						((NetShipData*)ptr)->Read(stream,offset);
						break;
					case NetType::String:
						((NetString*)ptr)->Read(stream, offset);
						break;
					case NetType::Void: // End of Member List
						return;
					default:
						ERROR("Invalid NetType for member = %s?", item->Name);
						break;
				}
			}
		}
		else
		{
			ERROR("wrong NetMessage value in packet?\n");
		}
	}

	// write into RawPacket from BasePacket
	void Write(const BasePacket* packet, const NetType* memberList)
	{
		if (memberList == NULL)
		{
			ERROR("Packet has NULL member list!\n");
			return;
		}
		NetMessage::Id msg = packet->GetId();
		WriteByte( msg );
		ByteStream& stream = *this;
		for (const NetType* item = memberList; true; ++item)
		{
			unsigned ptr = unsigned(packet) + item->Offset;
			switch (item->Type)
			{
				case NetType::Bool:
					((NetBool*)ptr)->Write(stream);
					break;
				case NetType::Byte:
					((NetByte*)ptr)->Write(stream);
					break;
				case NetType::Short:
					((NetShort*)ptr)->Write(stream);
					break;
				case NetType::Int:
					((NetInteger*)ptr)->Write(stream);
					break;
				case NetType::Int64:
					((NetInt64*)ptr)->Write(stream);
					break;
				case NetType::Float:
					((NetFloat*)ptr)->Write(stream);
					break;
				case NetType::Resource:
					((NetResource*)ptr)->Write(stream);
					break;
				case NetType::Entity:
					((NetEntityId*)ptr)->Write(stream);
					break;
				case NetType::Direction:
					((NetDirection*)ptr)->Write(stream);
					break;
				case NetType::Player:
					((NetPlayer*)ptr)->Write(stream);
					break;
				case NetType::Team:
					((NetTeam*)ptr)->Write(stream);
					break;
				case NetType::Point:
					((NetPoint*)ptr)->Write(stream);
					break;
				case NetType::GamerTag:
					((NetGamerTag*)ptr)->Write(stream);
					break;
				case NetType::Xuid:
					((NetXuid*)ptr)->Write(stream);
					break;
				case NetType::SessionId:
					((NetSessionId*)ptr)->Write(stream);
					break;
				case NetType::XNKEY:
					((NetXNKEY*)ptr)->Write(stream);
					break;
				case NetType::Map:
					((NetMap*)ptr)->Write(stream);
					break;
				case NetType::Address:
					((NetAddress*)ptr)->Write(stream);
					break;
				case NetType::RawData:
					((NetRawData*)ptr)->Write(stream);
					break;
				case NetType::ShipData:
					((NetShipData*)ptr)->Write(stream);
					break;
				case NetType::String:
					((NetString*)ptr)->Write(stream);
					break;
				case NetType::Void: // End of Member List
				{
#ifdef _DEBUG
					unsigned actual = this->GetSize();
					unsigned expected = GetPacketSize( msg );
					ASSERT_MESSAGE(actual == expected, "Packet size is wrong?\n");
#endif
					return;
				}
				default:
					ERROR("Invalid NetType for member = %s?", item->Name);
					break;
			}
		}
	}
};

//-----------------------------------------------------------------------------

// VDP Packets don't inherit from BasePacket since they need to be in a
// different format and can be sent p2p instead of only client-server
class VDPPacket
{
public:
	VDPPacket( const BYTE *buffer, int bufferSize )
	{
		m_packetData.WriteBlock( buffer, bufferSize );
	}

	VDPPacket( const BYTE *gameData, unsigned short gameDataSize, const BYTE *voiceData, unsigned short voiceDataSize )
	{
		// VDP packets are in the format
		// 2 bytes - Game Data count
		// x bytes - Raw Game Data
		// x bytes - Voice Data

		// Use WriteBlock for this short because this value needs to remain in Big Endian
		m_packetData.WriteBlock( &gameDataSize, 2 );

		m_packetData.WriteBlock( gameData, gameDataSize );
		m_packetData.WriteBlock( voiceData, voiceDataSize );
	}

	const BYTE* GetGameData() const
	{
		const BYTE *game_data = NULL;
		// We can't call GetGameDataSize because we need to know if there's a malformed packet
		int raw_size = GetRawDataSize();
		int game_data_size = *(unsigned short*)m_packetData.GetData();
		// Check to make sure game data is never more then the entire packet
		if( (raw_size < 2) || (game_data_size > (raw_size - 2)) )
		{
			ERROR( "Poorly formed VDP packet!" );
			game_data_size = 0;
		}
		if( game_data_size > 0 )
		{
			game_data = m_packetData.GetData() + 2;
		}
		return game_data;
	}
	
	int GetGameDataSize() const
	{
		int raw_size = GetRawDataSize();
		int game_data_size = *(unsigned short*)m_packetData.GetData();
		// Check to make sure game data is never more then the entire packet
		if( (raw_size < 2) || (game_data_size > (raw_size - 2)) )
		{
			ERROR( "Poorly formed VDP packet!" );
			game_data_size = 0;
		}
		return game_data_size;
	}

	const BYTE* GetVoiceData() const
	{
		const BYTE *voice_data = NULL;
		// We can't call GetVoiceDataSize because we need to know if the packet is malformed
		int raw_size = GetRawDataSize();
		int voice_data_size = raw_size - sizeof(GVSource);

//		int game_data_size = *(unsigned short*)m_packetData.GetData();
//		int voice_data_size = raw_size - (game_data_size + 2);
		if( (voice_data_size < 0) || (voice_data_size > (raw_size - sizeof(GVSource))) )
		{
			ERROR( "Poorly formed VDP packet!" );
			voice_data_size = 0;
		}
		else
		{
			voice_data = m_packetData.GetData() + sizeof(GVSource);
		}
		return voice_data;
	}

	int GetVoiceDataSize() const
	{
		// voice data is everything that isn't the 2 byte header or game data
		int raw_size = GetRawDataSize();
		//int game_data_size = *(unsigned short*)m_packetData.GetData();
		int voice_data_size = raw_size - sizeof(GVSource);
		if ( (voice_data_size < 0) || (voice_data_size > (raw_size - sizeof(GVSource) ) ) )
		{
			ERROR( "Poorly formed VDP packet!" );
			voice_data_size = 0;
		}
		return voice_data_size;
	}

	const byte* GetRawData() const
	{
		if (m_packetData.GetSize() > 0)
		{
			return &m_packetData.GetData()[0];
		}
		return NULL;
	}

	int GetRawDataSize() const
	{
		int size = m_packetData.GetSize();
		ASSERT( size >= 2 );
		return size;
	}


private:
	ByteStream m_packetData;
};

//-----------------------------------------------------------------------------

inline void BasePacket::Write(RawPacket& packet) const
{
	packet.Write(this, GetMemberList());
}
inline void BasePacket::Read(const RawPacket& packet)
{
	packet.Read(this, GetMemberList());
}
