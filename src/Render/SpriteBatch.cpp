#include "stdafx.h"
#include "SpriteBatch.h"
//#include <xgraphics.h>

// Todo?
D3DVertexDeclaration* SpriteVertexDecl = NULL;

static GameEffect SpriteEffect;


struct SpriteInst
{
	D3DTexture* m_texture;
	struct Rectangle	m_rect;
	D3DCOLOR	m_color;
};

int SpriteIndex = 0;
SpriteInst SpriteCache[1024];
std::map< D3DTexture*, SpriteInst > SpriteList;

static void ResetCache()
{
	SpriteIndex = 0;
	SpriteList.clear();
}

SpriteInst* AllocSprite()
{
	if (SpriteIndex < _countof(SpriteCache))
	{
		int i = SpriteIndex++;
		return &SpriteCache[i];
	}
	return NULL;
}

//-----------------------------------------------------------------------------

	struct SpriteVertex
	{
		Vector2 position;
		Vector2 texCoord;
		Vector4 color;

		static D3DVERTEXELEMENT9* Elements()
		{
			static D3DVERTEXELEMENT9 decl[] = 
			{
				{ 0,  0, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
				{ 0,  8, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
				{ 0, 16, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR,    0 },
				D3DDECL_END()
			};
			return decl;
		}
	};

//-----------------------------------------------------------------------------

void SpriteBatch::SetViewport(const Viewport& vport)
{
	if (SpriteEffect.IsValid())
	{
		XMMATRIX view = XMMatrixTranslation( (float)vport.X, (float)vport.Y, 0 );
		SpriteEffect.SetMatrixByName("xView", &view);
	}
}

//-----------------------------------------------------------------------------

void SpriteBatch::Begin()
{
	Debug::Assert(SpriteIndex == 0);
	ResetCache();

	if (SpriteVertexDecl == NULL)
	{
		D3DDevice* device = Global.GetDevice();
		D3DVERTEXELEMENT9* decl = SpriteVertex::Elements();
		if( FAILED( device->CreateVertexDeclaration( decl, &SpriteVertexDecl ) ) )
		{
			assert(0);
			return;
		}
	}

	if ( SpriteEffect.IsValid() == false )
	{
		if (!SpriteEffect.Load("Shaders\\Sprites.bin"))
		{
			FATAL("missing sprite effect file!");
		}
	}
}

//-----------------------------------------------------------------------------

#define GET_R(c) ((c>>16)&0xFF)
#define GET_G(c) ((c>>8)&0xFF)
#define GET_B(c) ((c>>0)&0xFF)
#define GET_A(c) ((c>>24)&0xFF)

Vector4 ToColor(D3DCOLOR color)
{
	Vector4 rgba;
	const float div255 = 1.0f/255.0f;
	rgba.x = GET_R(color)*div255;
	rgba.y = GET_G(color)*div255;
	rgba.z = GET_B(color)*div255;
	rgba.w = GET_A(color)*div255;
	return rgba;
}

//-----------------------------------------------------------------------------

struct RenderSprites : public IRenderable
{
	void Render()
	{
		D3DDevice* device = Global.GetDevice();

		SpriteVertex quad[4];

		quad[0].texCoord.x = 0;
		quad[0].texCoord.y = 0;

		quad[1].texCoord.x = 1;
		quad[1].texCoord.y = 0;

		quad[2].texCoord.x = 1;
		quad[2].texCoord.y = 1;

		quad[3].texCoord.x = 0;
		quad[3].texCoord.y = 1;

device->SetRenderState( D3DRS_CULLMODE, D3DCULL_NONE);
//device->SetRenderState( D3DRS_VIEWPORTENABLE, false);
device->SetRenderState( D3DRS_ZENABLE, false);
device->SetRenderState( D3DRS_ZWRITEENABLE, false);

		// Todo: build vertex buffers?
		for (int i=0; i<SpriteIndex; i++)
		{
			const SpriteInst& sprite = SpriteCache[i];

			device->SetTexture(0, sprite.m_texture);
			device->SetSamplerState( 0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR );
			device->SetSamplerState( 0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR );
			device->SetSamplerState( 0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP );
			device->SetSamplerState( 0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP );

			quad[0].position.x = (float)sprite.m_rect.X;
			quad[0].position.y = (float)sprite.m_rect.Y;

			quad[1].position.x = (float)sprite.m_rect.X+sprite.m_rect.Width;
			quad[1].position.y = (float)sprite.m_rect.Y;

			quad[2].position.x = (float)sprite.m_rect.X+sprite.m_rect.Width;
			quad[2].position.y = (float)sprite.m_rect.Y+sprite.m_rect.Height;

			quad[3].position.x = (float)sprite.m_rect.X;
			quad[3].position.y = (float)sprite.m_rect.Y+sprite.m_rect.Height;

			Vector4 rgba = ToColor(sprite.m_color);

			quad[0].color = rgba;
			quad[1].color = rgba;
			quad[2].color = rgba;
			quad[3].color = rgba;

			//device->DrawVerticesUP(D3DPT_QUADLIST, 4, quad, sizeof(SpriteVertex));
#ifdef _DEBUG
			__asm int 3;
#endif
		}

device->SetRenderState( D3DRS_CULLMODE, D3DCULL_CCW);
//device->SetRenderState( D3DRS_VIEWPORTENABLE, true);
device->SetRenderState( D3DRS_ZENABLE, true);
device->SetRenderState( D3DRS_ZWRITEENABLE, true);

	}
};

//-----------------------------------------------------------------------------

void SpriteBatch::End()
{
	if (SpriteIndex > 0)
	{
		Global.GetDevice()->SetVertexDeclaration( SpriteVertexDecl );

		RenderSprites job;
		// sprites have unusual states and need to restore
		// or maybe Basic.fx should explicitly set more states
		SpriteEffect.Render(&job, 0 /* FXL_RESTORE_DEFAULT_RENDER_STATE*/);
	}
	ResetCache();
}

//-----------------------------------------------------------------------------

/*
static int BufferIndex = 0;
static ID3DXSprite* SpriteBuffer[256] = { NULL };
static int DrawIndex = 0;
static ID3DXSprite* DrawList[256] = { NULL };

void InitSprites()
{
	D3DDevice* device = Global.GetDevice();
	for (int i=0; i<_countof(SpriteBuffer); ++i)
	{
		HRESULT ok = D3DXCreateSprite(device,&SpriteBuffer[i]);
		Debug::Assert(ok == 0);
	}
}
*/

void SpriteBatch::Draw(D3DTexture* txm, const struct Rectangle& box, D3DCOLOR color)
{
	SpriteInst* sprite = AllocSprite();
	if (sprite != NULL)
	{
		sprite->m_texture = txm;
		sprite->m_rect = box;
		sprite->m_color = color;

		// Todo: add to texture sorted list?
	}
}

void SpriteBatch::Shutdown(void)
{
	if ( SpriteVertexDecl )
	{
		SpriteVertexDecl->Release();
		SpriteVertexDecl = NULL;
	}
}