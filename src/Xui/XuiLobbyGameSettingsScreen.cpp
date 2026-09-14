#include "stdafx.h"
#if 0 // Colm has removed this from the UI design
/*
XuiLobbyGameSettingsScreen.cpp
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Friday January 25, 2008 7:31pm Stefan S.

*/

/* ---------- headers */

#include "stdafx.h"

#include "Xui\XuiLobbyGameSettingsScreen.h"
#include "Xui\XuiMapList.h"
#include "UI\StringTable.h"
#include "Network\Network.h" // Network.GetSession()
#include "Network\NetSession.h" // IsLive()

/* ---------- constants */

// XUI elements
static const WCHAR *kLobbyGameSettingsScreenClassName= L"GameSettingsScreen";

// controls
static const char *kNavChooseMapButtonName= "NavChooseMap";
static const char *kNavGameOptionsButtonName= "NavGameOptions";
static const char *kNavAccessControlsButtonName= "NavAccessControls";

// display
static const char *kNavDescriptionTextName= "DescriptionText";

static const long kMaximumInterfaceTextSize= 256;

/* ---------- XuiLobbyGameSettingsScene */

XuiLobbyGameSettingsScene::XuiLobbyGameSettingsScene(
	void) :
	CustomXuiClass(kLobbyGameSettingsScreenClassName, XUI_CLASS_SCENE),
	mScene(NULL)
{
	return;
}

XuiLobbyGameSettingsScene::~XuiLobbyGameSettingsScene(
	void)
{
	return;
}

bool XuiLobbyGameSettingsScene::HandleInit(
	HXUIOBJ hObj)
{
	mScene= hObj;
	mDescriptionText= NULL; // kNavDescriptionTextName
	mNavChooseMapButton= NULL; // kNavChooseMapButtonName
	mNavGameOptionsButton= NULL; // kNavGameOptionsButtonName
	mNavAccessControlsButton= NULL; // kNavAccessControlsButtonName
	XuiClass::ItemRef itemList[]=
	{
		{&mDescriptionText, kNavDescriptionTextName, INVALID_STRING_ID},
		{&mNavChooseMapButton, kNavChooseMapButtonName, IDS_CHOOSE_MAP_BUTTON_DESCRIPTION},
		{&mNavGameOptionsButton, kNavGameOptionsButtonName, IDS_GAME_OPTIONS_BUTTON_DESCRIPTION},
		{&mNavAccessControlsButton, kNavAccessControlsButtonName, IDS_ACCESS_CONTORLS_BUTTON_DESCRIPTION},
	};
	
	Xui.FindChildren(mScene, itemList, countof(itemList), &mDescriptions);
	
	// if we are not in a Live-enabled session, hide the Access Controls button
	if (!Network.GetSession()->IsLive())
	{
		mNavAccessControlsButton.SetVisible(false);
	}
	
	return true;
}

void XuiLobbyGameSettingsScene::HandleDestroy(
	void)
{
	mScene= NULL;
	mDescriptionText= NULL;
	mNavChooseMapButton= NULL;
	mNavGameOptionsButton= NULL;
	mNavAccessControlsButton= NULL;
	
	return;
}

bool XuiLobbyGameSettingsScene::HandleSetFocus(
	HXUIOBJ hObj)
{
	bool handled= false; // continue to pass this message up the chain
	XuiObjectDescriptionMap::iterator iterator;
	
	// find the control that matches the object receiving focis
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

bool XuiLobbyGameSettingsScene::HandleLoseFocus(
	HXUIOBJ hObj)
{
	bool handled= false; // continue to pass this message up the chain
	
	mDescriptionText.SetText(L"");
	
	return handled;
}

bool XuiLobbyGameSettingsScene::HandlePress(
	HXUIOBJ hObj,
	BYTE controllerIndex)
{
	bool handled= false;
	LPCWSTR pszId;
	HRESULT hr;
	
	// we handle the Choose Map button in code, b/c we need to invoke the map chooser with a playerId
	// all other buttons work via content only
	hr= XuiElementGetId(hObj, &pszId);
	if (SUCCEEDED(hr))
	{
		String<64> navChooseMapButtonName(kNavChooseMapButtonName);
		String<64> objectName(pszId);
		
		if (objectName==navChooseMapButtonName)
		{
			Player *player= PlayerManager.FindPlayerByControllerIndex(controllerIndex);
			
			if (player!=NULL)
			{
				HXUIOBJ parentScreen= Xui.GetTopParentScene(hObj, true);
				HXUIOBJ mapChooseScreen;
				MapListData data;
				HRESULT hr;
				
				data.userIndex= controllerIndex;
				mapChooseScreen= Xui.SceneCreate(CHOOSE_MAP_XUI_RESOUCE_NAME, player->GetPlayerId(), &data);
				hr= XuiSceneNavigateForward(parentScreen, true, mapChooseScreen, controllerIndex );
				
				if (SUCCEEDED(hr))
				{
					handled= true;
				}
				else
				{
					Audio.Instance.PlayCue(AudioCue::InvalidClick);
				}
			}
		}
	}
		
	return handled;
}
#endif // obsolete
