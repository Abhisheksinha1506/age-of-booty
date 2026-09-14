#pragma once

//#include <xuiapp.h> // CXuiSceneImpl

//-----------------------------------------------------------------------------

class TrialUpsellDialog : public CXuiSceneImpl
{
public:
	XUI_IMPLEMENT_CLASS( TrialUpsellDialog, L"TrialUpsellDialog", XUI_CLASS_SCENE );

public: // Public member functions --------------------------------------------

	TrialUpsellDialog()
	{
	}

	HRESULT OnNotifyPressEx(HXUIOBJ hObj, XUINotifyPress *msg, BOOL &bHandled);

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_NOTIFY_PRESS_EX(OnNotifyPressEx)
	XUI_END_MSG_MAP()
};
