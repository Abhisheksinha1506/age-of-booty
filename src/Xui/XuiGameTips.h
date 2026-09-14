#pragma once

//#include <xuiapp.h> // CXuiListImpl

//-----------------------------------------------------------------------------

class XuiGameTips : public CXuiTabSceneImpl
{
public:

	XUI_IMPLEMENT_CLASS( XuiGameTips, L"GameTips", XUI_CLASS_TABSCENE );

public:

	HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);

	HRESULT OnDestroy();

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_DESTROY(OnDestroy)
	XUI_END_MSG_MAP()

protected:

	void SelectTab();

	void __fastcall OnTimer();

private:

	unsigned m_counter;

};