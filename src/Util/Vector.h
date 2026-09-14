#pragma once

//-----------------------------------------------------------------------------

#include <d3dx9.h>

struct Vector2 : public D3DXVECTOR2
{
	Vector2 ()
	{
	}
	Vector2 (float xx, float yy)
	{
		x = xx;
		y = yy;
	}
	Vector2 (D3DXVECTOR2 vec)
	{
		x = vec.x;
		y = vec.y;
	}
	float Length()
	{
		return D3DXVec2Length(this);
	}
	float LengthSquared()
	{
		float sum2 = x*x + y*y;
		return sum2;
	}

public: // Public constants
	static const Vector2 One;		// (1, 1)
	static const Vector2 Zero;		// (0, 0)
};

//-----------------------------------------------------------------------------

// TODO: Is there a performance hit do implementing Vector3 this way?
struct Vector3 : public D3DXVECTOR3
{
public:
	Vector3();
	Vector3(const float*);
	Vector3(const Vector3 &v);
	Vector3(float _x, float _y, float _z);
	Vector3(const D3DXVECTOR3 &v);

	void Normalize();
	float Length();
	float LengthSquared()
	{
		return x*x + y*y + z*z;
	}

public: // Public constants
	static const Vector3 One;		// (1, 1, 1)
	static const Vector3 Zero;		// (0, 0, 0)
	static const Vector3 UnitX;		// (1, 0 ,0)
	static const Vector3 UnitY;		// (0, 1, 0)
	static const Vector3 UnitZ;		// (0, 0, 1)
	static const Vector3 Up;		// (0, 1, 0)
	static const Vector3 Down;		// (0, -1, 0)
	static const Vector3 Left;		// (-1, 0, 0)
	static const Vector3 Right;		// (1, 0, 0)
	static const Vector3 Forward;	// (0, 0, -1)
	static const Vector3 Backward;	// (0, 0, 1)
};

//=============================================================================
// Inline implementation
//=============================================================================

inline Vector3::Vector3()
:D3DXVECTOR3()
{
}

inline Vector3::Vector3(const float *f)
:D3DXVECTOR3(f)
{
}

inline Vector3::Vector3(const Vector3 &v)
:D3DXVECTOR3(v)
{
}

inline Vector3::Vector3(float _x, float _y, float _z)
:D3DXVECTOR3(_x, _y, _z)
{
}

inline Vector3::Vector3(const D3DXVECTOR3 &v)
:D3DXVECTOR3(v)
{
}

inline void Vector3::Normalize()
{
	D3DXVec3Normalize( this, this );
}

inline float Vector3::Length()
{
	return D3DXVec3Length( this );
}

//-----------------------------------------------------------------------------

struct Vector4 : D3DXVECTOR4
{
	Vector4 ()
	{
	}
	Vector4 (float x, float y, float z)
	{
		Set(x,y,z,0);
	}
	Vector4 (float x, float y, float z, float w)
	{
		Set(x,y,z,w);
	}
	Vector4 (Vector3 color, float alpha)
	{
		Set(color.x,color.y,color.z,alpha);
	}
	Vector4 ( const D3DXVECTOR4 & vec )
	{
		Set(vec.x, vec.y, vec.z, vec.w);
	}

	inline void Set (float xx, float yy, float zz, float ww)
	{
		x = xx;
		y = yy;
		z = zz;
		w = ww;
		//*(XMVECTOR*)this = XMVectorSet(xx,yy,zz,ww);
	}

	Vector3 ToVector3() const
	{
		return Vector3(x,y,z);
	}

	void SetAbsoluteValues()
	{
		Set(fabs(x),fabs(y),fabs(z),fabs(w));
	}

	float GetMaxComponent()
	{
		float b1 = Math::Max(x,y);
		float b2 = Math::Max(z,w);
		return Math::Max(b1,b2);
	}

	bool Equals (Vector4 vec, float tol=0.0001f)
	{
		Vector4 delta( vec.x-x, vec.y-y, vec.z-z, vec.w-w );
		delta.SetAbsoluteValues();
		float big_diff = delta.GetMaxComponent();
		return big_diff <= tol;
	}

	float Length()
	{
		//return XMVector4Length(*this).x;
		return sqrt(x*x+y*y+z*z+w*w);
	}
	float LengthSquared()
	{
		//return XMVector4LengthSq(*this).x;
		return x*x+y*y+z*z+w*w;
	}
	void Normalize()
	{
		//*(XMVECTOR*)this = XMVector4Normalize(*this);
		float l = Length();
		if ( l > FLT_EPSILON )
		{
			float inv_l = 1.0f / l;
			x *= inv_l;
			y *= inv_l;
			z *= inv_l;
			w *= inv_l;
		}
	}

