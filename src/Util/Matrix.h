#pragma once
#include "Vector.h"

#define VECTOR			Vector4
#define VECTOR_PARM		const Vector4&

class XMMATRIX : public D3DXMATRIX
{
public:

	XMMATRIX(void) {}

	XMMATRIX( const float * f ) : D3DXMATRIX(f)
	{
	}
	XMMATRIX( const D3DXMATRIX & m ) : D3DXMATRIX(m)
	{		
	}

	XMMATRIX(float __11, float __12, float __13, float __14, float __21, float __22, float __23, float __24, float __31, float __32, float __33, float __34, float __41, float __42, float __43, float __44) :
	 D3DXMATRIX(__11, __12, __13, __14, __21, __22, __23, __24, __31, __32, __33, __34, __41, __42, __43, __44)
	{
	}

	XMVECTOR GetRow( int row ) const
	{
		return XMVECTOR( m[row][0], m[row][1], m[row][2], m[row][3] );
	}

	void SetRow( int row, const XMVECTOR & vec)
	{
		m[row][0] = vec.x;
		m[row][1] = vec.y;
		m[row][2] = vec.z;
		m[row][3] = vec.w;
	}

};

struct Matrix : public XMMATRIX
{
public: // public member functions

	Matrix();
	Matrix(const float*);
	Matrix(const Matrix &m);
	Matrix(const D3DXMATRIX& m)
	{
		*(D3DXMATRIX*)this = m;
	}

	Matrix(float __11, float __12, float __13, float __14, float __21, float __22, float __23, float __24, float __31, float __32, float __33, float __34, float __41, float __42, float __43, float __44);
/*
	void operator= (XMMATRIX mat)
	{
		*(XMMATRIX*)this = mat;
	}
*/
	void SetTranslation( float x, float y, float z );
	void SetTranslation( const Vector4 &pos );
	Vector4 GetTranslation() const;

	Vector4 GetI() const
	{
		return Vector4(_11, _12, _13, _14);
	}
	Vector4 GetJ() const
	{
		return Vector4(_21, _22, _23, _24);
	}
	Vector4 GetK() const
	{
		return Vector4(_31, _32, _33, _34);
	}

	// copy matrix (without translation) to result
	void GetOrientation(Matrix& result) const
	{
		result = Matrix(_11, _12, _13, _14,
						_21, _22, _23, _24,
						_31, _32, _33, _34,
						0, 0, 0, 1);
	}

public: // public static functions

	static Vector4 Transform(Vector3 vec, const D3DXMATRIX& xform)
	{
		Vector4 coord( vec,0 );
		//return XMVector3Transform(coord, xform);
		D3DXVec3Transform(&coord, &vec, &xform);
		return coord;
	}

	static void CreateLookAt(Matrix *out, VECTOR_PARM position, VECTOR_PARM target, VECTOR_PARM up);
	static Matrix CreateLookAt(VECTOR_PARM position, VECTOR_PARM target, VECTOR_PARM up);
	static void CreatePerspectiveFieldOfView( Matrix *out, float fovy, float aspect, float z_near, float z_far );
	static Matrix CreatePerspectiveFieldOfView( float fovy, float aspect, float z_near, float z_far );
	static void CreateFromAxisAngle( Matrix *out, VECTOR_PARM axis, float angle );
	static Matrix CreateFromAxisAngle( VECTOR_PARM axis, float angle );

	static Matrix CreateIJK(Vector4 i, Vector4 j, Vector4 k, Vector4 pos)
	{
		Matrix mat( i.x, i.y, i.z, i.w,
					j.x, j.y, j.z, j.w,
					k.x, k.y, k.z, k.w,
					pos.x, pos.y, pos.z, pos.w);
		return mat;
	}

	static Matrix CreateRotationY(float angle)
	{
		return CreateFromAxisAngle(Vector4::UnitY,angle);
	}

