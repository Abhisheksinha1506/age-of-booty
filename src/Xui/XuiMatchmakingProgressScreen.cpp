#if 0 // obsoleted - made this a child scene in the lobby since overlaying screens is a nightmare
/*
XuiMatchmakingProgressScreen.cpp
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Thursday February 14, 2008 11:22am Stefan S.

<3
*/

/* ---------- headers */

#include "stdafx.h"

#include "Xui\XuiMatchmakingProgressScreen.h"
#include "Xui\XuiQuitDialog.h"

/* ---------- constants */

// XUI elements
static const WCHAR *kMatchmakingProgressScreenClassName= L"MatchmakingProgressScreen"; // formerly known as "LobbyMenu"

static const char *kStatusTextName= "StatusText"; // "Ready to Start" etc.
static const char *kWaitingSpinnerImageName= "WaitingSpinnerImage";

static const long kMaximumInterfaceTextSize= 256;

/* ---------- globals */

static XuiMatchmakingProgressScene *gScreenInstance= NULL;

/* ---------- XuiMatchmakingProgressScene */

XuiMatchmakingProgressScene::XuiMatchmakingProgressScene(
	void) :
		CustomXuiClass(kMatchmakingProgressScreenClassName, XUI_CLASS_SCENE),
		mSceneObject(NULL)
{
	return;
}

XuiMatchmakingProgressScene::~XuiMatchmakingProgressScene(
	void)
{
	return;
}

void XuiMatchmakingProgressScene::OnUpdate(
	void)
{
	XuiStateObject statusText= NULL; // kStatusTextName
	XuiStateObject spinnerImage= NULL; // kWaitingSpinnerImageName
	XuiClass::ItemRef itemList[]=
	{
		{&statusText, kStatusTextName},
		{&spinnerImage, kWaitingSpinnerImageName},
	};
	GameStartStatus status;
	GameLobby &lobby= GameLobby::Get();
	bool gameCanStart= lobby.GameCanStart(status);
	
	// find child objects for the current tab scene
	Xui.FindChildren(mSceneObject, itemList, countof(itemList));
	
	// update status text
	{
		WCHAR buffer[kMaximumInterfaceTextSize];
	
		InterfaceStringBuildFromId(buffer, countof(buffer), IDS_GAME_START_STATUS);
		statusText.SetText(buffer);
	}
	
	if (gameCanStart)
	{
		HXUIOBJ parentScene= Xui.GetTopParentScene(mSceneObject, false);
		HRESULT hr= XuiDestroyObject(parentScene);
		assert(SUCCEEDED(hr));
	}
	
	return;
}

//static
bool XuiMatchmakingProgressScene::Active(
	void)
{
	bool active= (gScreenInstance!=NULL);
	
	return active;
}

bool XuiMatchmakingProgressScene::HandleInit(
	HXUIOBJ hObj)
{
	assert(gScreenInstance==NULL);
	
	mSceneObject= hObj;
	Xui.UpdateSource.Request(UpdateFunctor());
	
	gScreenInstance= this;
	
	return true;
}

void XuiMatchmakingProgressScene::HandleDestroy(
	HXUIOBJ hObj)
{
	Xui.UpdateSource.Cancel(UpdateFunctor());
	mSceneObject= NULL;
	
	gScreenInstance= NULL;
	
	return;
}

bool XuiMatchmakingProgressScene::HandleKeyDown(
	BYTE userIndex,
	DWORD keyCode)
{
	bool handled= false;
	
	switch (keyCode)
	{
		case VK_PAD_B:
		case VK_PAD_BACK:
		{
			Player *player= PlayerManager.FindPlayerByControllerIndex(userIndex);
			
			if (player!=NULL)
			{
				HXUIOBJ parentScreen= Xui.GetTopParentScene(mSceneObject, true);
				HXUIOBJ quitDialog= Xui.SceneCreate(kQuitGameConfirmationDialogPackageName, player->GetPlayerId());
				bool stayVisible= false;
				
				XuiDialogInputStruct nullDialogInput;
				Xui.DisplayDialog(kQuitGameConfirmationDialogPackageName, player->GetPlayerId(), &nullDialogInput, NULL/*parentScene*/, userIndex);
				//HRESULT hr= XuiSceneNavigateForward(parentScreen, stayVisible, quitDialog, userIndex);
				//handled= SUCCEEDED(hr);
			}
			break;
		}
	}
	
	return handled;
}

#endif // obsolete
