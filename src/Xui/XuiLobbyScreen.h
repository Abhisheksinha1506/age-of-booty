#pragma once
#ifndef __XUI_LOBBY_SCREEN_H__
#define __XUI_LOBBY_SCREEN_H__

/*
XuiLobbyScreen.h
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Thursday January 17, 2008 6:34pm Stefan S.

Notes:
* uses a tab-scene to swap between scenes for the various possible lobby modes
* user-input tabbing is disabled
*/

/* ---------- headers */

#include "Xui\CustomXuiClass.h"

/* ---------- constants */

#define kLobbyScreenResourceName		"LobbyScreen.xur"

/* ---------- structures */

class XuiLobbyTabScene : public CustomXuiClass
{
	// constants
	private:
		// scenes
		enum TabScene
		{
			OfficialMatch,
			OfficialMatchTransitionToGame,
			PrivateMatchMember,
			PrivateMatchLeader,
			Invalid= -1,
		};
		
	// data
	protected:
		// screen
		HXUIOBJ mLobbyTabScene; // kLobbyScreenClassName
		XuiStateObject mTabSceneOfficialMatch;
		XuiStateObject mTabSceneOfficialMatchTransitionToGame;
		XuiStateObject mTabScenePrivateMatchMember;
		XuiStateObject mTabScenePrivateMatchLeader;

		XuiStateObject mStartGameButton;
		XuiStateObject mChangeSettingsButton;
		XuiStateObject mChangeLobbyButton;
		XuiStateObject mChooseMapButton;
		XuiStateObject mBackButton;

		XuiStateObject mTeamPreviousButton;
		XuiStateObject mTeamNextButton;

		XuiStateObject mInviteFriendsButton;

		bool m_lshoulderDown[XUSER_MAX_COUNT];
		bool m_rshoulderDown[XUSER_MAX_COUNT];

	// member functions
	public:
		XuiLobbyTabScene(void);
		virtual ~XuiLobbyTabScene(void);

		void Update(void);

		static void RegisterControls(void);

	protected:
		void UpdateCurrentTabScene(void);
		void UpdateOfficialMatchScene(void);
		void UpdateOfficialMatchTransitionToGameScene(void);
		void UpdatePrivateMatchMemberScene(void);
		void UpdatePrivateMatchLeaderScene(void);
		
		// XUI methods
		virtual HRESULT CreateInstance(HXUIOBJ hObj);
		// UI methods
		virtual bool HandleInit(HXUIOBJ hObj);
		virtual void HandleDestroy(HXUIOBJ hObj);
		virtual bool HandleKeyDown(BYTE userIndex, DWORD keyCode);
		virtual bool HandleKeyUp(BYTE userIndex, DWORD keyCode);
		virtual bool HandlePress(HXUIOBJ hObj, BYTE controllerIndex);

		bool HandleInviteFriendsButton(BYTE conrollerIndex);
		bool HandleJoinLeaveButton(BYTE controllerIndex);
		bool HandleFriendsListButton(BYTE controllerIndex);
		bool HandleBackButton(BYTE controllerIndex);
		bool HandlePreviousTeamButton(BYTE controllerIndex);
		bool HandleNextTeamButton(BYTE controllerIndex);
		bool HandleChangeSettingsButton(BYTE controllerIndex);
		bool HandleSwitchLobbyButton(BYTE controllerIndex);
		bool HandleChooseMapButton(BYTE controllerIndex);
		bool HandleStartGameButton(BYTE controllerIndex);
		bool HandleShowSignInUI(BYTE controllerIndex);

		void __fastcall CustomInputHandler(XINPUT_KEYSTROKE &keyStroke);
};

#endif //__XUI_LOBBY_SCREEN_H__
