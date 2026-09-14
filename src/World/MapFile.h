#pragma once
#include "Util\BinaryReader.h"
#include "Util\BinaryWriter.h"
#include "Util\String.h"

//-----------------------------------------------------------------------------

// Map chunk Id signatures
#define ID_HEADER		0xCA01
#define ID_SETTINGS		0xCA02
#define ID_TILES		0xCA03
#define ID_TOWNS		0xCA04
#define ID_LAIRS		0xCA05
#define ID_NAMES		0xCA06

struct MapChunk
{
protected:

	unsigned short m_id; // signature to identify file format
	unsigned short m_size; // number of data bytes following chunk header

public:

	void Init(unsigned short id, unsigned size)
	{
		m_id = id;
		SetSize(size);
	}

	void SetSize(unsigned size)
	{
		ASSERT(size < 65536);
		m_size = (unsigned short)size;
	}

	unsigned short Id()
	{
		return m_id;
	}
	unsigned short Size()
	{
		return m_size;
	}

	void Read( BinaryReader& input )
	{
		input.Get( m_id );
		input.Get( m_size );
	}
	void Write( BinaryWriter& out )
	{
		out.Put( m_id );
		out.Put( m_size );
	}
};

//-----------------------------------------------------------------------------

struct MapToken // aka Tile instance
{
	unsigned char m_tile;
	unsigned char m_angle;
	// no Read() or Write() functions -- all bytes, no endian issues
};

struct MapTown
{
	unsigned char m_posX;
	unsigned char m_posY;
	unsigned char m_angle;		// hex rotation (0..5)
	unsigned char m_upgrade;	// 0=plundered, 1=normal, 2=upgraded, 3=fully upgraded
	// Todo: reserve N values for user names?
	unsigned char m_name;		// index of pre-defined town names
	unsigned char m_unused[3];

	void Read(BinaryReader& input)
	{
		// all bytes, no endian issues
		input.Get( this, sizeof(*this) );
	}
	void Write( BinaryWriter& out )
	{
		// all bytes, no endian issues
		out.Put( this, sizeof(*this) );
	}
};

struct MapLair
{
	unsigned char m_posX;
	unsigned char m_posY;
	unsigned char m_angle;		// hex rotation (0..5)
	unsigned char m_unused;

	void Read(BinaryReader& input)
	{
		// all bytes, no endian issues
		input.Get( this, sizeof(*this) );
	}
	void Write( BinaryWriter& out )
	{
		// all bytes, no endian issues
		out.Put( this, sizeof(*this) );
	}
};

//-----------------------------------------------------------------------------

struct MapHeader
{
public:
	enum
	{
		MAXIMUM_DISPLAY_NAME_LENGTH= 32,
	};
	
private:

	unsigned char m_width;
	unsigned char m_height;

	unsigned char m_numTowns;
	unsigned char m_numLairs;

	// Todo: do we need to track which player created a map?
	unsigned m_unused;

	// display string for map
	WCHAR m_name[MAXIMUM_DISPLAY_NAME_LENGTH];

public:

	MapHeader()
	{
		m_width = 0;
		m_height = 0;
		m_numTowns = 0;
		m_numLairs = 0;
		m_unused = 0;
		memset(m_name, 0, sizeof(m_name));
	}

	const WCHAR* Name() const
	{
		return m_name;
	}

	unsigned Width() const
	{
		return m_width;
	}
	unsigned Height() const
	{
		return m_height;
	}

	unsigned NumTowns() const
	{
		return m_numTowns;
	}
	unsigned NumLairs() const
	{
		return m_numLairs;
	}

	static byte ToByte(unsigned num)
	{
		return num < 256 ? num : 255;
	}

	void SetSize (unsigned w, unsigned h)
	{
		ASSERT(w < 256);
		m_width = w;
		ASSERT(h < 256);
		m_height = h;
	}
	void SetNumTowns(unsigned num)
	{
		m_numTowns = ToByte(num);
	}
	void SetNumLairs(unsigned num)
	{
		m_numLairs = ToByte(num);
	}
	void SetName(const WCHAR* name)
	{
		StringCopy(m_name, countof(m_name), name);
	}

	void Read( BinaryReader& input )
	{
		// All bytes
		input.Get( m_width  );
		input.Get( m_height  );
		input.Get( m_numTowns  );
		input.Get( m_numLairs  );
		input.Get( m_unused  );
		// WCHAR's are endian sensitive!
		for (int i=0; i<countof(m_name); ++i)
		{
			input.Get( m_name[i] );
		}
	}

	void Write( BinaryWriter& out ) const
	{
		// All bytes
		out.Put( m_width );
		out.Put( m_height );
		out.Put( m_numTowns );
		out.Put( m_numLairs );
		out.Put( m_unused );
		// WCHAR's are endian sensitive!
		for (int i=0; i<countof(m_name); ++i)
		{
			out.Put( m_name[i] );
		}
	}
};

