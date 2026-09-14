#pragma once

#include "CustomXuiClass.h"

#define kQuitGameConfirmationDialogPackageName "QuitDialog.xur"

//-----------------------------------------------------------------------------

// aka "Exit Game?" dialog
class XuiQuitDialog : public CXuiSceneImpl // aka XuiExitGame
{
public: // Public member functions --------------------------------------------

	XUI_IMPLEMENT_CLASS( XuiQuitDialog, L"XuiQuitDialog", XUI_CLASS_SCENE );

	XuiQuitDialog();
	virtual ~XuiQuitDialog();

	HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);
	HRESULT OnDestroy();
	HRESULT OnNotifyPress(HXUIOBJ hObjSource, BOOL& bHandled);

	HRESULT OnPress(XUIMessagePress *pPressData, BOOL& bHandled)
	{
		return S_OK;
	}

	// static functions to check for the existence of a quit dialog
	static bool IsOpen();
	static void Hide();
	static void Show();

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_DESTROY(OnDestroy)
		XUI_ON_XM_PRESS(OnPress)
		XUI_ON_XM_NOTIFY_PRESS(OnNotifyPress)
	XUI_END_MSG_MAP()

	BYTE GetUserIndex()
	{
		return m_userIndex;
	}

	void InitValues();
	void FindChildXuiObjects( HXUIOBJ node );
	bool DialogHandlePress( HXUIOBJ obj, BYTE controller_index );
	void BackToMenu( Player *player );

protected: // Protected member functions --------------------------------------

	void NavigateBack(); //destroy this dialog and return from whence it came!

private: // Private member functions ------------------------------------------

	void InitializeMembers( HXUIOBJ hObj );

private: // Private member variables ------------------------------------------

	PlayerId m_playerId;
	BYTE m_userIndex; // must store since player becomes invalid after leaving game

	// Tab1
	XuiStateObject m_quitButton;		// aka Leave Game
	XuiStateObject m_cancelQuitButton; 
	// Tab2
	XuiStateObject m_endGameButton;		// aka End Game
	XuiStateObject m_cancelEndGameButton;
	// Tab3
	XuiStateObject m_exitLobbyButton;	// aka Exit Lobby
	XuiStateObject m_cancelExitButton;

	XuiStateObject m_backButton;
	XuiStateObject m_tabScene; //this dialog contains two scenes, one for ending a game and one
								//for quitting the game.  the two sets of controls are displayed
								//using the tab scene.  We disable user tabbing.
};
