/*
XuiLobbyAccessControlScreen.cpp
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Saturday January 26, 2008 2:14pm Stefan S.

*/

/* ---------- headers */

#include "stdafx.h"

#include "Xui\XuiLobbyAccessControlScreen.h"
#include "UI\StringTable.h"
#include "Network\NetSession.h"

/* ---------- constants */

// XUI elements
static const WCHAR *kLobbyAccessControlScreenClassName= L"GameAccessControlScreen";

// controls
static const char *kNavOpenButtonName= "NavOpen";
static const char *kNavFriendsOnlyButtonName= "NavFriendsOnly";
static const char *kNavInviteOnlyButtonName= "NavInviteOnly";
static const char *kNavClosedButtonName= "NavClosed";

// display
static const char *kNavDescriptionTextName= "DescriptionText";

static const long kMaximumInterfaceTextSize= 256;

/* ---------- private prototypes */

static bool SetSessionAccess(BYTE controllerIndex, SessionAccess access);

/* ---------- XuiLobbyAccessControlScene */

XuiLobbyAccessControlScene::XuiLobbyAccessControlScene(
	void) :
	CustomXuiClass(kLobbyAccessControlScreenClassName, XUI_CLASS_SCENE),
	mScene(NULL)
{
	return;
}

XuiLobbyAccessControlScene::~XuiLobbyAccessControlScene(
	void)
{
	return;
}

bool XuiLobbyAccessControlScene::HandleInit(
	HXUIOBJ hObj)
{
	mScene= hObj;
	mDescriptionText= NULL; // kNavDescriptionTextName
	mNavOpenButton= NULL; // kNavOpenButtonName
	mNavFriendsOnlyButton= NULL; // kNavFriendsOnlyButtonName
	mNavInviteOnlyButton= NULL; // kNavInviteOnlyButtonName
	mNavClosedButton= NULL; // kNavClosedButtonName
	XuiClass::ItemRef itemList[]=
	{
		{&mDescriptionText, kNavDescriptionTextName, INVALID_STRING_ID},
		{&mNavOpenButton, kNavOpenButtonName, IDS_ACCESS_CONTORL_OPEN_BUTTON_DESCRIPTION},
		{&mNavFriendsOnlyButton, kNavFriendsOnlyButtonName, IDS_ACCESS_CONTORL_FRIENDS_ONLY_BUTTON_DESCRIPTION},
		{&mNavInviteOnlyButton, kNavInviteOnlyButtonName, IDS_ACCESS_CONTORL_INVITE_ONLY_BUTTON_DESCRIPTION},
		{&mNavClosedButton, kNavClosedButtonName, IDS_ACCESS_CONTORL_CLOSED_BUTTON_DESCRIPTION},
	};
	
	Xui.FindChildren(mScene, itemList, countof(itemList), &mDescriptions);
	
	return true;
}

void XuiLobbyAccessControlScene::HandleDestroy( HXUIOBJ hObj )
{
	mScene= NULL;
	mDescriptionText= NULL;
	mNavOpenButton= NULL;
	mNavFriendsOnlyButton= NULL;
	mNavInviteOnlyButton= NULL;
	mNavClosedButton= NULL;
	
	return;
}

bool XuiLobbyAccessControlScene::HandleSetFocus(
	HXUIOBJ hObj)
{
	bool handled= false; // continue to pass this message up the chain
	XuiObjectDescriptionMap::iterator iterator;
	
	// find the control that matches the object receiving focus
	iterator= mDescriptions.find(hObj);
	if (iterator!=mDescriptions.end())
	{
		// use the corresponding string id to set the description text
		DWORD descriptionStringId= iterator->second;
		
		if (descriptionStringId!=INVALID_STRING_ID)
		{
			WCHAR buffer[kMaximumInterfaceTextSize];
			
			InterfaceStringBuildFromId(buffer, countof(buffer), descriptionStringId);
			mDescriptionText.SetText(buffer);
		}
	}
	
	return handled;
}

bool XuiLobbyAccessControlScene::HandleLoseFocus(
	HXUIOBJ hObj)
{
	bool handled= false; // continue to pass this message up the chain
	
	mDescriptionText.SetText(L"");
	
	return handled;
}

bool XuiLobbyAccessControlScene::HandlePress(
	HXUIOBJ hObj,
	BYTE controllerIndex)
{
	bool handled= false;
	LPCWSTR pszId;
	HRESULT hr;
	
	hr= XuiElementGetId(hObj, &pszId);
	if (SUCCEEDED(hr))
	{
		String<64> navOpenButtonName(kNavOpenButtonName);
		String<64> navFriendsOnlyButtonName(kNavFriendsOnlyButtonName);
		String<64> navInviteOnlyButtonName(kNavInviteOnlyButtonName);
		String<64> navClosedButtonName(kNavClosedButtonName);
		String<64> objectName(pszId);
		
		if (objectName==navOpenButtonName)
		{
			handled= HandleOpenButton(controllerIndex);
		}
		else if (objectName==navFriendsOnlyButtonName)
		{
			handled= HandleFriendsOnlyButton(controllerIndex);
		}
		else if (objectName==navInviteOnlyButtonName)
		{
			handled= HandleInviteOnlyButton(controllerIndex);
		}
		else if (objectName==navClosedButtonName)
		{
			handled= HandleClosedButton(controllerIndex);
		}
	}
	
	if (handled)
	{
		handled= NavBackOneScene(hObj, controllerIndex);
	}
	else
	{
		Audio.Instance.PlayCue(AudioCue::InvalidClick);
	}
		
	return handled;
}

bool XuiLobbyAccessControlScene::HandleOpenButton(
	BYTE controllerIndex)
{
	return SetSessionAccess(controllerIndex, SessionAccess::OPEN);
}

bool XuiLobbyAccessControlScene::HandleFriendsOnlyButton(
	BYTE controllerIndex)
{
	return SetSessionAccess(controllerIndex, SessionAccess::FRIENDS_ONLY);
}

bool XuiLobbyAccessControlScene::HandleInviteOnlyButton(
	BYTE controllerIndex)
{
	return SetSessionAccess(controllerIndex, SessionAccess::INVITE_ONLY);
}

bool XuiLobbyAccessControlScene::HandleClosedButton(
	BYTE controllerIndex)
{
	return SetSessionAccess(controllerIndex, SessionAccess::CLOSED);
}

/* ---------- private code */

static bool SetSessionAccess(
	BYTE controllerIndex,
	SessionAccess access)
{
	NetSession *session= Network.GetSession();
	bool handled= false;
	
	if (session->IsServer() && session->IsLive())
	{
		handled= session->SetAccess(access);
	}
	
	return handled;
}