//-----------------------------------------------------------------------------

struct MapSetting
{
	enum IdType
	{
		// WARNING: do not rearrange or you invalidate all existing files!
		ID_INVALID,
		// Victory conditions
		ID_TOWN_POINTS = 0x10,	// number towns to win game
		ID_TIME_LIMIT,			// minutes 0..60 (0=infinite)
		ID_ALLOW_TIES,			// boolean (0=off, 1=on)
		// Starting ship
		ID_SPEED = 0x20,		// players start with (0..3) upgrades
		ID_ARMOR,				// (0..3)
		ID_CANNON,				// (0..3)
		// Starting resources
		ID_GOLD = 0x30,
		ID_RUM,
		ID_WOOD,
		__DEPRECATED__,
		// Random resources
		ID_CURSES = 0x40,		// 0=off, 25, 50, 75, 100% chance of create containing card
		ID_SPAWN_CRATES,		// number 0..N
		ID_SPAWN_VILLAGES,		// number 0..N
		ID_SPAWN_FRIGATES,		// number 0..N
		// Limits
		__DEPRECATED_2__ = 0x50,		// max resources a team can store (2..99)
		ID_SHIP_UPGRADES,		// number of upgrades a ship can purchase (0..9)
		ID_TOWN_UPGRADES,		// number of upgrades 0,1,2
		// Powerups
		ID_ALLOW_GHOSTSHIP = 0x60,	//boolean (0=off, 1=on)
		ID_ALLOW_POWDERKEG,			//boolean (0=off, 1=on)
		ID_ALLOW_WHIRLPOOL,			//boolean (0=off, 1=on)
		ID_ALLOW_PILFERY,			//boolean (0=off, 1=on)
		// Sky Texture
		ID_SKY_INDEX = 0x70,
	};

	unsigned short Id;
	unsigned short Value;

	void Read( BinaryReader& input )
	{
		// Endian safe read.
		input.Get( Id );
		input.Get( Value );
	}

	void Write( BinaryWriter& out ) const
	{
		// Endian safe write.
		out.Put( Id );
		out.Put( Value );
	}
};

struct MapSettingsTable
{
	std::vector<MapSetting> m_list;

	MapSettingsTable()
	{
	}

	unsigned Size() const
	{
		return (unsigned)m_list.size();
	}

	void Set (MapSetting::IdType id, int value)
	{
		ASSERT(value >= 0 && value <= 0x7FFF);
		ASSERT(id != MapSetting::ID_INVALID);
		for (unsigned i=0; i<m_list.size(); ++i)
		{
			if (m_list[i].Id == id)
			{
				m_list[i].Value = (unsigned short)value;
				return;
			}
		}
		MapSetting news;
		news.Id = id;
		news.Value = (unsigned short)value;
		m_list.push_back( news );
	}

	bool Read( BinaryReader& input )
	{
		if (input.HasBytes(4)) // unsigned int => num settings
		{
			unsigned count = input.Get32();
			if (input.HasBytes( count*(2+2) ))
			{
				for (unsigned i=0; i<count; ++i)
				{
					MapSetting item;
					item.Read( input );
					m_list.push_back( item );
				}
				return true;
			}
		}
		return false;
	}

	void Write( BinaryWriter& out ) const
	{
		unsigned count = Size();
		out.Put( count ); // 32-bits
		for (unsigned i=0; i<count; ++i)
		{
			const MapSetting& item = m_list[i];
			item.Write( out );
		}
	}
};

//-----------------------------------------------------------------------------

struct MapNameTable : MapChunk // Todo: dis-inherit!
{
	unsigned short m_numNames;
	WCHAR* m_buffer;
	unsigned m_bufferSize;

	MapNameTable()
	{
		MapChunk::Init( ID_NAMES, 0 ); // size is dynamic!
		m_numNames = 0;
		m_buffer = NULL;
		m_bufferSize = 0;
	}

	void Read( BinaryReader& input )
	{
		// TODO?
	}

	void Write( BinaryWriter& out )
	{
		BinaryWriter data;
		data.Put( m_numNames );
		data.Put( m_buffer, m_bufferSize );
		MapChunk::SetSize( data.Size() );
		out.Put( this, sizeof(MapChunk) );
		out.Put( data.Buffer(), data.Size() );
	}
};

//-----------------------------------------------------------------------------

class MapFile
{
public:

	static const int NameSize = 32;

	MapHeader m_header;
	MapSettingsTable m_settings;

	std::vector< MapToken > m_tileList;
	std::vector< MapTown > m_townList;
	std::vector< MapLair > m_lairList;

public:

