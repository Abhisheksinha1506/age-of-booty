#pragma once

template <typename RandType> struct RandomGenerator
{
	RandType rnd;

	inline int Rand()
	{
		return rnd.Next();
	}

    void Randomize()
    {
		// Todo: xbox standard library doesn't have randomize() function?
        unsigned seed = GetTickCount();
        rnd.SetSeed( seed );
    }

	// Returns double-precision [ 0.0 .. 1.0 ]
    double NextDouble()
    {
        int r = Rand();
        return float(r) / (float)RAND_MAX;
    }

	// Returns single-precision [ 0.0f .. 1.0f ]
    float NextFloat()
    {
        int r = Rand();
        return float(r) / (float)RAND_MAX;
    }

	// Returns single-precision [ 0.0f .. max ]
	float NextFloat(float max_inclusive)
	{
		return NextFloat() * max_inclusive;
	}

	// Returns single-precision [ min .. max ]
	float NextFloat(float min_inclusive, float max_inclusive)
	{
		return min_inclusive + (NextFloat() * (max_inclusive - min_inclusive));
	}

    // Returns an integer in the range of [0..range-1]
    int Next(int range)
    {
        if (range > 1)
        {
			ASSERT_MESSAGE(range < RAND_MAX, "there would be numeric gaps for higher ranges?");
			int result = Rand() * range / (RAND_MAX + 1); 
			return result;
        }
        return 0;
    }

    // Returns an integer in the range of [min..max)
    int Next(int min_inclusive, int max_exclusive)
    {
		assert(min_inclusive <= max_exclusive);
        return min_inclusive + Next( max_exclusive - min_inclusive );
    }

    // Returns an integer in the range of [min..max]
    int Pick(int min_inclusive, int max_inclusive)
    {
		assert(min_inclusive <= max_inclusive);
        return min_inclusive + Next( max_inclusive - min_inclusive + 1 );
    }
};

//-----------------------------------------------------------------------------
// StandardRand
// == uses standard library random number generator
// == rand() is a singleton shared by all callers
//-----------------------------------------------------------------------------

struct StandardRand
{
	void SetSeed(unsigned seed)
	{
		srand(seed);
	}
	int Next()
	{
		return rand();
	}
};

//-----------------------------------------------------------------------------
// CustomRand
// == self-contained state for pseudo-random number generator
// == useful for systems that want a controlled sequence of numbers
//-----------------------------------------------------------------------------

class CustomRand
{
public:
	CustomRand()
	{
		oldValue = 1968;
	}
	void SetSeed(unsigned seed)
	{
		oldValue = seed;
	}
	int Next()
	{
		// Magic numbers from std-lib algorithm.
		int value = (oldValue * 214013) + 2531011;
		oldValue = value;
		return (value >> 16) & 0x7FFF;
	}
private:
	int oldValue;
};
