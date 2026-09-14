#pragma once

#include "CustomXuiClass.h"
//#include <xuiapp.h> // CXuiListImpl
#include <queue>

class GameHintInfo
{
public:
	GameHintInfo( PlayerId player, unsigned int titleId, unsigned int messageId, const WCHAR* imagePath );
	~GameHintInfo();

	const WCHAR* GetImagePath() { return m_hintImage; }

	const PlayerId m_playerId;
	const unsigned int m_titleId;
	const unsigned int m_messageId;

private:

	WCHAR* m_hintImage;
};

//-----------------------------------------------------------------------------

class XuiGameHint : public CXuiSceneImpl
{
public:

	XUI_IMPLEMENT_CLASS( XuiGameHint, L"GameHint", XUI_CLASS_SCENE );

public: // Public member functions --------------------------------------------

	XuiGameHint();
	virtual ~XuiGameHint();

	static void Signal( BaseSignal &sig ); 

public: // Protected member functions --------------------------------------

	virtual HRESULT CreateInstance( HXUIOBJ hObj );

	HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);
	HRESULT OnDestroy();
	HRESULT OnNotifyPress(HXUIOBJ hObjSource, BOOL& bHandled);

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_DESTROY(OnDestroy)
		XUI_ON_XM_NOTIFY_PRESS(OnNotifyPress)
	XUI_END_MSG_MAP()

	BYTE GetUserIndex();

private: // Private member functions ------------------------------------------

private: // Private member variables ------------------------------------------
	static XuiGameHint* m_instance;

	typedef std::queue<GameHintInfo*> GameHintInfoQueue;
	static GameHintInfoQueue m_gameHintInfoQueue;

	PlayerId m_playerId;

	XuiStateObject GameHintTitle;
	XuiStateObject GameHintMessage;
	XuiStateObject OkButton;
	XuiStateObject DisableGameHintsButton;
};