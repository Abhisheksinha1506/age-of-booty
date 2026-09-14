#pragma once

//#include <xuiapp.h>

//-----------------------------------------------------------------------------

class XuiSaveMessage : public CXuiSceneImpl
{
public: // Public member functions --------------------------------------------

	static void SignalSaveStarted();

	XUI_IMPLEMENT_CLASS(XuiSaveMessage, L"SaveMessage", XUI_CLASS_SCENE);

	XuiSaveMessage();
	virtual ~XuiSaveMessage();

	HRESULT OnInit(XUIMessageInit *pInitData, BOOL &bHandled);
	HRESULT OnDestroy(void);

protected: // Protected member functions --------------------------------------

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_DESTROY(OnDestroy)
	XUI_END_MSG_MAP()

	void __fastcall OnUpdate();

private:
	static float m_saveStartedSignalTime;
	static HXUIOBJ m_instance;
};
