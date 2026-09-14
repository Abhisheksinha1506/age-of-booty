#include "stdafx.h"
#include "PlayerController.h"
#include "Util\Timing.h"

PlayerController::PlayerController ()
{
	m_index = 0; // default
	m_lastVibe.wLeftMotorSpeed = 0;
	m_lastVibe.wRightMotorSpeed = 0;

	// Note: reduced Update frequency since calling it each frame
	// (especially 100fps in release) produces ERROR_BUSY messages.
	Functor<PlayerController> func(this, &PlayerController::UpdateVibration);
	Timing.TwentyPerSecond.Request(func);
}

PlayerController::~PlayerController ()
{
	Functor<PlayerController> func(this, &PlayerController::UpdateVibration);
	Timing.TwentyPerSecond.Cancel(func);
}

//-----------------------------------------------------------------------------

#ifndef RETAIL_BUILD
bool g_VibrationsDisabled = false;
#endif

void PlayerController::UpdateVibration()
{
	float low_freq_motor = 0.0f;
	float high_freq_motor = 0.0f;

	if( !Game.IsPaused() && !Game.IsOver() )
	{
		if( !m_vibrations.empty() )
		{
			float now = Global.GetTime();

			std::vector<VibrationList::iterator> kill_list;
			FOREACH( VibrationList, m_vibrations, it )
			{
				if( it->InRange( now ) )
				{
					low_freq_motor += it->SampleLowFreqMotor( now );
					high_freq_motor += it->SampleHighFreqMotor( now );
				}
				else
				{
					kill_list.push_back( it );
				}
			}
			for( unsigned i = 0; i < kill_list.size(); i++ )
			{
				m_vibrations.erase( kill_list[i] );
			}
		}
	}

	XINPUT_VIBRATION vibration;
	vibration.wLeftMotorSpeed = (WORD)(Math::Clamp(low_freq_motor, 0.0f, 1.0f) * 65535.0f);
	vibration.wRightMotorSpeed = (WORD)(Math::Clamp(high_freq_motor, 0.0f, 1.0f) * 65535.0f);

#ifndef RETAIL_BUILD
	// Support for Debug Console 'ToggleVibration' command
	if( g_VibrationsDisabled )
	{
		vibration.wLeftMotorSpeed = 0;
		vibration.wRightMotorSpeed = 0;
	}
#endif

	if (SetVibration( vibration ) == false)
	{
		// busy... ok, it will be set next update
	}
}

//-----------------------------------------------------------------------------

bool PlayerController::SetVibration (XINPUT_VIBRATION& vibration)
{
#if 0
	// Don't bother setting until there's a change.
	if (memcmp(&vibration,&m_lastVibe,sizeof(vibration)) != 0)
	{
		ATG::GAMEPAD *pad = GetGamePad();
		HRESULT hr = XInputSetState( pad->dwUserIndex, &vibration );
		if (hr == S_OK)
		{
			m_lastVibe = vibration;
		}
		else if (hr == ERROR_BUSY)
		{
			// Note: wireless controllers can have long busy periods!
			WARNING("Vibration is BUSY right now.\n");
			return false;
		}
	}
#endif
	return true;
}

//-----------------------------------------------------------------------------

bool PlayerController::IsVibrating( int vibeId )
{
	for (VibrationList::iterator it=m_vibrations.begin(); it!=m_vibrations.end(); ++it)
	{
		VibrationCurve& c = *it;
		if (c.IsValue(vibeId))
		{
			return true;
		}
	}
	return false;
}

void PlayerController::AddVibration( int vibeId, const VibrationArchetype& arch )
{
	if( !Game.IsOver() )
	{
		VibrationCurve copy(vibeId, &arch, Global.GetTime());
		m_vibrations.push_back( copy );
	}
}

void PlayerController::RemoveVibration( int vibeId )
{
	// not supported yet
}

//-----------------------------------------------------------------------------

void PlayerController::StopVibration()
{
	m_vibrations.clear();

	// Try to immediately stop.
	XINPUT_VIBRATION vibration;
	vibration.wLeftMotorSpeed = 0;
	vibration.wRightMotorSpeed = 0;

	if (SetVibration( vibration ) == false)
	{
		// busy... ok, it will be set next update
	}
}