	static Matrix CreateTranslation(float x, float y, float z)
	{
		Matrix mat = Identity;
		mat.SetTranslation(x,y,z);
		return mat;
	}
	static Matrix CreateTranslation(Vector3 vec)
	{
		Matrix mat = Identity;
		mat.SetTranslation( vec.x,vec.y,vec.z );
		return mat;
	}
	static Matrix CreateTranslation(Vector4 vec)
	{
		Matrix mat = Identity;
		mat.SetTranslation( vec );
		return mat;
	}

	static Matrix CreateScale( float scale )
	{
		Matrix mat = Identity;
		mat._11 = scale;
		mat._22 = scale;
		mat._33 = scale;
		return mat;
	}

	static Matrix CreateScale( float scaleX, float scaleY, float scaleZ )
	{
		Matrix mat = Identity;
		mat._11 = scaleX;
		mat._22 = scaleY;
		mat._33 = scaleZ;
		return mat;
	}

	static Matrix Invert(const XMMATRIX& mat)
	{
		Matrix result;
		D3DXMatrixInverse((D3DXMATRIX*)&result, NULL, (D3DXMATRIX*)&mat);
		return result;
	}

	static Matrix Transpose(const Matrix& mat)
	{
		Matrix result;
		D3DXMatrixTranspose((D3DXMATRIX*)&result, (D3DXMATRIX*)&mat);
		return result;
	}

public: // Public constants
	static const Matrix Identity;
};


//=============================================================================
// Inline implementation
//=============================================================================

inline Matrix::Matrix()
:XMMATRIX()
{
}

inline Matrix::Matrix(const float *f)
:XMMATRIX(f)
{
}

inline Matrix::Matrix(const Matrix &m)
:XMMATRIX(m)
{
}

inline Matrix::Matrix(float __11, float __12, float __13, float __14, float __21, float __22, float __23, float __24, float __31, float __32, float __33, float __34, float __41, float __42, float __43, float __44)
:XMMATRIX(__11, __12, __13, __14, __21, __22, __23, __24, __31, __32, __33, __34, __41, __42, __43, __44)
{
}


inline void Matrix::SetTranslation( float x, float y, float z )
{
	_41 = x;
	_42 = y;
	_43 = z;
}

inline void Matrix::SetTranslation( const Vector4 &pos )
{
	_41 = pos.x;
	_42 = pos.y;
	_43 = pos.z;
}

inline Vector4 Matrix::GetTranslation() const
{
	return Vector4( _41, _42, _43, 0 );
}

// XNA studio express uses a RH (righ-handed) coordinate system
inline void Matrix::CreateLookAt(Matrix *out, VECTOR_PARM position, VECTOR_PARM target, VECTOR_PARM up)
{
#if 0
	*(XMMATRIX*)out = XMMatrixLookAtRH( position, target, up );
#else
	D3DXMatrixLookAtRH((D3DXMATRIX*)out, (D3DXVECTOR3*)&position, (D3DXVECTOR3*)&target, (D3DXVECTOR3*)&up);
#endif
}

inline Matrix Matrix::CreateLookAt(VECTOR_PARM position, VECTOR_PARM target, VECTOR_PARM up)
{
	Matrix out;
	CreateLookAt( &out, position, target, up );
	return out;
}

// XNA studio express uses a RH (righ-handed) coordinate system
inline void Matrix::CreatePerspectiveFieldOfView( Matrix *out, float fovy, float aspect, float znear, float zfar )
{
#if 0
	*(XMMATRIX*)out = XMMatrixPerspectiveFovRH( fovy, aspect, znear, zfar );
#else
	D3DXMatrixPerspectiveFovRH((D3DXMATRIX*)out,fovy,aspect,znear,zfar);
#endif
}

inline Matrix Matrix::CreatePerspectiveFieldOfView( float fovy, float aspect, float z_near, float z_far )
{
	Matrix out;
	CreatePerspectiveFieldOfView( &out, fovy, aspect, z_near, z_far );
	return out;
}

inline void Matrix::CreateFromAxisAngle( Matrix *out, VECTOR_PARM axis, float angle )
{
#if 0
	XMMATRIX result = XMMatrixRotationAxis( axis, angle );
	memcpy(out, &result, sizeof(result));
#else
	D3DXMatrixRotationAxis(out, (D3DXVECTOR3*)&axis, angle);
#endif
}