	static float Dot (Vector4 a, Vector4 b)
	{
		//XMVECTOR v = XMVector4Dot(a,b);
		//return v.x;
		return a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w;
	}
	static Vector4 Cross (Vector4 a, Vector4 b)
	{
		float x = a.y*b.z - a.z*b.y;
		float y = a.z*b.x - a.x*b.z;
		float z = a.x*b.y - a.y*b.x;
		return Vector4( x, y, z, 1.0f );

		//return XMVector3Cross(a,b); // using Vector3 to ignore the 4th vector component
	}

	static Vector4 Lerp (Vector4 a, Vector4 b, float t)
	{
		Vector4 result;
		result.x = Math::Lerp(a.x,b.x,t);
		result.y = Math::Lerp(a.y,b.y,t);
		result.z = Math::Lerp(a.z,b.z,t);
		result.w = Math::Lerp(a.w,b.w,t);
		return result;
	}

	static Vector4 Transform(Vector4 vec, D3DXMATRIX matrix)
	{
		//return XMVector4Transform(vec,matrix);
		Vector4 result;
		D3DXVec4Transform(&result, &vec, &matrix);
		return result;
	}

	static const Vector4 Zero;		// (0, 0, 0, 0)
	static const Vector4 Up;		// (0, 1, 0, 0)
	static const Vector4 UnitX;		// (1, 0, 0, 0)
	static const Vector4 UnitY;		// (0, 1, 0, 0)
	static const Vector4 UnitZ;		// (0, 0, 1, 0)

	Vector4 operator = (const D3DXVECTOR4 & vec)
	{
		x = vec.x;
		y = vec.y;
		z = vec.z;
		w = vec.w;

		return *this;
	}

	friend Vector4 operator * ( const Vector4 & v1, const Vector4 & v2 )
	{
		return Vector4( v1.x*v2.x, v1.y*v2.y, v1.z*v2.z, v1.w*v2.w );
	}

	Vector4 operator *= ( const Vector4 & v )
	{
		x *= v.x;
		y *= v.y;
		z *= v.z;
		w *= v.w;
		return *this;
	}

	Vector4 operator *= ( float s )
	{
		x *= s;
		y *= s;
		z *= s;
		w *= s;
		return *this;
	}
};

#include <xmmintrin.h>

typedef __m128 XVECTOR;

#define SSE_INTRINSICS

typedef Vector2 XMFLOAT2;
typedef Vector3 XMFLOAT3;
typedef Vector4 XMFLOAT4;
typedef Vector4 XMFLOAT4A;
typedef Vector4 XMVECTOR;

inline XMVECTOR XMVectorZero(void)
{
	return XMVECTOR(0.0f, 0.0f, 0.0f, 0.0f);
}

inline XMVECTOR XMVectorSet( float x, float y, float z, float w )
{
	return XMVECTOR( x, y, z, w );
}

inline XMVECTOR XMQuaternionIdentity(void)
{
	return XMVECTOR( 0.0f, 0.0f, 0.0f, 1.0f );
}

inline XMVECTOR XMLoadFloat2( const XMFLOAT2 * f )
{
	return XMVECTOR( f->x, f->y, 0.0f, 0.0f );
}

inline void XMStoreFloat2( XMFLOAT2 * f, const XMVECTOR & v )
{
	f->x = v.x;
	f->y = v.y;
}

inline void XMStoreFloat3( XMFLOAT3 * f, const XMVECTOR & v )
{
	f->x = v.x;
	f->y = v.y;
	f->z = v.z;
}

inline XMVECTOR XMLoadFloat3( const XMFLOAT3 * f )
{
	return XMVECTOR( f->x, f->y, f->z, 0.0f );
}

inline void XMStoreFloat4( XMFLOAT4 * f, const XMVECTOR & v )
{
	f->x = v.x;
	f->y = v.y;
	f->z = v.z;
	f->w = v.w;
}

inline XMVECTOR XMLoadFloat4( const XMFLOAT4 * f )
{
	return XMVECTOR( f->x, f->y, f->z, f->w );
}

inline void XMStoreFloat4A( XMFLOAT4A * f, const XMVECTOR & v )
{
	XMStoreFloat4( f, v );
}

