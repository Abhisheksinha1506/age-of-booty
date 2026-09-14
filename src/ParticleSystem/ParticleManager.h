#pragma once
#include "Particle.h"
#include "ParticleEffect.h"

#define EFFECT_ARCHETYPE(var,name)\
	static EffectArchetype* var = NULL; \
	if (var == NULL) \
	{ \
		var = ParticleManager.FindEffectByName(name); \
		if (var == NULL) WARNING("Unknown EffectArchetype = %s", name); \
	}

//-----------------------------------------------------------------------------

template <typename Type, unsigned Size> class Array
{
public:
	Array()
	{
		m_count = 0;
	}
	void Clear()
	{
		m_count = 0;
	}
	unsigned Count() const // number of active items in list
	{
		return m_count;
	}
	unsigned MaxSize() const // maximum size of array
	{
		return Size;
	}
	Type* Add()
	{
		if (m_count < Size)
		{
			return &m_list[ m_count++ ];
		}
		return NULL;
	}
	void SetCount(unsigned pos) // Warning: only use this if you are managing items externally!
	{
		ASSERT(pos <= Size);
		m_count = pos;
	}
	Type* Get(unsigned index)
	{
		if (index < m_count)
		{
			return &m_list[ index ];
		}
		return NULL;
	}
protected:
	unsigned m_count;
	Type m_list[Size];
};

//-----------------------------------------------------------------------------

#define MAX_PARTICLES (4096+4096)

//-----------------------------------------------------------------------------

struct ImageStrip // horizontal strip of images on a single texture
{
	D3DTexture* m_texture;	// pointer is owned by resource manager
	int m_imageSize;		// pixels = square dimensions of all images in strip
	float m_du;				// TexCoord delta = ImageSize / BitmapWidth
	float m_dv;				// TexCoord delta = ImageSize / BitmapHeight

	ImageStrip()
	{
		ZeroMemory(this,sizeof(*this));
	}
	void Initialize(D3DTexture* txm, int imageSize)
	{
		D3DSURFACE_DESC desc;
		if (txm != NULL && txm->GetLevelDesc(0,&desc) == S_OK)
		{
			m_texture = txm;
			m_imageSize = imageSize;
			ASSERT(desc.Width > 0 && desc.Height > 0);
			m_du = imageSize / (float)desc.Width;
			m_dv = imageSize / (float)desc.Height;
		}
		else
		{
			m_texture = NULL; // invalid
		}
	}
	inline float GetDU() const
	{
		return m_du;
	}
	inline float GetDV() const
	{
		return m_dv;
	}
};

//-----------------------------------------------------------------------------

// Singleton
extern class ParticleManagerClass ParticleManager;

class ParticleManagerClass : IRenderable
{
public:

	ParticleManagerClass()
	{
		assert(this == &ParticleManager); // Enforce Single instance!

		m_currentTime = 0;
		m_vertexBuffer = NULL;
		m_vertexBuffer2 = NULL;
		m_vertexCount = 0;

		m_indexBuffer = NULL;
		m_indexCount = 0;
	}

	// call once to load .fx file when app launches
	HRESULT Startup();

	void Shutdown();

	void DestroyAll();

	// load .efx particle effects file
	bool Load(const char* fname);

	void SetImageStrip(const char* imageFile, int imageSize);

	// dt = time delta in seconds
	void Update(float dt);

	void Draw();

	// Todo: protect?
	void Register(EffectArchetype* fx);
	void Register(EmitterArchetype* arch);

	EffectArchetype* FindEffect(CrcValue effectId);
	EmitterArchetype* FindEmitter(CrcValue emitterId);

	EffectArchetype* FindEffectByName(const char* effectName)
	{
		EffectArchetype* fx = FindEffect( CRC32(effectName) );
		if (fx == NULL)
		{
			WARNING("ParticleEffect '%s' not found.", effectName);
		}
		return fx;
	}
	EmitterArchetype* FindEmitterByName(const char* emitterName)
	{
		return FindEmitter( CRC32(emitterName) );
	}

	// returns a pointer owned by the manager
	// or NULL if the 
	ParticleEffect* CreateEffect(EffectArchetype* arch);

