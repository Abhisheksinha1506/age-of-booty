#include "stdafx.h"
#include "Curve.h"

void CurveKeyCollection::Add( CurveKey key )
{
	int index = 0;
	while( (index < (int)m_keys.size()) && (key.Position > m_keys[index].Position) )
	{
		index++;
	}
	m_keys.insert( m_keys.begin() + index, key );

	AutoComputeTangents();
}

void CurveKeyCollection::AutoComputeTangents()
{
	int count = (int)m_keys.size();
	if( count == 0 )
		return;

	m_keys[0].TangentIn = 0.0f;
	m_keys[count - 1].TangentOut = 0.0f;

	if( count == 1 )	// If there's only one key, all tangents have been set up
		return;

	m_keys[0].TangentOut = (m_keys[1].Position - m_keys[0].Position) *
		(m_keys[1].Value - m_keys[0].Value) / (m_keys[1].Position - m_keys[0].Position);
	m_keys[count - 1].TangentIn = (m_keys[count-1].Position - m_keys[count-2].Position) *
		(m_keys[count-1].Value - m_keys[count-2].Value) / (m_keys[count-1].Position - m_keys[count-2].Position);

	for( int i = 1; (i+1) < count; i++ )
	{
		float slope = (m_keys[i+1].Value - m_keys[i-1].Value) / (m_keys[i+1].Position - m_keys[i-1].Position);
		m_keys[i].TangentIn = (m_keys[i].Position - m_keys[i - 1].Position) * slope;
		m_keys[i].TangentOut = (m_keys[i + 1].Position - m_keys[i].Position) * slope;
	}
}

//-----------------------------------------------------------------------------

float Curve::Evaluate( float position ) const
{
	if( Keys.Count() == 0 )
		return 0.0f;			// No Keys give a flat 0 curve
	else if( (Keys.Count() == 1) || (position <= Keys[0].Position) )
		return Keys[0].Value;	// One key or position before curve returns first value
	else if( position >= Keys[Keys.Count() - 1].Position )
		return Keys[Keys.Count() - 1].Value;	// position after curve returns last value

	int index = 0;
	while( ((index + 1) < Keys.Count()) && (position > Keys[index + 1].Position) )
	{
		index++;
	}
	float t = 0.0f;
	t = (position - Keys[index].Position) / (Keys[index + 1].Position - Keys[index].Position);
	float t2 = t * t;
	float t3 = t2 * t;

	// Reference: http://en.wikipedia.org/wiki/Cubic_Hermite_spline
	float p0 = Keys[index].Value;
	float p1 = Keys[index + 1].Value;
	// TODO: Set up tangents correctly
	float m0 = Keys[index].TangentOut;
	float m1 = Keys[index + 1].TangentIn;

	float h00 = 2*t3 - 3*t2 + 1;
	float h01 = -2*t3 + 3*t2;
	float h10 = t3 - 2*t2 + t;
	float h11 = t3 - t2;

	float value = h00*p0 + h01*p1 + h10*m0 + h11*m1;
	return value;
}
