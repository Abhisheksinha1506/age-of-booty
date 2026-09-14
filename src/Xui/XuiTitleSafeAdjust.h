#pragma once

#include "CustomXuiClass.h"

class XuiTitleSafeAdjust : public CustomXuiClass
{
public:
	XuiTitleSafeAdjust();
	virtual ~XuiTitleSafeAdjust();

	//virtual HRESULT CreateInstance( HXUIOBJ hObj );
	//virtual HRESULT DestroyInstance();

	virtual bool HandleInit( HXUIOBJ hObj );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );
	virtual bool OnSetFocus(XUIMessageSetFocus* msg);

	void __fastcall OnUpdate();

	FunctorSignal<XuiTitleSafeAdjust> SignInFunction()
	{
		return FunctorSignal<XuiTitleSafeAdjust>(this, &XuiTitleSafeAdjust::OnSignInChanged );
	}

	void __fastcall OnSignInChanged( BaseSignal* data );

private:
	EventSource& GetUpdateEventSource()
	{
		return Timing.TwentyPerSecond;
	}

	BaseFunctor0 GetUpdateFunctor()
	{
		return Functor<XuiTitleSafeAdjust>(this, &XuiTitleSafeAdjust::OnUpdate );
	}

	void InitializeMembers();
	void UpdateTitleSafe();

private:
	HXUIOBJ m_root;
	XuiStateObject m_dpadUpButton;
	XuiStateObject m_dpadDownButton;
	XuiStateObject m_dpadLeftButton;
	XuiStateObject m_dpadRightButton;
	XuiStateObject m_backButton;

	int m_width;
	int m_height;

	BYTE m_userIndex;
};