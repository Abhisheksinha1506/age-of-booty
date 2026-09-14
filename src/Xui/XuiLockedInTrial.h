#pragma once

#include "CustomXuiClass.h"
//#include "xuiapp.h" // CXuiControlImpl

//-----------------------------------------------------------------------------
// Allow multiple instances of this control
class XuiLockedInRestrictedTrial : public CXuiSceneImpl
{
public: // Public member functions --------------------------------------------
    XUI_IMPLEMENT_CLASS(XuiLockedInRestrictedTrial, L"LockedInRestrictedTrial", XUI_CLASS_SCENE);

    XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_RENDER(OnRender)
    XUI_END_MSG_MAP()

	XuiLockedInRestrictedTrial() {};
	~XuiLockedInRestrictedTrial() {};

protected: // Protected member functions --------------------------------------
	HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);
	HRESULT OnRender(XUIMessageRender* data, BOOL& handled);
};


//-----------------------------------------------------------------------------
// Allow multiple instances of this control
class XuiLockedInUnrestrictedTrial : public CXuiSceneImpl
{
public: // Public member functions --------------------------------------------
    XUI_IMPLEMENT_CLASS(XuiLockedInUnrestrictedTrial, L"LockedInUnrestrictedTrial", XUI_CLASS_SCENE);

    XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_RENDER(OnRender)
    XUI_END_MSG_MAP()

	XuiLockedInUnrestrictedTrial() {};
	~XuiLockedInUnrestrictedTrial() {};

protected: // Protected member functions --------------------------------------
	HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);
	HRESULT OnRender(XUIMessageRender* data, BOOL& handled);
};