	// this will verify that the pointer is valid
	// otherwise you can just call fx->SetDead()
	void DestroyEffect(ParticleEffect* fx);

	ParticleEffect* CreateEffect(CrcValue effectId)
	{
		EffectArchetype* arch = FindEffect(effectId);
		if (arch != NULL)
		{
			return CreateEffect(arch);
		}
		return NULL;
	}

	float GetTime() const
	{
		return m_currentTime;
	}

	Particle* CreateParticle(EmitterArchetype* arch, const Vector4& origin, const Vector4& pos, const Vector4& vel);

	float PickRandom(float min, float max)
	{
		return m_random.NextFloat(min,max);
	}

	// return the number of active particles
	unsigned NumParticles() const
	{
		return m_particleList.Count();
	}

	// return the number of active particle effects
	unsigned NumEffects() const
	{
		return m_activeList.size();
	}

	const std::vector<ParticleEffect*>& GetEffectList()
	{
		return m_activeList;
	}

protected:

	// IRenderable
	void Render();

	void UpdateVertexBuffer();
	void UpdateIndexBuffer();

private:

    RandomGenerator<CustomRand> m_random;

	float m_currentTime;

	// custom .fx file for rendering particles
	GameEffect m_effect;

	ImageStrip m_imageStrip;

	IDirect3DVertexBuffer9 * m_vertexBuffer;
	unsigned m_vertexCount; // number of vertices ready to draw
	IDirect3DVertexBuffer9 * m_vertexBuffer2;

	IDirect3DIndexBuffer9 * m_indexBuffer;
	unsigned m_indexCount;

	// archetypes
	std::vector<EffectArchetype*> m_effectList;
	std::vector<EmitterArchetype*> m_emitterList;

	// active list of particle emitters
	std::vector<ParticleEffect*> m_activeList;

	// active list of particles
	Array<Particle,MAX_PARTICLES> m_particleList;
};

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

struct EffectPointer
{
public:
	EffectPointer()
	{
		m_effect = NULL;
	}
	~EffectPointer()
	{
		Set(NULL);
	}
	void Set( ParticleEffect* fx )
	{
		if (fx != m_effect)
		{
			if (m_effect != NULL)
			{
				m_effect->UnlockPointer();
			}
			m_effect = fx;
			if (m_effect != NULL)
			{
				m_effect->LockPointer();
			}
		}
	}
	void operator=( ParticleEffect* fx )
	{
		Set( fx );
	}
	void Clear()
	{
		Set( NULL );
	}
	bool IsValid() const
	{
		return (m_effect != NULL);
	}
	bool IsNull() const
	{
		return (m_effect == NULL);
	}
	operator ParticleEffect* ()
	{
		return m_effect;
	}
	ParticleEffect* operator ->()
	{
		return m_effect;
	}
	void DestroyAndClear()
	{
		if (m_effect != NULL)
		{
			ParticleEffect* tmp = m_effect;
			Set( NULL );
			ParticleManager.DestroyEffect( tmp );
		}
	}
private:
	ParticleEffect* m_effect;
};

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

struct Projectile
{
	Vector4 m_initialPosition;
	Vector4 m_endPosition;
	Vector4 m_velocity;
	float m_time;
	float m_endTime;
	EffectPointer m_effect;
	EffectArchetype* m_hitEffect;

	void ReleaseEffect()
	{
		//Todo: equivalent?
		//DestroyAndClear();
		if (m_effect.IsValid())
		{
			// allow ParticleManager to delete
			m_effect->SetDead();
			m_effect.Clear(); 
		}
	}
};

// Singleton
extern class ProjectileManagerClass ProjectileManager;

	struct TrajectoryInfo
	{
		Vector4 trajectory;	// direction
		float velocity;		// velocity
		float time;			// flight time to reach target
	};

class ProjectileManagerClass
{
public:

	ProjectileManagerClass()
	{
		assert(this == &ProjectileManager); // Enforce Single instance!
	}

	void Clear();
	void Update(float dt);
	void CreateProjectile(const Vector4& src, const Vector4& dst, EffectArchetype* hitFX);

	static void GetTrajectory(const Vector4& source, const Vector4& target, __out TrajectoryInfo& result);

private:

	std::vector<Projectile> m_bulletList;
};