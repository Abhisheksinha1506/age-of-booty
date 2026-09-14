#pragma once
#include "Map.h"

//-----------------------------------------------------------------------------
// MapMarker - utility class for marking map locations
//-----------------------------------------------------------------------------

class MapMarker
{
public:
	MapMarker()
	{
		Clear();
	}
	void Clear()
	{
		ZeroMemory(m_marks, sizeof(m_marks));
	}
	int Index(const Point& pos)
	{
		if ((unsigned)pos.X < Map::MAX_COORDINATE && (unsigned)pos.Y < Map::MAX_COORDINATE)
		{
			return pos.X + pos.Y*Map::MAX_COORDINATE;
		}
		return -1;
	}
	bool Get(const Point& pos)
	{
		int index = Index(pos);
		if (index != -1)
		{
			return m_marks[index];
		}
		return false;
	}
	void Set(const Point& pos, bool value)
	{
		int index = Index(pos);
		if (index != -1)
		{
			m_marks[index] = value;
		}
	}
	void FillRadius(const Point& pos, int radius)
	{
		ASSERT(radius >= 0);
		static Hex::Direction r1[] =
		{
			Hex::DirectionEnum::North,
			Hex::DirectionEnum::SouthEast,
			Hex::DirectionEnum::South,
			Hex::DirectionEnum::SouthWest,
			Hex::DirectionEnum::NorthWest,
			Hex::DirectionEnum::North,
			Hex::DirectionEnum::Invalid
		};
		static Hex::Direction r2[] =
		{
			Hex::DirectionEnum::North,
			Hex::DirectionEnum::North,
			Hex::DirectionEnum::SouthEast,
			Hex::DirectionEnum::South,
			Hex::DirectionEnum::NorthEast,
			Hex::DirectionEnum::South,
			Hex::DirectionEnum::SouthWest,
			Hex::DirectionEnum::SouthEast,
			Hex::DirectionEnum::SouthWest,
			Hex::DirectionEnum::NorthWest,
			Hex::DirectionEnum::South,
			Hex::DirectionEnum::NorthWest,
			Hex::DirectionEnum::North,
			Hex::DirectionEnum::SouthWest,
			Hex::DirectionEnum::North,
			Hex::DirectionEnum::NorthEast,
			Hex::DirectionEnum::NorthWest,
			Hex::DirectionEnum::NorthEast,
			Hex::DirectionEnum::Invalid
		};
		Set(pos,true);
		Hex::Direction* path = NULL;
		switch (radius)
		{
		case 0: break;
		case 1: path = r1; break;
		case 2: path = r2; break;
		default:
			ERROR("radius not supported");
			break;
		}
		if (path != NULL)
		{
			Point spot = pos;
			for (; *path != Hex::DirectionEnum::Invalid; ++path)
			{
				spot = Hex::Add(spot, *path);
				Set(spot,true);
			}
		}
	}
private:
	bool m_marks[ Map::MAX_COORDINATE*Map::MAX_COORDINATE ];
};
