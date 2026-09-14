#include "stdafx.h"
#include "ATG\ATGUtil.h"

#include "CustomPrimitive.h"

//-----------------------------------------------------------------------------

struct CustomPrimitiveVertex
{
	Vector3  position;
	Vector3  normal;
	Vector2  uv;

	static D3DVERTEXELEMENT9* Elements()
	{
		// Define the vertex elements
		static D3DVERTEXELEMENT9 decl[] = 
		{
			{ 0,  0, D3DDECLTYPE_FLOAT3,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
			{ 0, 12, D3DDECLTYPE_FLOAT3,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_NORMAL, 0 },
			{ 0, 24, D3DDECLTYPE_FLOAT2,   D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
			D3DDECL_END()
		};
		return decl;
	}

	static D3DVertexDeclaration* GetVertexDecl()
	{
		static D3DVertexDeclaration* decl = NULL;
		if (decl == NULL)
		{
			D3DDevice* device = Global.GetDevice();
			D3DVERTEXELEMENT9* elems = Elements();
			// Create a vertex declaration from the element descriptions
			if( FAILED( device->CreateVertexDeclaration( elems, &decl ) ) )
			{
				ASSERT(0);
			}
		}
		return decl;
	}

};

//-----------------------------------------------------------------------------

CustomPrimitive::CustomPrimitive(GameEffect *effect, D3DPRIMITIVETYPE primType, int estimatedNumPoints)
{
	mVertexBuffer = NULL;

	mEffect = effect;

	mPrimType = primType;

	mNumPoints = 0;

	mEstimatedNumPoints = estimatedNumPoints;
	mAllocatedNumPoints = 0;
	mBuildList = NULL;
}

CustomPrimitive::~CustomPrimitive()
{
	if(mVertexBuffer)
	{
		mVertexBuffer->Release();
		mVertexBuffer = NULL;
	}
	if(mBuildList)
	{
		delete [] mBuildList;
		mBuildList = NULL;
	}
}

void CustomPrimitive::BeginBuild()
{
	ASSERT(!mBuildList);

	if(mBuildList)
	{
		delete [] mBuildList;
		mBuildList = NULL;
	}
	mBuildList = new CustomPrimitiveVertex[mEstimatedNumPoints];
	mAllocatedNumPoints = mEstimatedNumPoints;
	mNumPoints = 0;
}

void CustomPrimitive::EndBuild()
{
	ASSERT(mBuildList != 0);

	if(mVertexBuffer)
	{
		mVertexBuffer->Release();
		mVertexBuffer = NULL;
	}

	if(mBuildList)
	{
		if(mNumPoints)
		{
			// Create the vertex buffer.
			D3DDevice *device = Global.GetDevice();
			if( SUCCEEDED( device->CreateVertexBuffer( mNumPoints * sizeof(CustomPrimitiveVertex),
													D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED,
													&mVertexBuffer, NULL ) ) )
			{
				VOID* pVertices;
				if( SUCCEEDED( mVertexBuffer->Lock( 0, mNumPoints * sizeof(CustomPrimitiveVertex), (void**)&pVertices, 0 ) ) )
				{
				    memcpy( pVertices, mBuildList, mNumPoints * sizeof(CustomPrimitiveVertex) );
					mVertexBuffer->Unlock();
				}
			}
		}
		delete [] mBuildList;
		mBuildList = NULL;
		mAllocatedNumPoints = 0;
	}
}

void CustomPrimitive::AddPoint( Vector3 pos )
{
	ASSERT(mBuildList != 0);

	if(mBuildList)
	{
		++mNumPoints;
		if(mNumPoints > mAllocatedNumPoints) //have we grown too large.
		{
			CustomPrimitiveVertex * newBuffer = new CustomPrimitiveVertex[mAllocatedNumPoints+mEstimatedNumPoints];
		    memcpy( newBuffer, mBuildList, (mNumPoints-1) * sizeof(CustomPrimitiveVertex) );
			delete [] mBuildList;
			mBuildList = newBuffer;
			mAllocatedNumPoints = mEstimatedNumPoints;
		}

		mBuildList[mNumPoints-1].position = pos;
		mBuildList[mNumPoints-1].normal = Vector3(0.0f,1.0f,0.0f);
		mBuildList[mNumPoints-1].uv = Vector2(0,0);
	}
}

void CustomPrimitive::AddNormal( Vector3 normal )
{
	ASSERT(mBuildList != 0);

	if(mBuildList)
	{
		mBuildList[mNumPoints-1].normal = normal;
	}
}

void CustomPrimitive::AddUV( Vector2 uv )
{
	ASSERT(mBuildList != 0);

	if(mBuildList)
	{
		mBuildList[mNumPoints-1].uv = uv;
	}
}

void CustomPrimitive::Draw( const Camera3d &camera, const Matrix *trans )
{
	if( mEffect->IsValid() && mVertexBuffer)
	{
		XMMATRIX world = *trans;
		XMMATRIX view = camera.ViewMatrix();
		XMMATRIX proj = camera.ProjectionMatrix();
		mEffect->SetupView( world, view, proj );
		mEffect->SetVectorByName( "EyePosition", camera.GetPosition() );

		mEffect->Render( this );

		//for now effect system does not do a good job of protecting state
		D3DDevice *device = Global.GetDevice();
		device->SetRenderState( D3DRS_ALPHATESTENABLE, false);
		device->SetRenderState( D3DRS_ALPHABLENDENABLE, false);
		device->SetRenderState( D3DRS_ZWRITEENABLE, true);
	}
}

void CustomPrimitive::Render()
{
	D3DDevice *device = Global.GetDevice();
	device->SetVertexDeclaration( CustomPrimitiveVertex::GetVertexDecl() );
	device->SetStreamSource( 0, mVertexBuffer, 0, sizeof(CustomPrimitiveVertex) );
	int numPrim = 0;
	switch(mPrimType)
	{
	case D3DPT_POINTLIST:
		numPrim = mNumPoints;
		break;
	case D3DPT_LINELIST:
		numPrim = mNumPoints/2;
		break;
	case D3DPT_LINESTRIP:
		numPrim = mNumPoints-1;
		break;
	case D3DPT_TRIANGLELIST:
		numPrim = mNumPoints/3;
		break;
	case D3DPT_TRIANGLEFAN:
		numPrim = (mNumPoints-2);
		break;
	case D3DPT_TRIANGLESTRIP:
		numPrim = (mNumPoints-2);
		break;
//	case D3DPT_RECTLIST:
//		numPrim = mNumPoints/3;
//		break;
//	case D3DPT_QUADLIST:
//		numPrim = mNumPoints/4;
//		break;
	default:
		ASSERT_MESSAGE( 0, "unsupported primitive" );
		break;
	}

	device->DrawPrimitive( mPrimType, 0, numPrim );

	device->SetStreamSource( 0, NULL, 0, 0 );
	//device->SetVertexDeclaration( NULL );		// DIRECTX bitches about this
}

GameEffect * CustomPrimitive::GetEffect()
{
	return mEffect;
}

void CustomPrimitive::SetTexture(const char * textureName, const char * effectTextureName)
{
	IDirect3DTexture9 * pTexture = Global.GetResources().GetTexture( textureName );
	mEffect->SetTexture(pTexture,effectTextureName);
	mTextureList.push_back(pTexture);
}