inline Matrix Matrix::CreateFromAxisAngle( VECTOR_PARM axis, float angle )
{
	Matrix out;
	CreateFromAxisAngle( &out, axis, angle );
	return out;
}

//

typedef Matrix XMFLOAT4X4;

inline void XMStoreFloat4x4( XMFLOAT4X4 * f, const Matrix & m)
{
	*f = m;
}

inline XMMATRIX XMLoadFloat4x4( const XMFLOAT4X4 * f )
{
	return *f;
}

inline XMMATRIX XMMatrixPerspectiveLH( float w, float h, float zn, float zf )
{
	XMMATRIX result;
	D3DXMatrixPerspectiveLH( &result, w, h, zn, zf );
	return result;
}

inline XMMATRIX XMMatrixPerspectiveFovLH(float fovy, float aspect, float zn, float zf)
{
	XMMATRIX result;
	D3DXMatrixPerspectiveFovLH( &result, fovy, aspect, zn, zf);
	return result;
}

inline XMMATRIX XMMatrixOrthographicLH( float w, float h, float zn, float zf )
{
	XMMATRIX result;
	D3DXMatrixOrthoLH( &result, w, h, zn, zf );
	return result;
}

inline XMMATRIX XMMatrixInverse(XMVECTOR * pDeterminant, const XMMATRIX & pM)
{
	XMMATRIX pOut;
	D3DXMatrixInverse( &pOut, (FLOAT*) pDeterminant, &pM );
	return pOut;
}

inline XMMATRIX XMMatrixIdentity(void)
{
	return Matrix::Identity;
}

inline XMMATRIX XMMatrixMultiply( const XMMATRIX & m1, const XMMATRIX & m2 )
{
	return m1 * m2;
}

inline XMMATRIX XMMatrixTranslationFromVector( const XMVECTOR & v )
{
	Matrix result( Matrix::Identity );
	result.SetTranslation( v.x, v.y, v.z );
	return result;
}

inline XMMATRIX XMMatrixScalingFromVector( const XMVECTOR & v )
{
	Matrix result( Matrix::Identity );
	result._11 = v.x;
	result._22 = v.y;
	result._33 = v.z;
	return result;
}

inline XMMATRIX XMMatrixRotationQuaternion( const XMVECTOR & q )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	// matrix from quaternion
}

inline XMVECTOR XMVector3Transform( const XMVECTOR & v, const XMMATRIX & m )
{
	return Vector4::Transform( v, m );
}

inline XMVECTOR XMVector4Transform( const XMVECTOR & v, const XMMATRIX & m )
{
	return Vector4::Transform( v, m );
}

inline XMVECTOR XMVector3TransformCoord( const XMVECTOR & v, const XMMATRIX & m )
{
#ifdef _DEBUG
	__asm int 3;// what's the difference?
#endif
	return Vector4::Transform( v, m );
}

inline XMMATRIX XMMatrixScaling( float x, float y, float z )
{
	Matrix result( Matrix::Identity );
	result._11 = x;
	result._22 = y;
	result._33 = z;
	return result;
}

inline XMVECTOR XMQuaternionNormalize( const XMVECTOR & v )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return v;
}

inline XMVECTOR XMQuaternionRotationMatrix( const XMMATRIX & m )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return Vector4::Zero;
}

typedef XMMATRIX XMFLOAT4X4A;

inline XMMATRIX XMLoadFloat4x4A( const XMFLOAT4X4A * m )
{
	return *m;
}

inline void XMStoreFloat4x4A( XMFLOAT4X4A * f, const XMMATRIX & m )
{
	*f = m;
}

inline XMMATRIX XMMatrixTranspose( const XMMATRIX & m )
{
	return Matrix::Transpose(m);
}

inline XMMATRIX XMMatrixTranslation( float x, float y, float z )
{
	Matrix result( Matrix::Identity );
	result.SetTranslation( x, y, z );
	return result;
}