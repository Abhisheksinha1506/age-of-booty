#pragma once

//#include <xuiapp.h>
#include "Player\Adventure.h"

struct ChallengeSetup;

class XuiStartScreen : public CXuiSceneImpl
{
public:
	XUI_IMPLEMENT_CLASS( XuiStartScreen, L"StartScreen", XUI_CLASS_SCENE );

public:
	XuiStartScreen();
	virtual ~XuiStartScreen();

	static void RegisterControls();
	static XuiStartScreen* FromObject( HXUIOBJ hObj )
	{
		void *ptr = NULL;
		XuiElementGetUserData( hObj, &ptr );
		return (XuiStartScreen*)ptr;
	}


public:
	void SetChallenge( int adventureID, int challengeID, BYTE controllerIndex );

	HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);
	HRESULT OnDestroy();
	HRESULT OnNotifyPress(HXUIOBJ hObj, BOOL& bHandled);

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT( OnInit )
		XUI_ON_XM_DESTROY(OnDestroy)
		XUI_ON_XM_NOTIFY_PRESS(OnNotifyPress)
	XUI_END_MSG_MAP()

private:
	void SetInstance()
	{
		assert(m_hObj != NULL);
		// store THIS pointer in HXUIOBJ user data
		int hr = XuiElementSetUserData(m_hObj, this);
		assert(hr == 0);
	}

	void NavigateBack()
	{
		HXUIOBJ back = XuiSceneGetBackScene( m_hObj );
		if( back )
		{
			XuiSceneNavigateBack( m_hObj, back, XUSER_INDEX_FOCUS );
		}
		else
		{
			XuiDestroyObject( m_hObj );
		}
	}

private:

	XuiStateObject m_flavorArt[NUM_STARTSCREEN_ART];
	XuiStateObject m_flavorText[NUM_STARTSCREEN_TXT];
	XuiStateObject m_miniMap;
	XuiStateObject m_backButton;
	XuiStateObject m_forwardButton;

	BYTE m_controllerIndex;

	int m_adventureId;
	int m_challengeId;
};