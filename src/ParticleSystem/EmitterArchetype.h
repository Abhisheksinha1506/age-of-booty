#pragma once
#include "FxEntity.h"

//-----------------------------------------------------------------------------

class EmitterArchetype : public FxEntity
{
public:

	enum EmitShape
	{
		Sphere,
		Cone,
		Ring,
		Box,
	};

	EmitShape		m_emitShape;	// area where particles appear
	Vector4			m_emitOffset;
	float			m_emitDelay;	// delay before emitter starts
	float			m_emitTime;		// lifetime of emitter in seconds
	float			m_emitRate;		// number of emissions per second
	int				m_emitCount;	// number of particles per emission
	float			m_emitAngle;	// for Cone emitter
	float			m_emitRange;	// for Ring/Box emitter
	FxCurve<float>	m_emitSpeed;	// initial speed of particles

	float			m_lifeTime;		// lifetime of particles in seconds
	float			m_lifeExtra;	// random additive to particle lifetime
	FxCurve<float>	m_size;
	FxCurve<XRGB>	m_color;
	FxCurve<float>	m_alpha;		// Todo: optimize by combining with 32-bit color?
	float			m_spin;			// angular velocity = radians per second
	float			m_gravity;
	float			m_orbit;
	float			m_sineFreq;
	float			m_sineForce;
	int				m_image;

	RFX_BEGIN(EmitterArchetype)
		EFX_FLOAT	("Emit.Delay", m_emitDelay, 0 )
		EFX_FLOAT	("Emit.LifeTime", m_emitTime, 0 )
		EFX_FLOAT	("Emit.Rate", m_emitRate, 0 )
		EFX_INT		("Emit.Count", m_emitCount, 1 )
		EFX_FLOAT	("Emit.Range", m_emitRange, 0 )
		EFX_FLOAT	("Emit.Angle", m_emitAngle, 0 )
		EFX_FLOAT	("Particle.LifeTime", m_lifeTime, 0 )
		EFX_FLOAT	("Particle.LifeExtra", m_lifeExtra,	0 )
		EFX_FLOAT	("Particle.Spin", m_spin, 0 )
		EFX_FLOAT	("Particle.Gravity", m_gravity,	0 )
		EFX_FLOAT	("Particle.Orbit", m_orbit,	0 )
		EFX_FLOAT	("Particle.SineFreq", m_sineFreq, 0 )
		EFX_FLOAT	("Particle.SineForce", m_sineForce,	0 )
		EFX_INT		("Particle.Image", m_image, 0 )
	RFX_END(EmitterArchetype)

	FxCurve<int>* GetCurveInt(const char* prop);
	FxCurve<float>* GetCurveFloat(const char* prop);
	FxCurve<XRGB>* GetCurveRGB(const char* prop);

/*
	Name = Emit2
	Emit.Shape = Sphere
	Emit.LifeTime = 2
	Emit.Rate = 10
	Emit.Count = 1
	Emit.Speed = 1, 1, 1, 1, 1, 1, 1
	Emit.Range = 10
	Emit.Angle = 0
	Particle.LifeTime = 4
	Particle.LifeExtra = 0
	Particle.Size = 1, 1, 1, 1, 1, 1, 1
	Particle.Spin = 0
	Particle.RGB = -16777216, -1, -16777216, -1, -16777216, -394759, -16777216
	Particle.Alpha = 1, 1, 1, 1, 1, 0.5, 0
	Particle.Gravity = 0
	Particle.SineFreq = 1
	Particle.SineForce = 0
	Particle.Image = 2
*/

public:

	EmitterArchetype()
	{
		REFLECT_INITIALIZE();
		SetDefaults();
	}

	void SetDefaults()
	{
		m_emitShape = Sphere;
		m_emitOffset = Vector4::Zero;
		m_emitDelay = 0;
		m_emitTime = 0;
		m_emitRate = 0;
		m_emitCount = 1;
		m_lifeTime = 0;
		m_lifeExtra = 0;
		m_gravity = 0;
		m_sineFreq = 0;
		m_sineForce = 0;
		m_image = 0;
	}

	void Validate()
	{
	/* latest plunder data contains effects that don't meet these criteria
		ASSERT(m_emitTime >= 0);
		ASSERT(m_emitDelay >= 0);
		ASSERT(m_emitRate > 0);
		ASSERT(m_emitCount > 0);
		ASSERT(m_lifeTime > 0);
		ASSERT(m_image >= 0);
	*/
	}

	static EmitShape ToShape(const char* value)
	{
		if (stricmp(value,"Sphere") == 0) return EmitShape::Sphere;
		if (stricmp(value,"Box") == 0) return EmitShape::Box;
		if (stricmp(value,"Ring") == 0) return EmitShape::Ring;
		if (stricmp(value,"Cone") == 0) return EmitShape::Cone;
		ERROR("Invalid EmitShape name = %s\n", value);
		return EmitShape::Sphere;
	}

	void SetProperty(char* line, int lineSize);

	float GetEmitterLifeTotal() const // emitter duration
	{
		return m_emitDelay + m_emitTime;
	}
	float PickParticleLifeTime() const
	{
		float result = m_lifeTime;
		if (m_lifeExtra > 0)
		{
			result += Global.Random.NextFloat( m_lifeExtra );
		}
#ifndef RETAIL_BUILD
		if (m_lifeTime < 0.01f)
		{
			WARNING("Emitter will generate particles with zero life?\n");
		}
#endif
		return result;
	}
	float GetEmitDelta() const
	{
		if (m_emitRate > 0)
		{
			return 1.0f / m_emitRate;
		}
		return 1e9; // ERROR: Infinity?
	}
};
