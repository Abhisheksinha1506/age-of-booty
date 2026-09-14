#include "stdafx.h"
#include "ParticleManager.h"
#include "EffectArchetype.h"
#include "PropertyList.h"

// Singleton
ParticleManagerClass ParticleManager;

#define USE_VB_DRAW 1
// PCI not sure why using a VertexBuffer on the X360 is a little slower
// simple editor scene is 250-fps vs 280-fps
// probably because the buffer is re-written every frame and already requires a system-memory copy

//-----------------------------------------------------------------------------

	struct ParticleVertex
	{
		Vector3 Position;
		Vector2 TexCoord;
		Vector2 Rotation;
		D3DCOLOR Color;

		static D3DVERTEXELEMENT9* Elements()
		{
			static D3DVERTEXELEMENT9 decl[] = 
			{
				{ 0,  0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
				{ 0, 12, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
				{ 0, 20, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 1 },
				{ 0, 28, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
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
				D3DVERTEXELEMENT9* elems = ParticleVertex::Elements();
				if( FAILED( device->CreateVertexDeclaration( elems, &decl ) ) )
				{
					ASSERT(0);
				}
			}
			return decl;
		}
	};

//-----------------------------------------------------------------------------

HRESULT ParticleManagerClass::Startup()
{
	HRESULT result = S_OK;
	if (!Load( PIRATES_EFX_FILE ))
	{
		WARNING("Failed to load .efx file!");
		Global.DirtyDiscError();
		result = -1; // failed
	}
	if (!m_effect.IsValid())
	{
		if (!m_effect.Load("Shaders\\Pyro.bin"))
		{
			WARNING("Failed to load Pyro.fx file!");
			Global.DirtyDiscError();
			result = -1; // failed
		}
	}

#if USE_VB_DRAW
	if (m_vertexBuffer == NULL)
	{
		// Create the vertex buffer.
		D3DDevice *device = Global.GetDevice();
		const int max_verts = MAX_PARTICLES * 4; // quads

		HRESULT ok = device->CreateVertexBuffer( max_verts * sizeof(ParticleVertex),
												D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED,
												&m_vertexBuffer, NULL );

		HRESULT ok2 = device->CreateVertexBuffer( max_verts * sizeof(ParticleVertex),
												D3DUSAGE_WRITEONLY, 0, D3DPOOL_MANAGED,
												&m_vertexBuffer2, NULL );

		if (FAILED(ok) || FAILED(ok2))
		{
			ERROR("ParticleManager failed to create vertex buffer.\n");
			result = ok;
		}
	}
	if ( m_indexBuffer == NULL )
	{
		D3DDevice * device = Global.GetDevice();
		const int max_indices = MAX_PARTICLES * 6;	// 2 tris per particle
		HRESULT ok = device->CreateIndexBuffer( max_indices * sizeof(short), D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_MANAGED, &m_indexBuffer, NULL );
		if ( FAILED(ok))
		{
			ERROR("ParticleManager failed to create index buffer.\n");
			result = ok;
		}
	}

#endif

	return result;
}

//-----------------------------------------------------------------------------

void ParticleManagerClass::DestroyAll()
{
	for (unsigned i=0; i<m_activeList.size(); ++i)
	{
		ParticleEffect* fx = m_activeList[i];
		fx->SetDead();
		if (fx->IsManaged())
		{
			delete fx;	// only delete locally managed pointers
		}
		else
		{
			WARNING("effect won't be in active list when manager calls DestroyEffect");
		}
	}
	m_activeList.clear();

	m_particleList.Clear();
}

//-----------------------------------------------------------------------------

typedef PropertyList<32,128> FxProperties;

#define EFX_VERSION 1 // required version number

bool ReadHeader(FxProperties& plist)
{
	bool ok = false;
	int version = -1;
	int imageSize = 0;
	CharString<128> imageFile;
	int lineSize = plist.LineSize();
	for (int i=0; i<plist.Count(); ++i)
	{
		char* line = plist.GetLine(i);
		if (line != NULL)
		{
			Parse::StrList words = Parse::Split(line, lineSize, " \t=,");
			Parse::StrList::iterator it = words.begin();
			if (it != words.end())
			{
				const char* prop = *it++;
				const char* value = *it++;
				if (stricmp(prop,"Version") == 0)
				{
					version = atoi(value);
				}
				else if (stricmp(prop,"Texture") == 0)
				{
					imageFile = value;
				}
				else if (stricmp(prop,"ImageSize") == 0)
				{
					imageSize = atoi(value);
				}
				else
				{
					ERROR("Unknown .efx property => %s\n", line);
					return false;
				}
			}
		}
	}
	if (version == EFX_VERSION)
	{
		if (imageSize > 0)
		{
			ParticleManager.SetImageStrip(imageFile,imageSize);
			return true;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------

void ReadEmitter(FxProperties& plist)
{
	EmitterArchetype* arch = new EmitterArchetype();
	int lineSize = plist.LineSize();
	for (int i=0; i<plist.Count(); ++i)
	{
		char* line = plist.GetLine(i);
		if (line != NULL)
		{
			arch->SetProperty(line,lineSize);
		}
	}
	if (arch->IsValid())
	{
		arch->Validate();
		if (ParticleManager.FindEmitter(arch->GetId()) == NULL)
		{
			ParticleManager.Register(arch);
		}
		else
		{
			ERROR("Emitter '%s' has multiple definitions.", arch->GetName() );
			delete arch;
		}
	}
	else
	{
		ERROR("EmitterArchetype inavlid.\n");
		delete arch;
	}
}

void ReadEffect(FxProperties& plist)
{
	EffectArchetype* fx = new EffectArchetype();
	int lineSize = plist.LineSize();
	for (int i=0; i<plist.Count(); ++i)
	{
		char* line = plist.GetLine(i);
		if (line != NULL)
		{
			fx->SetProperty(line,lineSize);
		}
	}
	if (fx->IsValid())
	{
		ParticleManager.Register(fx);
	}
	else
	{
		ERROR("EffectArchetype inavlid.\n");
		delete fx;
	}
}

//-----------------------------------------------------------------------------

bool ParticleManagerClass::Load(const char* fname)
{
	bool ok = false;
	TextParser file;
	if (file.Open(fname))
	{
		FxProperties plist;

		while (file.ReadLine())
		{
			char* line = file.GetLine();
			if (line[0] != 0) // skip blank lines
			{
				if (file.Indented())
				{
					ERROR("EFX not expecting indented line.\n");
				}
				else
				{
					// copy before reading more lines
					CharString<32> cmd = line;

					plist.Read( file );

					if (stricmp(cmd,"EFX_HEADER")==0)
					{
						ok = ReadHeader(plist);
					}
					else if (stricmp(cmd,"EMITTER")==0)
					{
						ReadEmitter(plist);
					}
					else if (stricmp(cmd,"EFFECT")==0)
					{
						ReadEffect(plist);
					}
				}
			}
		}
		file.Close();
	}
	return ok;
}

//-----------------------------------------------------------------------------

void ParticleManagerClass::SetImageStrip(const char* imageFile, int imageSize)
{
	D3DTexture* txm = Global.GetResources().GetTexture(imageFile);
	if (txm != NULL)
	{
		m_imageStrip.Initialize(txm,imageSize);
	}
	else
	{
		ERROR("ParticleManager: image strip not found.\n");
	}
}

//-----------------------------------------------------------------------------

void ParticleManagerClass::Register(EffectArchetype* fx)
{
	assert(fx && fx->IsValid());
	assert(FindEffect(fx->GetId()) == NULL);
	m_effectList.push_back( fx );
}

void ParticleManagerClass::Register(EmitterArchetype* emit)
{
	assert(emit && emit->IsValid());
	assert(FindEmitter(emit->GetId()) == NULL);
	m_emitterList.push_back( emit );
}

//-----------------------------------------------------------------------------

EffectArchetype* ParticleManagerClass::FindEffect(CrcValue effectId)
{
	for (unsigned i=0; i<m_effectList.size(); ++i)
	{
		EffectArchetype* fx = m_effectList[i];
		if (fx->GetId() == effectId)
		{
			return fx;
		}
	}
	return NULL;
}

EmitterArchetype* ParticleManagerClass::FindEmitter(CrcValue emitterId)
{
	for (unsigned i=0; i<m_emitterList.size(); ++i)
	{
		EmitterArchetype* emit = m_emitterList[i];
		if (emit->GetId() == emitterId)
		{
			return emit;
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

ParticleEffect* ParticleManagerClass::CreateEffect(EffectArchetype* arch)
{
    if (Global.RenderFlags.ParticleEffects)
	{
		if (arch != NULL)
		{
			ParticleEffect* fx = new ParticleEffect();
			fx->Initialize(arch);
			m_activeList.push_back(fx);
			return fx;
		}
	}
	return NULL;
}

void ParticleManagerClass::DestroyEffect(ParticleEffect* fx)
{
	if (fx != NULL)
	{
#ifndef RETAIL_BUILD
		bool found = false;
		std::vector<ParticleEffect*>::iterator it;
		for (it=m_activeList.begin(); it!=m_activeList.end(); ++it)
		{
			ParticleEffect* item = *it;
			if (fx == item)
			{
				found = true;
				break;
			}
		}
		if (!found)
		{
			EffectArchetype *arch = fx->GetArchetype();
			if (arch != NULL)
			{
				const char* fxName = arch->GetName();
				ERROR("Trying to delete in-active Effect pointer %s", (fxName != NULL) ? fxName : "<unnamed>");
			}
			else
			{
				ERROR("Trying to delete effect pointer that doesn't have an archetype and has %s", fx->IsDead() ? "already been set dead" : " not been set dead" );
			}
		}
#endif
		fx->SetDead();
	}
}

//-----------------------------------------------------------------------------

Particle* ParticleManagerClass::CreateParticle(EmitterArchetype* arch, const Vector4& origin, const Vector4& pos, const Vector4& vel)
{
	ASSERT(arch != NULL);
	Particle* part = m_particleList.Add();
	if (part != NULL)
	{
		part->Initialize(arch, origin, pos, vel);
	}
	else
	{
#ifdef _DEBUG
		static DWORD last = 0;
		DWORD t = GetTickCount();
		if (t >= last+250) // limit warning once every .25 seconds
		{
			WARNING("Particle list is full.\n");
			last = t;
		}
#endif
	}
	return part;
}

//-----------------------------------------------------------------------------

void ParticleManagerClass::Update(float dt)
{
	PERF_TIMING("Particles Update");

	if (Game.GetStatus() == GameClass::None || Game.GetStatus() == GameClass::Lobby)
	{
		// don't need to update particles in lobby or title screen
		return;
	}

	// Todo: ignore time and use long-pause safe dt?
	m_currentTime += dt;

	ProjectileManager.Update(dt);

	// Update effects
	unsigned fxCount = m_activeList.size();
	for (unsigned i=0; i<fxCount; ++i)
	{
		ParticleEffect* effect = m_activeList[i];
		if (!effect->IsDead())
		{
			effect->Update( dt );
		}
	}

	// Cleanup dead effects
	std::vector<ParticleEffect*>::iterator it;
	for (it=m_activeList.begin(); it!=m_activeList.end();)
	{
		ParticleEffect* fx = *it;
		if (fx->IsDead())
		{
			// do not delete effect pointer if managed externally
			if (fx->IsManaged())
			{
				it = m_activeList.erase(it);
				delete fx;
			}
			else // leave in active list until manager calls DestroyEffect
			{
				++it; // Todo: maybe whirlpool should not be set to auto-expire?
			}
		}
		else
		{
			++it;
		}
	}

	// Update particles
	int pcount = m_particleList.Count();
	if (pcount > 0)
	{
		Particle* head = m_particleList.Get(0);
		Particle* tail = m_particleList.Get(pcount-1);
		while (head <= tail)
		{
			if (head->Update( dt ))
			{
				++head;
			}
			else // swap dead particle with end of list
			{
				if (head != tail)
				{
					*head = *tail;
				}
				tail--;
				pcount--;
			}
		}
		m_particleList.SetCount(pcount);
	}

	UpdateVertexBuffer();
	UpdateIndexBuffer();
}

//-----------------------------------------------------------------------------

#if !USE_VB_DRAW
ParticleVertex ParticleBuffer[4*MAX_PARTICLES];
#endif

void ParticleManagerClass::UpdateVertexBuffer()
{
	ParticleVertex* vlist = NULL;
	unsigned total = m_particleList.Count();
	unsigned numQuads = min(MAX_PARTICLES, total);
	unsigned numPoints = numQuads * 4;

	if (numQuads == 0)
	{
		m_vertexCount = 0;
		return;
	}

	float du = m_imageStrip.GetDU();
	float tv0 = 0;
	float tv1 = m_imageStrip.GetDV();

#if USE_VB_DRAW
	if (m_vertexBuffer == NULL)
	{
		m_vertexCount = 0;
		return; // not ready to draw?
	}
	// ERR[D3D]: D3DVertexBuffer_Lock: Range locking is not implemented for vertex buffers. The OffsetToLock and SizeToLock arguments must be zero.
	unsigned sizeToLock = 0; // numPoints * sizeof(ParticleVertex)
	if( SUCCEEDED( m_vertexBuffer->Lock( 0, sizeToLock, (void**)&vlist, 0 ) ) )
	{
		for (unsigned i=0; i<numQuads; ++i)
		{
			Particle* part = m_particleList.Get(i);
			ParticleVertex* v0 = vlist + i*4;
			ParticleVertex* v1 = v0 + 1;
			ParticleVertex* v2 = v0 + 2;
			ParticleVertex* v3 = v0 + 3;
			D3DCOLOR color = part->GetColor();
			v0->Color = color;
			v1->Color = color;
			v2->Color = color;
			v3->Color = color;
			Vector3 pos = part->GetPosition().ToVector3();
			v0->Position = pos;
			v1->Position = pos;
			v2->Position = pos;
			v3->Position = pos;

			int pic = part->GetImageIndex();
			float tu0 = pic * du; // select images across texture
			float tu1 = tu0 + du;

			v0->TexCoord = Vector2(tu1,tv0); // winding order matches vertices to preserve texture orientation
			v1->TexCoord = Vector2(tu0,tv0);
			v2->TexCoord = Vector2(tu0,tv1);
			v3->TexCoord = Vector2(tu1,tv1);

			float radius = part->GetSize();
			float sinAngle;
			float cosAngle;
			float angle = part->GetAngle() + XM_PI/4; // 45 degrees to corner of un-rotated square
			XMScalarSinCos(&sinAngle, &cosAngle, angle);

			float sin = sinAngle * radius;
			float cos = cosAngle * radius;

			// vertex position is transformed to view-space position
			// then rotation offsets are scaled by aspect ratio
			// and added to view point to produce view-space quad
			v0->Rotation = Vector2(+sin,+cos);
			v1->Rotation = Vector2(-cos,+sin);
			v2->Rotation = Vector2(-sin,-cos);
			v3->Rotation = Vector2(+cos,-sin);
		}
		m_vertexBuffer->Unlock();
		m_vertexCount = numPoints;
	}
#else
	vlist = ParticleBuffer;

	for (unsigned i=0; i<numQuads; ++i)
	{
		Particle* part = m_particleList.Get(i);
		ParticleVertex* v0 = vlist + i*4;
		ParticleVertex* v1 = v0 + 1;
		ParticleVertex* v2 = v0 + 2;
		ParticleVertex* v3 = v0 + 3;
		D3DCOLOR color = part->GetColor();
		v0->Color = color;
		v1->Color = color;
		v2->Color = color;
		v3->Color = color;
		Vector3 pos = part->GetPosition().ToVector3();
		v0->Position = pos;
		v1->Position = pos;
		v2->Position = pos;
		v3->Position = pos;

		int pic = part->GetImageIndex();
		float tu0 = pic * du; // select images across texture
		float tu1 = tu0 + du;

		v0->TexCoord = Vector2(tu0,tv0);
		v1->TexCoord = Vector2(tu1,tv0);
		v2->TexCoord = Vector2(tu1,tv1);
		v3->TexCoord = Vector2(tu0,tv1);

		float radius = part->GetSize();
		float sinAngle;
		float cosAngle;
		float angle = part->GetAngle();
		XMScalarSinCos(&sinAngle, &cosAngle, angle);
		float sin = sinAngle * radius;
		float cos = cosAngle * radius;
		v0->Rotation = Vector2(+sin,+cos);
		v1->Rotation = Vector2(-cos,+sin);
		v2->Rotation = Vector2(-sin,-cos);
		v3->Rotation = Vector2(+cos,-sin);
	}
	m_vertexCount = numPoints;
#endif
}

//-----------------------------------------------------------------------------

void ParticleManagerClass::UpdateIndexBuffer()
{
	ParticleVertex* vlist = NULL;
	unsigned total = m_particleList.Count();
	unsigned numQuads = min(MAX_PARTICLES, total);
	unsigned numPoints = numQuads * 4;

	unsigned numTriangles = numQuads * 2;
	if ( numTriangles == 0 )
	{
		m_indexCount = 0;
	}
	if ( !m_indexBuffer )
	{
		return;
	}

	unsigned short * indexData = NULL;

	if ( SUCCEEDED( m_indexBuffer->Lock( 0, 0, (void**) &indexData, 0 ) ) )
	{
		unsigned short * iptr = indexData;
		int base = 0;
		for ( int i = 0; i < numQuads; i++ )
		{
			iptr[0] = base + 0;
			iptr[1] = base + 1;
			iptr[2] = base + 2;
			iptr[3] = base + 0;
			iptr[4] = base + 2;
			iptr[5] = base + 3;

			iptr += 6;
			base += 4;
		}

		m_indexBuffer->Unlock();
		m_indexCount = numTriangles * 3;
	}

}

//-----------------------------------------------------------------------------

void ParticleManagerClass::Draw()
{
	PERF_TIMING("Particles Draw");

	PIXBeginNamedEvent( 0xFF000000, "DrawParticles");

	if (m_particleList.Count() > 0)
	{
		Camera3d* camera = Global.GetActiveCamera();
		XMMATRIX view = camera->ViewMatrix();
		XMMATRIX proj = camera->ProjectionMatrix();
		XMMATRIX viewProj = XMMatrixMultiply(view,proj);

		// Note: the view matrix is the inverse camera matrix
		// and the camera matrix (or transform) is the inverse view matrix
		XMVECTOR determinant;
		XMMATRIX invView = XMMatrixInverse(&determinant, view);

		m_effect.SetMatrix("xViewProjection", &viewProj);

		m_effect.SetMatrix("xCameraMatrix", &invView);

		// Todo: restore ZWRITEENABLE for normal meshes!
		m_effect.Render(this, 0 /*FXL_RESTORE_DEFAULT_RENDER_STATE*/);
	}

	PIXEndNamedEvent();
}

//-----------------------------------------------------------------------------

void ParticleManagerClass::Render()
{
	if (m_vertexCount == 0)
	{
		return; // nothing to render
	}

	D3DVertexDeclaration* decl = ParticleVertex::GetVertexDecl();
	if (decl != NULL)
	{
		float du = m_imageStrip.GetDU();
		float tv0 = 0;
		float tv1 = m_imageStrip.GetDV();

		D3DTexture* txm = m_imageStrip.m_texture;
		m_effect.SetTexture( txm, "xTexture");

		D3DDevice* device = Global.GetDevice();
		device->SetVertexDeclaration( decl );

		unsigned numQuads = m_vertexCount/4;

		unsigned numTriangles = numQuads * 2;

#if USE_VB_DRAW
		device->SetStreamSource(0, m_vertexBuffer, 0, sizeof(ParticleVertex));
		device->SetIndices( m_indexBuffer );
//		device->DrawPrimitive(D3DPT_QUADLIST, 0, numQuads);
		device->DrawIndexedPrimitive( D3DPT_TRIANGLELIST, 0, 0, m_vertexCount, 0, numTriangles );

		device->SetStreamSource(0, NULL, 0, 0);
		device->SetIndices( NULL );

		// Swap double-buffers
		IDirect3DVertexBuffer9* swap = m_vertexBuffer;
		m_vertexBuffer = m_vertexBuffer2;
		m_vertexBuffer2 = swap;
#else
		ParticleVertex* vlist = ParticleBuffer;
		device->DrawPrimitiveUP(D3DPT_QUADLIST, numQuads, vlist, sizeof(vlist[0]));
#endif
	}
}

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

// Singleton
ProjectileManagerClass ProjectileManager;

// fixed gravity values for cannon balls
const float ProjectileGravity = -250.0f;

// fixed travel speed of cannon balls based on XZ distance
const float ProjectileSpeedXZ = 300; 

//-----------------------------------------------------------------------------

void ProjectileManagerClass::Clear()
{
	for (unsigned i=0; i<m_bulletList.size(); ++i)
	{
		Projectile& shot = m_bulletList[i];
		shot.ReleaseEffect();
	}
	m_bulletList.clear();
}

void ProjectileManagerClass::Update(float dt)
{
	std::vector<Projectile>::iterator it = m_bulletList.begin();
	while (it != m_bulletList.end())
	{
		Projectile& shot = *it;
		float t = shot.m_time + dt;
		if (t < shot.m_endTime)
		{
			shot.m_time = t;
			Vector4 position = shot.m_initialPosition + shot.m_velocity*t;
			position.y += ProjectileGravity*(t*t);
			Matrix mat = Matrix::Identity;
			mat.SetTranslation(position);
			shot.m_effect->SetTransform( mat );
			++it;
		}
		else // Dead!
		{
			if (shot.m_hitEffect != NULL)
			{
				ParticleEffect* boom = NULL;
				boom = ParticleManager.CreateEffect(shot.m_hitEffect);
				Matrix spot = Matrix::CreateTranslation( shot.m_endPosition );
				boom->SetTransform( spot );
			}
			shot.ReleaseEffect();
			it = m_bulletList.erase(it);
		}
	}
}

//-----------------------------------------------------------------------------

void ProjectileManagerClass::CreateProjectile(const Vector4& src, const Vector4& dst, EffectArchetype* hitFX)
{
	EFFECT_ARCHETYPE(arch,"CannonTrail");
	ParticleEffect* fx = ParticleManager.CreateEffect(arch);
	if (fx != NULL)
	{
		Matrix mat = Matrix::Identity;
		mat.SetTranslation(src);
		fx->SetTransform(mat);

		TrajectoryInfo aim;
		GetTrajectory(src, dst, aim);

		Projectile shot;
		shot.m_initialPosition = src;
		shot.m_endPosition = dst;
		shot.m_effect = fx;
		shot.m_time = 0;
		shot.m_endTime = aim.time;
		shot.m_hitEffect = hitFX;
		shot.m_velocity = aim.trajectory * aim.velocity;

		m_bulletList.push_back( shot );
	}
}

//-----------------------------------------------------------------------------

//static function
void ProjectileManagerClass::GetTrajectory(const Vector4& source, const Vector4& target, __out TrajectoryInfo& result)
{
	Vector4 vec = target - source;
	vec.y = 0;
	float distXZ = vec.Length();
	float time = distXZ / ProjectileSpeedXZ;

	vec.Normalize();
	Vector4 vx = vec * ProjectileSpeedXZ;
	Vector4 vy = Vector4(0,-ProjectileGravity*time,0,0);
	result.time = time;
	Vector4 dir = vx + vy;
	float speed = dir.Length();
	if ( speed > 0.0f )
	{
		result.trajectory = dir / speed;
	}
	else
	{
		result.trajectory = Vector4::Zero;
	}
	result.velocity = speed;
}

//-----------------------------------------------------------------------------

#ifndef RETAIL_BUILD

#include "Util\DebugChannel.h"

VOID RCmdDumpFX( int argc, char* argv[] )
{
	unsigned fxCount = ParticleManager.NumEffects();
	unsigned pCount = ParticleManager.NumParticles();

	const std::vector<ParticleEffect*>& fxList = ParticleManager.GetEffectList();

	DebugChannel.Printf("ParticleManager\n");
	DebugChannel.Printf("Num Effects = %d\n", fxCount);
	DebugChannel.Printf("Num Particles = %d\n", pCount);
	DebugChannel.Printf("\n");

	for (unsigned i=0; i<fxList.size(); ++i)
	{
		ParticleEffect* fx = fxList[i];
		const char* name = fx->GetArchetype()->GetName();
		DebugChannel.Printf("FX[%d] = %s\n", i, name);
	}
}

CONSOLE("FX", RCmdDumpFX, "print Particle FX stats");

#endif
