#pragma once
#include "World.h"

struct PortFinder
{
public:

	static const int MaxPorts = 6;

	PortFinder()
	{
		m_count = 0;
	}

	static void GetDiagonals (const Hex::Direction dir, Hex::Direction& dir1, Hex::Direction& dir2)
	{
		switch (dir)
		{
		case Hex::DirectionEnum::South:
			dir1 = Hex::DirectionEnum::SouthWest;
			dir2 = Hex::DirectionEnum::SouthEast;
			break;
		case Hex::DirectionEnum::SouthEast:
			dir1 = Hex::DirectionEnum::South;
			dir2 = Hex::DirectionEnum::NorthEast;
			break;
		case Hex::DirectionEnum::NorthEast:
			dir1 = Hex::DirectionEnum::North;
			dir2 = Hex::DirectionEnum::SouthEast;
			break;
		case Hex::DirectionEnum::North:
			dir1 = Hex::DirectionEnum::NorthWest;
			dir2 = Hex::DirectionEnum::NorthEast;
			break;
		case Hex::DirectionEnum::NorthWest:
			dir1 = Hex::DirectionEnum::North;
			dir2 = Hex::DirectionEnum::SouthWest;
			break;
		case Hex::DirectionEnum::SouthWest:
			dir1 = Hex::DirectionEnum::NorthWest;
			dir2 = Hex::DirectionEnum::South;
			break;
		default:
			dir1 = Hex::DirectionEnum::Invalid;
			dir2 = Hex::DirectionEnum::Invalid;
			break;
		}
	}

	int Find(BaseEntity* entity)
	{
		m_count = 0;
		if (entity != NULL)
		{
			if (entity->GetTile()->GetType() == Tile::BASE)
			{
				int hexAngle = entity->GetHexAngle();

				Hex::Direction dir0 = HexAngleToDirection( hexAngle );
				Hex::Direction dir1;
				Hex::Direction dir2;
				GetDiagonals(dir0, dir1, dir2);

				Point a = Hex::Add( entity->GetHexPosition(), dir0 );
				Point b = Hex::Add( a, dir0 );
				Point c = Hex::Add( a, dir1 );
				Point d = Hex::Add( a, dir2 );

				Add( a );
				Add( b );
				Add( c );
				Add( d );
			}
			else
			{
				Point center = entity->GetHexPosition();
				ForEachHexDirection(dir)
				{
					Point port = Hex::Add( center, dir );
					if (World.IsSailable(port))
					{
						Add( port );
					}
				}
			}
		}
		return m_count;
	}

	void Add(Point port)
	{
		if (m_count < MaxPorts)
		{
			m_list[ m_count++ ] = port;
		}
	}

	unsigned NumPorts()
	{
		return m_count;
	}
	Point* GetPorts()
	{
		return m_list;
	}
	Point Get(int index)
	{
		ASSERT( unsigned(index) < m_count );
		return m_list[ index ];
	}

	bool Contains(Point pos) const
	{
		for (unsigned i=0; i<m_count; ++i)
		{
			if (m_list[i] == pos)
			{
				return true;
			}
		}
		return false;
	}

public:

	unsigned m_count;
	Point m_list[ MaxPorts ];
};
