#pragma once

#include "CustomXuiClass.h"

class CombatFacet;
class ShopFacet;

//-----------------------------------------------------------------------------

class XuiInGameMenu : public CXuiSceneImpl
{
public:

	XUI_IMPLEMENT_CLASS( XuiInGameMenu, L"InGameMenu", XUI_CLASS_SCENE );

public: // Public member functions --------------------------------------------

	XuiInGameMenu();
	virtual ~XuiInGameMenu();

	static void RegisterControls();

	static void Signal( BaseSignal &sig );

	HRESULT OnCreate();

public: // Protected member functions --------------------------------------

	HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);
	HRESULT OnDestroy();
	HRESULT OnNotifyPress(HXUIOBJ hObjSource, BOOL& bHandled);

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_DESTROY(OnDestroy)
		XUI_ON_XM_NOTIFY_PRESS(OnNotifyPress)
	XUI_END_MSG_MAP()

private: // Private member functions ------------------------------------------

	HRESULT BuildList();

private: // Private member variables ------------------------------------------

	// there is some confusion because XUI and the Game are independently reading gamepad input
	// this value is used to recognize that an OnPress event occured immediately after initialize
	// the button press is ignored, because it is the same event that opened the panel
	DWORD m_initTicks;

	PlayerId m_playerId;

	BYTE m_userIndex; // controller index used for Xui lock

	XuiStateObject MenuTab; //the tab scene that holds both the options and player menu
	XuiStateObject BackButton;
	XuiStateObject VariableButtons; //the last 4 buttons can be varying combinations
	XuiStateObject PauseText; // TCR requirement
};
