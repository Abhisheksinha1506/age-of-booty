#include "stdafx.h"
#include "Particle.h"
#include "ParticleManager.h"

//-----------------------------------------------------------------------------

void Particle::Initialize(const EmitterArchetype* arch, const Vector4& origin, const Vector4& pos, const Vector4& vel)
{
	ASSERT(arch != NULL);

	m_dead = false;
	m_archetype = arch;
	m_time = 0;
	float lifeTime = arch->PickParticleLifeTime();
	ASSERT(lifeTime > 0);
	m_invLifeTime = 1.0f / lifeTime;

	m_initialAngle = (m_archetype->m_spin != 0) ? ParticleManager.PickRandom(0,2*PI) : 0;
	m_angle = m_initialAngle;
	m_angularVelocity = ParticleManager.PickRandom(-m_archetype->m_spin,m_archetype->m_spin);

	m_origin = origin;
	m_position = pos;
	m_velocity = vel;

	m_initialRadius = Vector4(pos - origin).Length();
}

//-----------------------------------------------------------------------------

float Particle::GetAge() const
{
	float age = m_time * m_invLifeTime;
	age = max(0,age);
	age = min(age,1);
    return age;
}

//-----------------------------------------------------------------------------

inline int FloatToByte (float t)
{
	int rgb = (int)(t*255);
	rgb = max(0,rgb);
	rgb = min(rgb,255);
	return rgb;
}

bool Particle::Update(float dt)
{
	ASSERT(m_archetype != NULL);

	m_time += dt;

	// Age = seconds
	float age = m_time;

	// T = Age Ratio (0..1)
	float t = age * m_invLifeTime;

    if (t < 0 || t >= 1.0f)
    {
        SetDead();
        return false;
    }

	m_size = m_archetype->m_size.Read(t);

	XRGB rgb = m_archetype->m_color.Read(t);
	float alpha = m_archetype->m_alpha.Read(t);
	int a = FloatToByte(alpha);
	m_color = rgb.ToInt() | (a << 24);

	m_angle += m_angularVelocity * dt;

	if (m_archetype->m_orbit == 0)
	{
		m_position += m_velocity * dt;
	}
	else // spiral position
	{
        float ratio = t;
        float radius = (1-ratio) * m_initialRadius;
        float sine, cosine;
		float spins = 2*PI * m_archetype->m_orbit;
        float wangle = m_initialAngle + ratio*ratio * spins;		// squared to accelerate rotation
		wangle = fmod(wangle, 2*XM_PI) - XM_PI;
        XMScalarSinCosEst(&sine, &cosine, wangle);
		//m_position = m_origin;
        m_position.x = m_origin.x + sine * radius;
        //m_position.y += 0; //m_origin.y;
        m_position.z = m_origin.z + cosine * radius;

		m_position.y += m_velocity.y * dt;
	}

	// Todo: arbitrary gravity vector?
	m_velocity.y += m_archetype->m_gravity*dt; // ASSUME: GRAVITY DIR = (0,1,0)

	// Todo: drag?
	// Vector4 drag_vec = NORMAL(m_velocity);
	// m_velocity += drag_vec * (m_archetype->m_drag * dt);

	// Alter position with sine wave
	if (m_archetype->m_sineForce > 0)
	{
		float angle = m_initialAngle + age * m_archetype->m_sineFreq;
		float sin, cos;
		angle = fmod(angle, 2*XM_PI) - XM_PI;
		XMScalarSinCosEst(&sin, &cos, angle);
		// Todo: *20 since dt stepping differs from editor?
		// consider separating the basePosition and distortion channels?
		// m_position = basePosition + distort;
		m_position.x += m_archetype->m_sineForce * 20 * sin * dt;
		m_position.z += m_archetype->m_sineForce * 20 * cos * dt;
	}

	return true;
}
