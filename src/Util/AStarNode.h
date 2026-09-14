#pragma once
#include "World\Map.h" // MAX_COORDINATE

typedef int WeightType; // 10 => 1.0f (comparing integers is faster than floats on most processors)

//-----------------------------------------------------------------------------
// Revised AStarNode structure
//-----------------------------------------------------------------------------

struct BNode
{
	byte MapX;
	byte MapY;
	bool Sailable; // byte
	bool Visited;  // byte ( Lookup table with entires for any hex we've already looked at )
	WeightType MovementCost; // how costly is this hex to move into (calculated in pre-pass and not changed during search)
	WeightType CurrentCost; // accumulated weight for best path to point
	WeightType EstimatedTotalCost; // sum of current cost and estimate of remaining cost
	BNode* Parent;
#if 0
	// Todo: pre-build adjacency info to avoid Hex::Add() and Map.InBounds() calls?
	// Array = N,NE,SE,S,SW,NW
	short HexIndex[6]; // short => index into NodeBuffer for adjacent hex or -1 for not sailable.
#endif
};

//-----------------------------------------------------------------------------

struct BNodeBuffer
{
public:
	BNodeBuffer()
	{
		m_buffer = NULL;
		Alloc();
		Clear();
	}
	~BNodeBuffer()
	{
		Free();
	}
	unsigned Size()
	{
		return Map::MAX_COORDINATE*Map::MAX_COORDINATE*sizeof(BNode);
	}
	void Alloc()
	{
		ASSERT(m_buffer == NULL);
		unsigned bsize = Size();
		// Todo: calloc vs ZeroMemory?
		m_buffer = (BNode*)malloc( bsize );
	}
	void Clear()
	{
		ZeroMemory(m_buffer,Size());
	}
	void Free()
	{
		if (m_buffer != NULL)
		{
			::free(m_buffer);
			m_buffer = NULL;
		}
	}
	BNode* Index(int x, int y) // Assume (X,Y) is in bounds!
	{
		return m_buffer + (x) + (y)*Map::MAX_COORDINATE;
	}
private:
	BNode* m_buffer;
};
