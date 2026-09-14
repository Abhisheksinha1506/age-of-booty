#pragma once
#ifndef __XUI_PLAYER_DETAILS_SCREEN_H__
#define __XUI_PLAYER_DETAILS_SCREEN_H__

/*
XuiPlayerDetailsScreen.h
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Monday January 28, 2008 10:59am Stefan S.

*/

/* ---------- headers */

#include "Xui\CustomXuiClass.h"
#include "Util\Functor.h"

/* ---------- constants */

#define kPlayerDetailsTabSceneObjectName		L"PlayerDetailsTabScene"

/* ---------- structures */

// the player details screen which comes off of the lobby screen's player roster when selecting a human player
class XuiPlayerDetailsScene : public CustomXuiClass
{
	friend class XuiTeamListBase;
	friend class XuiCharListBase;
	
	// constants
	private:
		// scenes
		enum ViewedPlayerType
		{
			HumanPlayer,
			Invalid= -1,
		};
	
	// structures
		struct PlayerSnapshot
		{
			ViewedPlayerType type; // Invalid for an empty slot
			PlayerId id; // PlayerId::Invalid if viewing an empty roster slot
			XUID xuid; // valid if a human player
			WCHAR displayName[64];
		};
		
	// data
	protected:
		PlayerId mViewingPlayerPid; // this is the player driving the UI
		PlayerSnapshot mViewedPlayer; // this is the player we are viewing (or an empty slot)
		HXUIOBJ mTabScene;
		XuiStateObject *mFocusedElement;
		XuiStateObject mHumanPlayerDetailsScene;
		XuiStateObject mHumanPlayerNameText;
		XuiImage mHumanTeamLogoImage;
		XuiImage mVoiceStatusImage;
		// human player
		XuiStateObject mSendFriendRequestButton;
		XuiStateObject mPlayerReviewButton;
		XuiStateObject mViewGamercardButton;
		XuiStateObject mBootPlayerButton;
		XuiStateObject mHumanDescriptionText;
		XuiStateObject mGuestPlayerHasNoOptionsText;
		XuiStateObject mBackButton;
		//
		XuiObjectDescriptionMap mDescriptions;
		
		XuiStateObject	mLBButton;
		XuiStateObject	mRBButton;
	// member functions
	public:
		XuiPlayerDetailsScene(void);
		virtual ~XuiPlayerDetailsScene(void);
		
		void Update(void);

		static void DestroyInstance();
		
	protected:
		void UpdatePlayerNameText(XuiStateObject &textElement);
		void UpdateTeamLogoImage(XuiImage &imageElement);
		void UpdateVoiceLogoImage(XuiImage &imageElement);
		void UpdateHumanButtonSelectionDescriptionText(XuiStateObject &textElement);
		// returns "is visible"
		bool UpdateControlVisibilityFromSlotOccupied(XuiStateObject &controlElement, bool hideControlOnClients, bool *visibilityChanged);
		
		void UpdatePlayerSnapShot(PlayerId pid);
		
		PlayerId GetTargetPlayerId(void);
		Player *GetTargetPlayer(void);
		LobbySlot *GetTargetLobbySlot(void);

		// Force this instance to close and navigate back to the previous scene
		void NavigateBack();
		
		// XUI methods
		virtual bool HandleInit(HXUIOBJ hObj, void *initData= NULL);
		virtual void HandleDestroy(HXUIOBJ hObj);
		virtual bool HandleSetFocus(HXUIOBJ hObj);
		//virtual bool HandleLoseFocus(HXUIOBJ hObj);
		virtual bool HandleKeyDown(BYTE userIndex, DWORD keyCode);
		virtual bool HandlePress(HXUIOBJ hObj, BYTE controllerIndex);
		
		void InitializeHumanPlayerTabScene(void);
	
		bool HandleSendFriendRequest(BYTE userIndex);
		bool HandlePlayerReview(BYTE userIndex);
		bool HandleViewGamercard(BYTE userIndex);
		bool HandleBootPlayer(BYTE userIndex);
		void __fastcall HandleDialog(XuiDialogReturnStruct &input);
		XuiDialogCallback HandleDialogFunctor()
		{
			return Functor1<XuiPlayerDetailsScene, XuiDialogReturnStruct&>(this, &XuiPlayerDetailsScene::HandleDialog);
		}
};

/* ---------- prototypes */

XuiPlayerDetailsScene *GetActivePlayerDetailsScene(void);

#endif //__XUI_PLAYER_DETAILS_SCREEN_H__