inline XMVECTOR XMLoadFloat4A( const XMFLOAT4A * f )
{
	return XMLoadFloat4( f );
}

inline XMVECTOR XMVectorSwizzle( const XMVECTOR & vec, int cx, int cy, int cz, int cw )
{
	int c[4] = { vec.x, vec.y, vec.z, vec.w };
	return XMVECTOR( c[cx], c[cy], c[cz], c[cw] );
}

inline XMVECTOR XMVector3Normalize( const XMVECTOR& vec )
{
	XMVECTOR result = vec;
	result.Normalize();
	return result;
}

inline XMVECTOR XMVector3Cross( const XMVECTOR & v1, const XMVECTOR & v2 )
{
	float a = v1.y*v2.z - v1.z*v2.y;
	float b = v1.z*v2.x - v1.x*v2.z;
	float c = v1.x*v2.y - v1.y*v2.x;
	return XMVECTOR( a, b, c, 1.0f );
}

inline XMVECTOR XMVectorMinimize( const XMVECTOR & v, const XMVECTOR & vMin )
{
	return XMVECTOR( __min( v.x, vMin.x), __min(v.y, vMin.y), __min(v.z, vMin.z), __min(v.w, vMin.w) );
}
inline XMVECTOR XMVectorMaximize( const XMVECTOR & v, const XMVECTOR & vMax )
{
	return XMVECTOR( __max( v.x, vMax.x), __max(v.y, vMax.y), __max(v.z, vMax.z), __max(v.w, vMax.w) );	
}
inline XMVECTOR XMVectorClamp( const XMVECTOR & v, const XMVECTOR & low, const XMVECTOR & hi )
{
	XMVECTOR result;
	result.x = __max( low.x, __min( v.x, hi.x ) );
	result.y = __max( low.y, __min( v.y, hi.y ) );
	result.z = __max( low.z, __min( v.z, hi.z ) );
	result.w = __max( low.w, __min( v.w, hi.w ) );
	return result;
}

inline XMVECTOR XMVectorReplicate( float f )
{
	return XMVECTOR( f, f, f, f );
}  

inline XMVECTOR XMVector3Length( const XMVECTOR & v )
{
	return XMVECTOR( sqrtf( v.x*v.x+v.y*v.y+v.z*v.z ), 0.0f, 0.0f, 0.0f );
}

inline XMVECTOR XMVector3LengthSq( const XMVECTOR & v )
{
	return XMVECTOR( v.x*v.x+v.y*v.y+v.z*v.z, 0.0f, 0.0f, 0.0f );
}

inline bool XMVector3Equal( const XMVECTOR & a, const XMVECTOR & b )
{
// tolerance?
	return ( a == b );
}

inline XMVECTOR XMVector4Length( XMVECTOR & v )
{
	return XMVECTOR(v.Length(), 0.0f, 0.0f, 0.0f );
}

inline XMVECTOR XMVectorAdd( const XMVECTOR & a, const XMVECTOR & b )
{
	return a + b;
}

inline XMVECTOR XMVectorScale( const XMVECTOR & v, float s )
{
	return s * v;
}

inline XMVECTOR XMVectorSubtract( const XMVECTOR & a, const XMVECTOR & b )
{
	return a - b;
}

inline XMVECTOR XMVector3Orthogonal( const XMVECTOR & v )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return XMVectorZero();
}

inline void XMVectorSinCos( XMVECTOR * vSin, XMVECTOR * vCos, const XMVECTOR & v )
{
	vSin->x = sinf(v.x);
	vSin->y = sinf(v.y);
	vSin->z = sinf(v.z);
	vCos->x = cosf(v.x);
	vCos->y = cosf(v.y);
	vCos->z = cosf(v.z);
}

inline XMVECTOR XMVector3LengthEst( const XMVECTOR & v )
{
	return XMVector3Length( v );
}

inline XMVECTOR XMVectorSplatOne( void )
{
	return XMVECTOR( 1.0f, 1.0f, 1.0f, 1.0f );
}

inline XMVECTOR XMVectorSplatX( const XMVECTOR & v )
{
	return XMVECTOR( v.x, v.x, v.x, v.x );
}
inline XMVECTOR XMVectorSplatY( const XMVECTOR & v )
{
	return XMVECTOR( v.y, v.y, v.y, v.y );
}
inline XMVECTOR XMVectorSplatZ( const XMVECTOR & v )
{
	return XMVECTOR( v.z, v.z, v.z, v.z );
}