	MapFile()
	{
	}
	~MapFile()
	{
	}

	void Write( BinaryWriter& out ) const
	{
		ASSERT(m_header.NumTowns() == m_townList.size());
		ASSERT(m_header.NumLairs() == m_lairList.size());

		int numTiles = m_header.Width() * m_header.Height();
		ASSERT(numTiles == m_tileList.size());

		MapChunk chunk;

		chunk.Init(ID_HEADER, sizeof(m_header));
		chunk.Write( out );
		m_header.Write( out );

		BinaryWriter data;
		m_settings.Write( data );
		chunk.Init( ID_SETTINGS, data.Size() );
		chunk.Write( out );
		out.Put( data.Buffer(), data.Size() );

		int dataSize = numTiles * sizeof(MapToken);
		if (dataSize > 0)
		{
			chunk.Init( ID_TILES, dataSize );
			chunk.Write( out );
			const MapToken* list = &m_tileList[0];
			out.Put( list, dataSize );
		}

		dataSize = (unsigned)m_townList.size() * sizeof(MapTown);
		if (dataSize > 0)
		{
			chunk.Init( ID_TOWNS, dataSize );
			chunk.Write( out );
			for (unsigned i=0; i<m_townList.size(); ++i)
			{
				const MapTown& town = m_townList[i];
				out.Put(&town,sizeof(town));
			}
		}

		dataSize = (unsigned)m_lairList.size() * sizeof(MapLair);
		if (dataSize > 0)
		{
			chunk.Init( ID_LAIRS, dataSize );
			chunk.Write( out );
			for (unsigned i=0; i<m_lairList.size(); ++i)
			{
				const MapLair& lair = m_lairList[i];
				out.Put(&lair,sizeof(lair));
			}
		}

		// Todo: names?
		dataSize = 0;
		if (dataSize > 0)
		{
			chunk.Init( ID_NAMES, dataSize );
			chunk.Write( out );
		}
	}

	bool ReadBinary( BinaryReader& input )
	{
		// read is not successful until valid header found
		bool ok = false;

		while (!input.IsEOF())
		{
			MapChunk chunk;
			unsigned id = input.Get16();
			unsigned size = input.Get16();
			chunk.Init( id, size );
			unsigned next = input.Offset() + chunk.Size();
			switch (chunk.Id())
			{
			case ID_HEADER:
				if (chunk.Size() == sizeof(MapHeader))
				{
					m_header.Read( input );
					ok = true;
				}
				else
				{
					ERROR("MapFile invalid header?\n");
					return false;
				}
				break;
			case ID_SETTINGS:
//				Debug::Print("CHUNK = Settings\n");
				if (m_settings.Read( input ))
				{
					// good
				}
				else
				{
					ERROR("MapFile invalid Settings list?\n");
					return false;
				}
				break;
			case ID_TILES:
//				Debug::Print("CHUNK = Tiles\n");
				{
					int count = m_header.Width() * m_header.Height();
					int expect = count * sizeof(MapToken);
					if (chunk.Size() == expect)
					{
						//m_tileList.reserve( count );
						m_tileList.resize(count);
						input.Get( &m_tileList[0], expect );
					}
					else
					{
						ERROR("MapFile invalid Tile list?\n");
						return false;
					}
				}
				break;
			case ID_TOWNS:
//				Debug::Print("CHUNK = Towns\n");
				{
					int count = m_header.NumTowns();
					int expect = count * sizeof(MapTown);
					if (chunk.Size() == expect)
					{
						m_townList.reserve( count );
						for (int i=0; i<count; ++i)
						{
							MapTown tmp;
							tmp.Read( input );
							m_townList.push_back( tmp );
						}
					}
					else
					{
						ERROR("MapFile invalid Town list?\n");
						return false;
					}
				}
				break;
			case ID_LAIRS:
//				Debug::Print("CHUNK = Lairs\n");
				{
					int count = m_header.NumLairs();
					int expect = count * sizeof(MapLair);
					if (chunk.Size() == expect)
					{
						m_lairList.reserve( count );
						for (int i=0; i<count; ++i)
						{
							MapLair tmp;
							tmp.Read( input );
							m_lairList.push_back( tmp );
						}
					}
					else
					{
						ERROR("MapFile invalid Lair list?\n");
						return false;
					}
				}
				break;
			case ID_NAMES:
//				Debug::Print("CHUNK = Names\n");
				input.Skip( chunk.Size() );
				break;
			default:
				ERROR("MapChunk: unknown id = %X (%d bytes)\n", chunk.Id(), chunk.Size());
				return false;
			}
			if (input.Offset() != next)
			{
				ERROR("chunk read failed?\n");
				return false;
			}
		}
		return ok;
	}
};