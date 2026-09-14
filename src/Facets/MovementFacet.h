#pragma once

#include "BaseFacet.h"
#include "Config.h"

//-----------------------------------------------------------------------------
// Utilitiy class for interpolating network values to target values over time.
//-----------------------------------------------------------------------------

struct Interpolator
{
public:
	Interpolator()
	{
		m_value = m_targetValue = 0;
		m_rate = 0;
	}
	void Set(float val)
	{
		m_value = m_targetValue = val;
		m_rate = 0;
	}
	void operator= (float val)
	{
		Set(val);
	}
	operator float()
	{
		return m_value;
	}
	void SetTarget(float target, float time)
	{
		if (time > 0.05f)
		{
			float delta = target - m_value;
			if (fabs(delta) > 0.01f)
			{
				if (fabs(delta) > 0.5f)
				{
					WARNING( "Excessive delta of %0.2f", delta );
				}
				m_targetValue = target;
				m_rate = delta / time;
				return;
			}
		}
		Set(target);
	}
	void Update(float dt)
	{
		if (m_rate != 0)
		{
			m_value += m_rate * dt;
			if (m_rate > 0)
			{
				if (m_value >= m_targetValue)
				{
					m_value = m_targetValue;
					m_rate = 0;
				}
			}
			else if (m_rate < 0)
			{
				if (m_value <= m_targetValue)
				{
					m_value = m_targetValue;
					m_rate = 0;
				}
			}
		}
	}
private:
	float m_value;
	float m_targetValue;
	float m_rate;
};

//-----------------------------------------------------------------------------
// MovementFacet controls a ship moving smoothly between hexes
//-----------------------------------------------------------------------------

class MovementFacet : public BaseFacet
{
	DEFINE_CLASS_ID( MovementFacet );

public: // Public member functions ============================================

	MovementFacet();
	virtual ~MovementFacet();

	void Reset();
	void Update();
	void ClearEffects();

	void JumpTo( Point hex_pos );
	void MoveTo( Point hex_pos );

	void HandlePacket( const class ShipData& packet );

	float GetProgress()
	{
		return m_moveProgress;
	}
	bool IsMoving()
	{
		return (m_moveProgress != 1.0f);
	}
	bool IsNotMoving()
	{
		return (m_moveProgress == 1.0f);
	}

	bool CanMove();

	Point GetStart() { return m_start; }
	Point GetEnd() { return m_end; }

	float GetMoveRate();
	float GetTurnRate();	// radians per second

protected:

	void SetTargetAngle();

	void UpdateTurn();
	void UpdateWakeEffects();

	void RefreshBlocker();

private: // Private member variables ==========================================

	// Values that need to be sent across the network
	Point m_start;
	Point m_end;

	Interpolator m_moveProgress; // 0..1 how close to our current position we are.  Updates based on MoveRate

	float m_direction;
	float m_targetAngle;

	Matrix m_matrix;	// clean matrix with not distortion (ie. sinking)

	EntityId m_blocker;

	enum WakeEffectEnum
	{
		NoEffect,
		SlowWake,
		FastWake
	};
	EffectPointer m_wakeEffect;
	WakeEffectEnum m_cachedWakeType;	// Cached value of which wake effect to use
	float m_timeToNextCacheUpdate;		// to avoid calling GetFacet every frame
};
