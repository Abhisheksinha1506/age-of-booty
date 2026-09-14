#include "stdafx.h"
#include "Hex.h"

//-----------------------------------------------------------------------------

Point Hex::Add( Point pos, Direction dir )
{
	Point result = pos;
	switch (dir)
	{
		case DirectionEnum::North:
			result.Y -= 1;
			break;
		case DirectionEnum::South:
			result.Y += 1;
			break;
		case DirectionEnum::NorthWest:
			result.X -= 1;
			if ((pos.X & 1) == 0)
			{
				result.Y -= 1;
			}
			break;
		case DirectionEnum::SouthWest:
			result.X -= 1;
			if ((pos.X & 1) != 0)
			{
				result.Y += 1;
			}
			break;
		case DirectionEnum::NorthEast:
			result.X += 1;
			if ((pos.X & 1) == 0)
			{
				result.Y -= 1;
			}
			break;
		case DirectionEnum::SouthEast:
			result.X += 1;
			if ((pos.X & 1) != 0)
			{
				result.Y += 1;
			}
			break;
		case DirectionEnum::West:
			result.X -= 1;
			break;
		case DirectionEnum::East:
			result.X += 1;
			break;
	}
	return result;
}

//-----------------------------------------------------------------------------

/*
	// HEX coordinate conversion from our grid-coords to the more natural
	// parallelogram shaped world. Axis in line with hexagon edges.
	// It is easier to calculate distances from the alternate coordinates.

	// Our grid coorindates
	//
	// 00    20
	//    10    30
	// 01    21
	//    11    31
	// 02    22
	//    12    32
	//
	// Alternate coordinate scheme
	//
	// 00    21
	//    11    32
	// 01    22
	//    12    33
	// 02    23
	//    13    34
	//

	#define TRANSX(tx,ty) (tx)
	#define TRANSY(tx,ty) (ty+(tx+1)/2)

	int x0 = TRANSX(start.X,start.Y);
	int y0 = TRANSY(start.X,start.Y);

	int x1 = TRANSX(goal.X,goal.Y);
	int y1 = TRANSY(goal.X,goal.Y);

	int dx = (x1 - x0);
	int dy = (y1 - y0);
*/

int Hex::Distance( const Point& start, const Point& goal )
{
	// Optimization of conversion to axis-aligned coordinates.
	int dx = goal.X - start.X;
	int dy = goal.Y - start.Y + (goal.X+1)/2 - (start.X+1)/2;

	// returns the max of the 3 values
	int dist = (abs(dx) + abs(dy) + abs(dx-dy))/2;
	return dist;
}

//-----------------------------------------------------------------------------

bool Hex::IsAdjacent( const Point& start, const Point& goal )
{
	int dist = Distance(start,goal);
	return (dist == 1);
}

//-----------------------------------------------------------------------------

byte Hex::ToBit(Hex::Direction find)
{
    byte bit = 1;
    ForEachHexDirection(dir)
    {
        if (dir == find)
        {
            return bit;
        }
        bit *= 2;
    }
    return 0;
}

//-----------------------------------------------------------------------------

byte HexDirectionList::ToBits()
{
    byte bits = 0;
    for (iterator it=begin(); it!=end(); ++it)
    {
		bits |= Hex::ToBit( *it );
    }
    return bits;
}

void HexDirectionList::FromBits(byte bits)
{
    clear();
    byte bit = 1;
    ForEachHexDirection(dir)
    {
        if (bit > bits)
        {
            break; // no more bits
        }
        if ((bits & bit) != 0)
        {
            push_back(dir);
        }
        bit *= 2;
    }
}

//-----------------------------------------------------------------------------

Hex::Direction Hex::RandomDirection()
{
	return Direction( Global.Random.Pick(1,6) );
}

//-----------------------------------------------------------------------------

Hex::Direction Hex::ToDirection(int dir)
{
	if (dir >= 0 && dir <= 6)
	{
		return Hex::Direction( dir );
	}
	return Hex::DirectionEnum::Invalid;
}

int Hex::ToInt(Hex::Direction dir)
{
	int num = (int)dir;
	if (num >= 0 && num <= 6)
	{
		return num;
	}
	return 0;
}

//-----------------------------------------------------------------------------
