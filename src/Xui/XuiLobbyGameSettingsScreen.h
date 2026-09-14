#if 0 // Colm has removed this screen from the UI design
#pragma once
#ifndef __XUI_LOBBY_GAME_SETTINGS_SCREEN_H__
#define __XUI_LOBBY_GAME_SETTINGS_SCREEN_H__

/*
XuiLobbyGameSettingsScreen.h
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Friday January 25, 2008 7:31pm Stefan S.

*/

/* ---------- headers */

#include "Xui\CustomXuiClass.h"

/* ---------- constants */

#define kLobbyGameSettingsScreenResourceName		"GameSettingsChoicesScreen.xur"

/* ---------- structures */

// the game settings screen which comes off of the lobby screen
class XuiLobbyGameSettingsScene : public CustomXuiClass
{
	// data
	protected:
		HXUIOBJ mScene;
		XuiStateObject mDescriptionText;
		XuiStateObject mNavChooseMapButton;
		XuiStateObject mNavGameOptionsButton;
		XuiStateObject mNavAccessControlsButton;
		XuiObjectDescriptionMap mDescriptions;
	
	// member functions
	public:
		XuiLobbyGameSettingsScene(void);
		virtual ~XuiLobbyGameSettingsScene(void);

	protected:
		// XUI methods
		virtual bool HandleInit(HXUIOBJ hObj);
		virtual void HandleDestroy(void);
		virtual bool HandleSetFocus(HXUIOBJ hObj);
		virtual bool HandleLoseFocus(HXUIOBJ hObj);
		virtual bool HandlePress(HXUIOBJ hObj, BYTE controllerIndex);
};

#endif //__XUI_LOBBY_GAME_SETTINGS_SCREEN_H__
#endif // obsolete
