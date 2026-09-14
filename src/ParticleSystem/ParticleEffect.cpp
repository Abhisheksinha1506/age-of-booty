#include "stdafx.h"
#include "ParticleEffect.h"
#include "Util\Parse.h"
#include "ParticleManager.h"
#include "EffectArchetype.h"

//-----------------------------------------------------------------------------

float ParticleEffect::GetEmitterAge(const EmitterArchetype* emit)
{
    // emitters can have a delay before starting
    // the age is zero for this period of time
	float startTime = emit->m_emitDelay;
    float age = m_time - startTime;
	return max(0, age);
}

//-----------------------------------------------------------------------------

Vector4 Random_XZ_Vector(float radius)
{
	float phi = ParticleManager.PickRandom(0, 2 * XM_PI);
	float sinAngle;
	float cosAngle;
	XMScalarSinCos(&sinAngle, &cosAngle, phi);
	// Note: sin/cos produce a normalized 2d vector
	float x = sinAngle * radius;
	float z = cosAngle * radius;
	return Vector4(x,0,z,0);
}

Vector4 Random_XZ_Circle(float circleRadius)
{
	// Allow (range) to specify filled circle instead of a point
	if (circleRadius > 0)
	{
		float rad = ParticleManager.PickRandom(0,circleRadius);
		return Random_XZ_Vector(rad);
	}
	return Vector4::Zero;
}

// return random 3d vector (unit length)
Vector4 Random_Vector()
{
	float y = ParticleManager.PickRandom(-1,+1);
	float phi = ParticleManager.PickRandom(0, 2 * XM_PI);
	// unit length means x*x + y*y + z*z == 1
	// (x*x + z*z) = 1 - y*y
	// square root to compensate for the squaring
	float len = Math::Sqrt(1 - y*y);
	Vector4 dir = Random_XZ_Vector(len);
	// the vector is already unit length
	dir.y = y;
	return dir;
}

//-----------------------------------------------------------------------------

void ParticleEffect::EmitSphere(const EmitterArchetype* emit, Vector4& pos, Vector4& dir)
{
	// result is unit length
	dir = Random_Vector();

	Vector4 rel = emit->m_emitOffset;

	// Allow (range) to specify sphere vs. point
	if (emit->m_emitRange > 0)
	{
		// emit from a full sphere
		float radius = ParticleManager.PickRandom(0,emit->m_emitRange);
		rel += dir * radius;
	}

	rel.w = 1; // convert Vector3 -> Vector4 so transform adds translation
	pos = Vector4::Transform(rel, m_transform);
}

//-----------------------------------------------------------------------------

Vector4 TransformParticle(const Vector4& rel, const Matrix& transform)
{
	Vector4 off = rel;
	off.w = 1; // convert Vector3 -> Vector4 so transform adds translation
	return Vector4::Transform(off, transform);
}

void ParticleEffect::EmitCone(const EmitterArchetype* emit, Vector4& pos, Vector4& dir)
{
	// Rotate Y-axis (firing vector) around random XZ-axis
	const Vector4& up = Vector4::UnitY;
	Vector4 xz = Random_XZ_Vector(1.0f);
	Vector4 axis = Vector4::Cross(xz, up);
	float angle = ParticleManager.PickRandom(0, emit->m_emitAngle * 0.5f);
	Matrix rot;
	Matrix::CreateFromAxisAngle(&rot, axis, -angle);
	dir = Vector4::Transform(up, rot);

	// Allow (range) to specify point or filled circle
	Vector4 rel = Random_XZ_Circle(emit->m_emitRange);
	rel += emit->m_emitOffset;
	pos = TransformParticle(rel, m_transform);
}

//-----------------------------------------------------------------------------

void ParticleEffect::EmitRing(const EmitterArchetype* emit, Vector4& pos, Vector4& dir)
{
	// Todo: thickness of ring?
	Vector4 rel = Random_XZ_Vector(emit->m_emitRange);
	rel += emit->m_emitOffset;
	pos = TransformParticle(rel, m_transform);

	// Todo: m_emitAngle?
	dir = Vector4(0,1,0,0);
}

