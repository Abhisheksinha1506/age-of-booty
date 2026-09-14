#pragma once

#include <list>
#include "Util\Curve.h"
#include "ATG\AtgInput.h"

typedef std::list<VibrationCurve> VibrationList;

class PlayerController
{
public:

	static const unsigned Max = 4;

	PlayerController ();
	~PlayerController();

	void Initialize(unsigned which)
	{
		m_index = which;
	}

	ATG::GAMEPAD* GetGamePad()
	{
		return ATG::Input::GetPad(m_index);
	}

	void __fastcall UpdateVibration();

	unsigned GetIndex()
	{
		return m_index;
	}

	bool IsVibrating( int vibeId );
	void AddVibration( int vibeId, const VibrationArchetype& arch );
	void RemoveVibration( int vibeId );

	void StopVibration();

private:

	bool SetVibration (XINPUT_VIBRATION& vibe);

private:

	unsigned m_index; // controller index = [ 0,1,2,3 ]

	XINPUT_VIBRATION m_lastVibe;

	VibrationList m_vibrations;
};
