#pragma once

//#include <xuiapp.h> // CXuiListImpl

//-----------------------------------------------------------------------------

class XuiTrialStatus : public CXuiTabSceneImpl
{
public:

	XUI_IMPLEMENT_CLASS( XuiTrialStatus, L"TrialStatus", XUI_CLASS_TABSCENE );

public:

	HRESULT OnRender(XUIMessageRender* data, BOOL& handled);

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_RENDER(OnRender)
	XUI_END_MSG_MAP()
};
