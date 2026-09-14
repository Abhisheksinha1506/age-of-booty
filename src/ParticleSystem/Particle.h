#pragma once
#include "Util\Vector.h"
#include "EmitterArchetype.h"

class Particle
{
public: // Public Interface

    /// <summary>
    /// Returns true if the Particle has expired.
    /// </summary>
    bool IsExpired() const
    {
        return m_dead;
    }

    /// <summary>
	/// Returns the age of the Particle in the range (0..1)
    /// </summary>
    float GetAge() const;

public: // Constructors & Methods

    Particle()
    {
		m_dead = true; // force user to call Initialize!
    }

	void Initialize(const EmitterArchetype* arch, const Vector4& origin, const Vector4& pos, const Vector4& vel);

	inline void SetDead()
	{
		m_dead = true;
	}

	D3DCOLOR GetColor() const
	{
		return m_color;
	}
	const Vector4& GetPosition() const
	{
		return m_position;
	}

	float GetAngle() const
	{
		return m_angle;
	}

	int GetImageIndex() const
	{
		return m_archetype->m_image;
	}

	float GetSize() const
	{
		return m_size;
	}

    bool Update(float time);

public: // Public Fields

private: // Private Fields

	Vector4 m_origin; //initialPosition;

	const EmitterArchetype* m_archetype;

    float m_time;		// time from ParticleManager when particle was created

	float m_invLifeTime;	// particles life-time can vary from value in archetype
	float m_initialAngle;
	float m_angularVelocity;

	float m_initialRadius;	// used for Orbit particles

// Render state variables

	D3DCOLOR m_color;

	float m_size; // radius of square particle in world units

	float m_angle; // current 2d rotation in radians

    Vector4 m_position; // current world position of the Particle.

	Vector4 m_velocity; // current velocity of the Particle.

// Unaligned

    bool m_dead;			// true = particle expired
};
