#pragma once


// Structure to encapsulate 2d integer coordinates
struct Point
{
public: // Public member functions ============================================
	Point();
	Point( short x, short y );
	Point( const Point &p );

	inline bool operator == ( const Point &other ) const
	{
		//return (X == other.X) && (Y == other.Y);
		return *(int*)this == *(int*)&other;
	}

	inline bool operator != ( const Point &other ) const
	{
		//return (X != other.X) || (Y != other.Y);
		return *(int*)this != *(int*)&other;
	}

	inline bool Equals(const Point& other) const
	{
		// return *this == other;
		assert( sizeof(Point) == sizeof(int) );
		return *(int*)this == *(int*)&other;
	}

public: // Public member variables ============================================

	// Optimized to fit in 32-bits
	short X;
	short Y;

public: // Public constants ===================================================
	static const Point One;		// (1, 1)
	static const Point Zero;	// (0, 0)
	static const Point Invalid;	// (-1, -1)
};


// Point class implementation
inline Point::Point()
	:X(0), Y(0)
{
}


inline Point::Point(short x, short y)
	:X(x), Y(y)
{
}


inline Point::Point( const Point &p )
	:X(p.X), Y(p.Y)
{
}
