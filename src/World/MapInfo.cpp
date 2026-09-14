#include "stdafx.h"
#include "MapInfo.h"

MapId MapId::Invalid; // default is invalid

//-----------------------------------------------------------------------------
// MapInfo
//-----------------------------------------------------------------------------

void MapInfo::BuildFilename(char result[MAX_PATH]) const
{
	sprintf(result,"maps\\%s", m_filename.c_str());
}

void MapInfo::SetFilename(const char* name)
{
	m_filename = name;
}

//-----------------------------------------------------------------------------

bool MapInfo::ThreadLoad( const void* buffer, unsigned bufferSize )
{
	bool result = false;

	// Set final MapId
	ASSERT(bufferSize > sizeof(MapHeader));
	unsigned header = CRC32(buffer,sizeof(MapHeader));
	unsigned id = CRC32(buffer,bufferSize);
	m_id.Init( header, id ); // two CRC-32 are approximately CRC-64

	BinaryReader file;
	file.Add( buffer, bufferSize );
	if (m_file.ReadBinary( file ))
	{
		// okay
		result = true;
	}
	else
	{
		ERROR("MapFile: failed to load %s?", m_filename.UnsafePointer());
		LoadFailed();
	}

	m_busy = false;

	return result;
}
