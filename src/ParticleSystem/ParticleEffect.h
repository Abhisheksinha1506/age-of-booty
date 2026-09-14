#pragma once

class EmitterArchetype;
class EffectArchetype;

//-----------------------------------------------------------------------------

class ParticleEffect
{
public:
	ParticleEffect()
	{
		m_archetype = NULL;
		m_time = 0;
		m_dead = false;
		m_managed = true; // default owned by ParticleManager
	}
	bool IsActive() const
	{
		return !m_dead;
	}
	bool IsDead() const
	{
		return m_dead;
	}
	void SetDead()
	{
		m_dead = true;
	}
	void SetTransform(const Matrix& mat)
	{
		m_transform = mat;
	}
	const Matrix& GetTransform()
	{
		return m_transform;
	}
	EffectArchetype* GetArchetype()
	{
		return m_archetype;
	}

	// return relative time (after optional delay) in seconds
	float GetEmitterAge(const EmitterArchetype* emit);

	void GetEmitRay(const EmitterArchetype* emit, Vector4& pos, Vector4& dir);
	void EmitSphere(const EmitterArchetype* emit, Vector4& pos, Vector4& dir);
	void EmitCone(const EmitterArchetype* emit, Vector4& pos, Vector4& dir);
	void EmitRing(const EmitterArchetype* emit, Vector4& pos, Vector4& dir);
	void EmitBox(const EmitterArchetype* emit, Vector4& pos, Vector4& dir);

	void Initialize(EffectArchetype* arch)
	{
		m_transform = Matrix::Identity;
		m_time = 0;
		m_archetype = arch;
		m_dead = false;
	}

	void Update(float dt);

	bool IsManaged() const // returns (true) if managed by ParticleManager (false) if pointer is being held externally
	{
		return m_managed;
	}

	void LockPointer()
	{
		SetManaged( false ); // managed externally
	}
	void UnlockPointer()
	{
		SetManaged( true ); // managed internally
	}

	// Warning: use this function sparingly!
	// It can causes the effect visuals to snap abruptly. 
	// (ex. allow whirlpool time to be extended)
	void SetTime( float t )
	{
		ASSERT(m_dead == false);
		ASSERT(t >= 0);
		m_time = t;
	}

protected:

	// Use this to inform the ParticleManager who will handle deleting the effect
	//	true = ParticleManager owns effect
	//	false = externally managed effect
	void SetManaged(bool flag)
	{
		m_managed = flag;
	}

private:

	Matrix m_transform; // position and orientation
	float m_time;		// age in seconds since creation(0)
	EffectArchetype* m_archetype;

	bool m_dead; // true = dead, stop emitting particles, ready to be removed from list

	// if (true) effect will be deleted up completion
	bool m_managed; // true = pointer owned by ParticleManager
};