inline XMVECTOR XMVectorMax( const XMVECTOR & a, const XMVECTOR & b )
{
	return XMVECTOR( __max( a.x, b.x ), __max( a.y, b.y ), __max( a.z, b.z ), __max( a.w, b.w ) );
}

inline XMVECTOR XMVectorLerp( const XMVECTOR & a, const XMVECTOR & b, float f )
{
	return Vector4::Lerp( a, b, f );
}

inline XMVECTOR XMVectorLerpV( const XMVECTOR & a, const XMVECTOR & b, const XMVECTOR & t )
{
	XMVECTOR result;
	result.x = Math::Lerp(a.x,b.x,t.x);
	result.y = Math::Lerp(a.y,b.y,t.y);
	result.z = Math::Lerp(a.z,b.z,t.z);
	result.w = Math::Lerp(a.w,b.w,t.w);
	return result;
}

inline XMVECTOR XMVectorSelect( const XMVECTOR & a, const XMVECTOR & b, const XMVECTOR & c )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return a;
}

inline XMVECTOR XMVectorSelectControl( int a, int b, int c, int d )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return Vector4::Zero;
}

inline XMVECTOR XMQuaternionSlerpV( const XMVECTOR & a, const XMVECTOR & b, const XMVECTOR & c )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return a;
}

inline XMVECTOR XMQuaternionMultiply( const XMVECTOR & q1, const XMVECTOR & q2 )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return q1;
}

typedef XMVECTOR XMHALF4;

inline XMVECTOR XMLoadHalf4( XMHALF4 * h )
{
	return XMVECTOR( *h );
}

inline void XMStoreHalf4( XMHALF4 * h, const XMVECTOR & v )
{
	*h = v;
}

typedef D3DXVECTOR4 D3DVECTOR4;

inline XMVECTOR XMVector3Rotate( const XMVECTOR & v, const XMVECTOR & rot )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return v;
}

inline XMVECTOR XMVector3InverseRotate( const XMVECTOR & v, const XMVECTOR & rot )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return v;
}

inline XMVECTOR XMVectorSplatW( const XMVECTOR & v )
{
	return XMVECTOR( v.w, v.w, v.w, v.w );
}

inline XMVECTOR XMVector3Dot( const XMVECTOR & a, const XMVECTOR & b )
{
	float d = a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w;
	return XMVECTOR( d, d, d, d );
}

inline XMVECTOR XMVectorInsert( const XMVECTOR & a, const XMVECTOR & b, int i0, int i1, int i2, int i3, int i4 )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return a;
}

inline XMVECTOR XMVectorReciprocal( const XMVECTOR & v )
{
	return XMVECTOR( 1.0f / v.x, 1.0f / v.y, 1.0f / v.z, 1.0f / v.w );
}

inline XMVECTOR XMVectorLess( const XMVECTOR & a, const XMVECTOR & b )
{
	return XMVECTOR( a.x < b.x, a.y < b.y, a.z < b.z, a.w < b.w );
}

inline XMVECTOR XMVectorGreater( const XMVECTOR & a, const XMVECTOR & b )
{
	return XMVECTOR( a.x > b.x, a.y > b.y, a.z > b.z, a.w > b.w );
}

inline XMVECTOR XMVectorGreaterOrEqual( const XMVECTOR & a, const XMVECTOR & b )
{
	return XMVECTOR( a.x >= b.x, a.y >= b.y, a.z >= b.z, a.w >= b.w );
}

inline XMVECTOR XMVectorAndInt( const XMVECTOR & a, const XMVECTOR & b )
{
	int x = *((int*) &a.x) & *((int*) &b.x);
	int y = *((int*) &a.y) & *((int*) &b.y);
	int z = *((int*) &a.z) & *((int*) &b.z);
	int w = *((int*) &a.w) & *((int*) &b.w);

	XMVECTOR result;
	*((int*) &result.x) = x;
	*((int*) &result.y) = y;
	*((int*) &result.z) = z;
	*((int*) &result.w) = w;
	return result;
}

inline XMVECTOR XMVectorOrInt( const XMVECTOR & a, const XMVECTOR & b )
{
	int x = *((int*) &a.x) | *((int*) &b.x);
	int y = *((int*) &a.y) | *((int*) &b.y);
	int z = *((int*) &a.z) | *((int*) &b.z);
	int w = *((int*) &a.w) | *((int*) &b.w);

	XMVECTOR result;
	*((int*) &result.x) = x;
	*((int*) &result.y) = y;
	*((int*) &result.z) = z;
	*((int*) &result.w) = w;
	return result;
}

