#pragma once
#ifndef __XUI_LOBBY_ACCESS_CONTROL_SCREEN_H__
#define __XUI_LOBBY_ACCESS_CONTROL_SCREEN_H__

/*
XuiLobbyAccessControlScreen.h
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Saturday January 26, 2008 2:11pm Stefan S.

*/

/* ---------- headers */

#include "Xui\CustomXuiClass.h"

/* ---------- constants */

#define kLobbyAccessControlScreenResourceName		"GameAccessControlScreen.xur"

/* ---------- structures */

// the access control screen which comes off of the lobby screen
class XuiLobbyAccessControlScene : public CustomXuiClass
{
	// data
	protected:
		HXUIOBJ mScene;
		XuiStateObject mDescriptionText;
		XuiStateObject mNavOpenButton;
		XuiStateObject mNavFriendsOnlyButton;
		XuiStateObject mNavInviteOnlyButton;
		XuiStateObject mNavClosedButton;
		XuiObjectDescriptionMap mDescriptions;
	
	// member functions
	public:
		XuiLobbyAccessControlScene(void);
		virtual ~XuiLobbyAccessControlScene(void);

	protected:
		// XUI methods
		virtual bool HandleInit(HXUIOBJ hObj);
		virtual void HandleDestroy( HXUIOBJ hObj );
		virtual bool HandleSetFocus(HXUIOBJ hObj);
		virtual bool HandleLoseFocus(HXUIOBJ hObj);
		virtual bool HandlePress(HXUIOBJ hObj, BYTE controllerIndex);
		
		bool HandleOpenButton(BYTE controllerIndex);
		bool HandleFriendsOnlyButton(BYTE controllerIndex);
		bool HandleInviteOnlyButton(BYTE controllerIndex);
		bool HandleClosedButton(BYTE controllerIndex);
};

#endif //__XUI_LOBBY_ACCESS_CONTROL_SCREEN_H__
