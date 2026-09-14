//-----------------------------------------------------------------------------
// Mirrors the C# class Microsoft.Xna.Framework.Curve
//-----------------------------------------------------------------------------
#pragma once

//-----------------------------------------------------------------------------

struct CurveKey
{
public:
	CurveKey();
	CurveKey( float position, float value );
	float Position;
	float Value;
	float TangentIn;
	float TangentOut;
};

inline CurveKey::CurveKey()
:Position(0), Value(0)
{
}

inline CurveKey::CurveKey( float position, float value )
:Position(position), Value(value)
{
}

//-----------------------------------------------------------------------------

class CurveKeyCollection
{
public:
	void Add( CurveKey key );
	int Count() const { return (int)m_keys.size(); }
	CurveKey& operator[](int index) { return m_keys[index]; }
	const CurveKey& operator[](int index) const { return m_keys[index]; }

private:
	void AutoComputeTangents();

private:
	std::vector<CurveKey> m_keys;
};

//-----------------------------------------------------------------------------

class Curve
{
public:
	float Evaluate( float time ) const;

public:
	CurveKeyCollection Keys;
};

//-----------------------------------------------------------------------------

class VibrationArchetype
{
public:
	Curve LowFreqMotor;
	Curve HighFreqMotor;
};

class VibrationCurve // Instance of a vibration event for a controller
{
public:
	VibrationCurve()
	{
		EnumValue = -1;
		m_archetype = NULL;
		m_timeOffset = 0.0f;
	}
	VibrationCurve( int vibeId, const VibrationArchetype* arch, float timeOffset )
	{
		EnumValue = vibeId;
		m_archetype = arch;
		m_timeOffset = timeOffset;
	}
	bool IsValue(int vibeId) const
	{
		return EnumValue == vibeId;
	}
	float SampleLowFreqMotor( float time )
	{
		return m_archetype->LowFreqMotor.Evaluate( time - m_timeOffset );
	}
	float SampleHighFreqMotor( float time )
	{
		return m_archetype->HighFreqMotor.Evaluate( time - m_timeOffset );
	}
	bool InRange( float time )
	{
		const Curve& HighFreqMotor = m_archetype->HighFreqMotor;
		const Curve& LowFreqMotor = m_archetype->LowFreqMotor;
		float t = time - m_timeOffset;
		bool low_in_range = false;
		if( LowFreqMotor.Keys.Count() > 0 )
		{
			low_in_range = t >= LowFreqMotor.Keys[0].Position;
			low_in_range &= t <= LowFreqMotor.Keys[LowFreqMotor.Keys.Count() - 1].Position;
		}
		bool high_in_range = false;
		if( m_archetype->HighFreqMotor.Keys.Count() > 0 )
		{
			high_in_range = t >= HighFreqMotor.Keys[0].Position;
			high_in_range &= t <= HighFreqMotor.Keys[HighFreqMotor.Keys.Count() - 1].Position;
		}
		return low_in_range || high_in_range;
	}

private:
	int EnumValue; // client will use their own enum for vibration event
	const VibrationArchetype* m_archetype;
	float m_timeOffset;
};