inline XMVECTOR XMVector3Greater( const XMVECTOR & a, const XMVECTOR & b )
{
	return XMVECTOR( a.x > b.x, a.y > b.y, a.z > b.z, a.w > b.w );
}

inline XMVECTOR XMPlaneNormalize( const XMVECTOR & v )
{
	XMVECTOR result;
	D3DXVec4Normalize( &result, &v );
	return result;
}

inline XMVECTOR XMVector4LessOrEqual( const XMVECTOR & a, const XMVECTOR & b )
{
	return XMVECTOR( a.x <= b.x, a.y <= b.y, a.z <= b.z, a.w <= b.w );
}

inline XMVECTOR XMVector3InBounds( const XMVECTOR & v, const XMVECTOR & b )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return v;
}

inline XMVECTOR XMVectorInBounds( const XMVECTOR & v, const XMVECTOR & b )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return v;
}

inline XMVECTOR XMVector3GreaterOrEqual( const XMVECTOR & a, const XMVECTOR & b )
{
	return XMVECTOR( a.x >= b.x, a.y >= b.y, a.z >= b.z, 0.0f );
}

inline XMVECTOR XMVector4EqualInt( const XMVECTOR & a, const XMVECTOR & b )
{
	XMVECTOR result;
	*((DWORD *) &result.x) = *((DWORD *) &a.x) == *((DWORD *) &b.x);
	*((DWORD *) &result.y) = *((DWORD *) &a.y) == *((DWORD *) &b.y);
	*((DWORD *) &result.z) = *((DWORD *) &a.z) == *((DWORD *) &b.z);
	*((DWORD *) &result.w) = *((DWORD *) &a.w) == *((DWORD *) &b.w);
	return result;
}

inline XMVECTOR XMVectorTrueInt(void)
{
	XMVECTOR result;
	*((DWORD*)&result.x) = 0xffffffff;
	*((DWORD*)&result.y) = 0xffffffff;
	*((DWORD*)&result.z) = 0xffffffff;
	*((DWORD*)&result.w) = 0xffffffff;
	return result;
}

inline XMVECTOR XMVector3LessOrEqual( const XMVECTOR & a, const XMVECTOR & b )
{
	return XMVECTOR( a.x <= b.x, a.y <= b.y, a.z <= b.z, 0.0f );
}

inline XMVECTOR XMVectorSqrt( const XMVECTOR & v )
{
	return XMVECTOR( sqrtf(v.x), sqrtf(v.y), sqrtf(v.z), sqrtf(v.w) );
}

inline XMVECTOR XMVectorLessOrEqual( const XMVECTOR & a, const XMVECTOR & b )
{
	return XMVECTOR( a.x <= b.x, a.y <= b.y, a.z <= b.z, a.w <= b.w );
}

inline XMVECTOR XMVector4NotEqualInt( const XMVECTOR & a, const XMVECTOR & b )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return a;
}

inline XMVECTOR XMVectorAbs( const XMVECTOR & v )
{
	return XMVECTOR( fabsf(v.x), fabsf(v.y), fabsf(v.z), fabsf(v.w) );
}

inline XMVECTOR XMVectorAndCInt( const XMVECTOR & a, const XMVECTOR & b )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return a;
}

inline XMVECTOR XMVectorMultiply( const XMVECTOR & a, const XMVECTOR & b )
{
	return XMVECTOR( a.x*b.x, a.y*b.y, a.z*b.z, a.w*b.w );
}

inline XMVECTOR XMVectorFalseInt()
{
	return XMVECTOR( 0, 0, 0, 0 );
}

inline XMVECTOR XMVector4Dot( const XMVECTOR & a, const XMVECTOR & b )
{
	return XMVECTOR( Vector4::Dot(a, b), 0.0f, 0.0f, 0.0f );
}

inline XMVECTOR XMQuaternionConjugate( const XMVECTOR & q )
{
	return XMVECTOR( -q.x, -q.y, -q.z, q.w );
}

inline void XMScalarSinCos(float * sinAngle, float * cosAngle, float angle )
{
	if ( sinAngle )
	{
		*sinAngle = Math::Sin( angle );
	}
	if ( cosAngle )
	{
		*cosAngle = Math::Cos( angle );
	}
}

inline void XMScalarSinCosEst( float * sinAngle, float * cosAngle, float angle )
{
	XMScalarSinCos( sinAngle, cosAngle, angle );
}
