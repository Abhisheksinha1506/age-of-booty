#pragma once


// Handy define for looping over each of the six hex directions
#define ForEachHexDirection( VAR )\
	for(Hex::Direction VAR = Hex::DirectionEnum::FirstDirection;\
		VAR < Hex::DirectionEnum::LastDirection;\
		VAR = (Hex::Direction)( VAR + 1 ) )\


struct Hex
{
public: // Public Enums =======================================================
    struct DirectionEnum
    {
        enum Enum
        {
            Invalid,
            North,
            NorthWest,
            SouthWest,
            South,
            SouthEast,
            NorthEast,
            // hybrid directions
            East,
            West,

            // Constants for when someone loops over each of the six hex directions
            FirstDirection = North,
            LastDirection = NorthEast + 1,
        };
    };

typedef DirectionEnum::Enum Direction;

public: // Public static functions ============================================

	static Direction RandomDirection();

    static Point Add( Point pos, Direction dir );

	// return tile-wise distance between two points
	static int Distance( const Point& start, const Point& goal );

	// return (true) if positions are next to each other
	static bool IsAdjacent( const Point& start, const Point& goal );

	static byte ToBit(Hex::Direction find);

	static Hex::Direction ToDirection(int dir);
	static int ToInt(Hex::Direction dir);
};

//=============================================================================

class HexDirectionList : public std::vector<Hex::Direction>
{
public:
	byte ToBits();
	void FromBits( byte bits );
};

//=============================================================================
// Inline implementation
//=============================================================================

// convert HexAngle value used by BaseEntity
inline Hex::Direction HexAngleToDirection( int hexAngle )
{
	int dir = ((hexAngle+9)%6);
	return Hex::Direction(dir+1);
}
