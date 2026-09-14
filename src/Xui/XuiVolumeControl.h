#pragma once

#include "CustomXuiClass.h"

class XuiVolumeControl : public CustomXuiClass
{
public:
	XuiVolumeControl();

protected:
	virtual bool HandleInit( HXUIOBJ hObj , void* input );
	virtual void HandleDestroy( HXUIOBJ hObj );
	
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

	virtual bool HandleValueChanged( HXUIOBJ hObj, int value );

	FunctorSignal<XuiVolumeControl> SignInFunction()
	{
		return FunctorSignal<XuiVolumeControl>(this, &XuiVolumeControl::OnSignInChanged );
	}

	void __fastcall OnSignInChanged( BaseSignal* data );

private:
	HXUIOBJ m_root;
	XuiStateObject	m_volumeSlider;
	XuiStateObject	m_backButton;
	XuiStateObject	m_lowDetailButton;
	XuiStateObject	m_fullScreenButton;
	XuiStateObject	m_640x480Button;
	XuiStateObject	m_800x600Button;
	XuiStateObject	m_1024x768Button;
	XuiStateObject	m_1280x720Button;
	XuiStateObject	m_1152x720Button;
	XuiStateObject	m_CheckedButton;

	//[slider max] - [slider min], 0 for invalid
	unsigned m_range;
};