//-----------------------------------------------------------------------------

void ParticleEffect::EmitBox(const EmitterArchetype* emit, Vector4& pos, Vector4& dir)
{
	Vector4 rel = emit->m_emitOffset;

	float range = 0.5f*emit->m_emitRange;
    float h = ParticleManager.PickRandom(-range, +range);
    float v = ParticleManager.PickRandom(-range, +range);
	rel.x += h;
	rel.z += v;

	pos = TransformParticle(rel, m_transform);

	// Todo: m_emitAngle?
	dir = Vector4(0,1,0,0);
}

//-----------------------------------------------------------------------------

void ParticleEffect::GetEmitRay(const EmitterArchetype* emit, Vector4& pos, Vector4& dir)
{
	switch(emit->m_emitShape)
	{
	default:
	case EmitterArchetype::Sphere:
		EmitSphere(emit,pos,dir);
		break;
	case EmitterArchetype::Cone:
		EmitCone(emit,pos,dir);
		break;
	case EmitterArchetype::Box:
		EmitBox(emit,pos,dir);
		break;
	case EmitterArchetype::Ring:
		EmitRing(emit,pos,dir);
		break;
	}
}

//-----------------------------------------------------------------------------

void ParticleEffect::Update(float dt)
{
	if (m_archetype == NULL)
	{
		ERROR("ParticleEffect not initalized!");
		SetDead();
		return;
	}
	if (!IsDead() && (dt > 0))
	{
		bool expire = false;
		float lastTime = m_time;
		m_time += dt;
		float maxTime = m_archetype->GetLifetime();
		bool limited = (maxTime > 0); // LifeTime (0) is used for infinite effects.
		if (limited && m_time >= maxTime)
		{
			// allow effect to emit final particles
			m_time = maxTime; // clamp to limit the emission
			expire = true;
		}
		unsigned count = m_archetype->NumEmitters();
		for (unsigned i=0; i<count; ++i)
		{
			CrcValue eid = m_archetype->GetEmitter(i);
			EmitterArchetype* arch = ParticleManager.FindEmitter(eid);
			if (arch != NULL)
			{
				float t0 = lastTime - arch->m_emitDelay;
				float t1 = m_time - arch->m_emitDelay;

				t0 = Math::Max<float>(0,t0);
				t1 = Math::Max<float>(0,t1);

				if (arch->m_emitTime > 0)
				{
					t0 = Math::Min<float>(t0,arch->m_emitTime);
					t1 = Math::Min<float>(t1,arch->m_emitTime);
				}

				float delta = arch->GetEmitDelta();
				// use ceiling to move emission to start of interval
				int di = (int)(ceil(t1 / delta) - ceil(t0 / delta));
				if (di > 0)
				{
					int newParticles = di * arch->m_emitCount;

					if ( gApp->m_LowDetail )
					{
						newParticles = __max( 1, newParticles>>2 );
					}
				/*
					if (newParticles > 15)
					{
						WARNING("NewParticles = %d... is this right?", newParticles);
					}
				*/
					float ageRatio = 0;
					if (arch->m_emitTime > 0)
					{
						float emitAge = GetEmitterAge(arch);
						ageRatio =  emitAge / arch->m_emitTime;
						ageRatio = min(ageRatio,1.0f);
					}

					Vector4 pos, dir, vel;
					for (int s=0; s<newParticles; ++s)
					{
						GetEmitRay(arch, pos, dir);
						float speed = arch->m_emitSpeed.Read(ageRatio);
						vel = speed * dir;

						Vector4 origin = TransformParticle( arch->m_emitOffset, m_transform);

						ParticleManager.CreateParticle( arch, origin, pos, vel );
					}
				}
			}
		} // for

		if (expire)
		{
			SetDead();
			return;
		}
	}
}
