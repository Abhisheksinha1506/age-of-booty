/*
XuiPlayerDetailsScreen.cpp
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Monday January 28, 2008 11:05am Stefan S.

*/

/* ---------- headers */

#include "stdafx.h"

#include "Xui\XuiPlayerDetailsScreen.h"
#include "Xui\XuiLobbyList.h"
#include "Xui\XuiErrorDialog.h"
#include "Xui\XuiTitleSafeArea.h"
#include "UI\StringTable.h"
#include "Player\AICharacter.h"
#include "Network\NetSession.h"
#include "Live\Matchmaking.h"
#include "Live\Voice.h"

/* ---------- constants */

static const long kMenuItemLabelDataAssociation= 0;

// XUI elements
static const WCHAR *kPlayerDetailsScreenClassName= L"PlayerDetailsScreen";

// scenes
static const char *kHumanPlayerDetailsSceneName= "Tab1";

// controls
static const char *kSpinnerListItemControlName= "control_ListItem";
// human player
static const char *kSendFriendRequestButtonName= "SendFriendRequestButton";
static const char *kPlayerReviewButtonName= "PlayerReviewButton";
static const char *kViewGamercardButtonName= "ViewGamercardButton";
static const char *kBootPlayerButtonName= "BootPlayerButton";
// display
static const char *kHumanDescriptionTextName= "HumanDescriptionText";
static const char *kHumanPlayerNameTextName= "HumanPlayerNameText";
static const char *kHumanTeamLogoImageName= "HumanTeamLogoImage";
static const char *kVoiceStatusImageName= "VoiceStatusImage";
static const char *kGuestPlayerHasNoOptionsTextName= "GuestAccountHasNoOptionsText";

static const long kMaximumInterfaceTextSize= 256;

/* ---------- structures */

/* ---------- globals */

// singleton
static XuiPlayerDetailsScene *gPlayerDetailsSceneSingleton= NULL;

/* ---------- XuiPlayerDetailsScene */

XuiPlayerDetailsScene::XuiPlayerDetailsScene(
	void) :
	CustomXuiClass(kPlayerDetailsScreenClassName, XUI_CLASS_TABSCENE),
	mTabScene(NULL),
	mFocusedElement(NULL)
{
	mViewedPlayer.type= ViewedPlayerType::Invalid;
	mViewedPlayer.id= PlayerId::Invalid; // PlayerId::Invalid if viewing an empty roster slot
	memset(&mViewedPlayer.xuid, 0, sizeof(mViewedPlayer.xuid));
	mViewedPlayer.displayName[0]= L'\0';
	
	return;
}

XuiPlayerDetailsScene::~XuiPlayerDetailsScene(
	void)
{
	return;
}

void XuiPlayerDetailsScene::DestroyInstance()
{
	if( gPlayerDetailsSceneSingleton != NULL )
	{
		gPlayerDetailsSceneSingleton->NavigateBack();
		ASSERT_MESSAGE( gPlayerDetailsSceneSingleton == NULL, "Singleton should have been set to NULL by now" );
		gPlayerDetailsSceneSingleton = NULL;
	}
}

void XuiPlayerDetailsScene::Update(
	void)
{
	// If the player we were viewing no longer exists, go back
	if (gPlayerDetailsSceneSingleton != NULL)
	{
		Player *player = PlayerManager.FindPlayer(mViewedPlayer.id);
		if (player == NULL)
		{
			NavigateBack();
		}
		else
		{
			mHumanPlayerDetailsScene.SetVisible(true);
			
			UpdatePlayerNameText(mHumanPlayerNameText);
			UpdateTeamLogoImage(mHumanTeamLogoImage);
			UpdateVoiceLogoImage(mVoiceStatusImage);
			UpdateHumanButtonSelectionDescriptionText(mHumanDescriptionText);
		}
	}
}

void XuiPlayerDetailsScene::UpdatePlayerNameText(
	XuiStateObject &textElement)
{
	Player *player= (mViewedPlayer.id!=PlayerId::Invalid) ? PlayerManager.FindPlayer(mViewedPlayer.id) : NULL;
	
	if (player!=NULL)
	{
		textElement.SetText(player->GetGamerTag());
	}
	else
	{
		textElement.SetText(mViewedPlayer.displayName);
	}
	
	return;
}

void XuiPlayerDetailsScene::UpdateTeamLogoImage(
	XuiImage &imageElement)
{
	Player *player= GetTargetPlayer();
	const WCHAR *picturePath= NULL;
	
	if (player!=NULL)
	{
		TeamId team= player->GetTeam();
		
		if (0<=team.Id && team.Id<GameLobby::kMaximumGamePlayerCount)
		{
			Team::TeamInfo *teamInfo= Team::GetTeamInfo(team);
			
			picturePath= teamInfo->m_xuiFlagName.c_str();
		}
		else
		{
			// Ignore team set to neutral during matchmaking before teams are assigned.
			if (team != TeamId::Neutral)
			{
				ERROR("Bug 789\nPlayer set to invalid team?\nPlease enter repro steps in BugDB");
			}
		}
	}
	
	imageElement.SetImage(picturePath);
	
	return;
}

void XuiPlayerDetailsScene::UpdateVoiceLogoImage(
	XuiImage &imageElement)
{
	Player *player= GetTargetPlayer();
	const WCHAR *picturePath= NULL;
	
	if (player!=NULL)
	{
		switch (Voice.GetVoiceStatus(player))
		{
			case VoiceStatus::NoHeadset: break; // no icon
			case VoiceStatus::Talking: picturePath= VOICE_ACTIVE_IMG; break;
			case VoiceStatus::Silent: picturePath= VOICE_SILENT_IMG; break;
			case VoiceStatus::Muted: picturePath= VOICE_MUTE_IMG; break;
			case VoiceStatus::PrivateChat: picturePath= VOICE_PRIVATE_CHAT_IMG; break;
		}
	}
	
	imageElement.SetImage(picturePath);
	
	return;
}

void XuiPlayerDetailsScene::UpdateHumanButtonSelectionDescriptionText(
	XuiStateObject &textElement)
{
	bool handled= false;
	
	if (mFocusedElement!=NULL)
	{
		XuiObjectDescriptionMap::iterator iterator;
		
		// find the control that matches the object receiving focus
		iterator= mDescriptions.find(*mFocusedElement);
		if (iterator!=mDescriptions.end())
		{
			// use the corresponding string id to set the description text
			DWORD descriptionStringId= iterator->second;
			
			if (descriptionStringId!=INVALID_STRING_ID)
			{
				WCHAR buffer[kMaximumInterfaceTextSize];
				
				InterfaceStringBuildFromId(buffer, countof(buffer), descriptionStringId);
				textElement.SetText(buffer);
				handled= true;
			}
		}
	}
	
	return;
}

bool XuiPlayerDetailsScene::UpdateControlVisibilityFromSlotOccupied(
	XuiStateObject &controlElement,
	bool hideControlOnClients,
	bool *visibilityChanged)
{
	LobbySlot *targetSlot= GetTargetLobbySlot();
	const bool wasVisible= (XuiElementIsShown(controlElement)==TRUE);
	bool makeVisible= false;
	
	if (targetSlot!=NULL && !targetSlot->IsEmpty())
	{
		Player *targetPlayer= GetTargetPlayer();
		
		if (targetPlayer!=NULL)
		{
			makeVisible= (targetPlayer->IsAi() || targetPlayer->IsHuman());
			if (hideControlOnClients)
			{
				makeVisible&= Network.IsServer();
			}
		}
	}
	
	controlElement.SetVisible(makeVisible);
	*visibilityChanged= (wasVisible!=makeVisible);
	
	return makeVisible;
}

PlayerId XuiPlayerDetailsScene::GetTargetPlayerId(
	void)
{
	return mViewedPlayer.id;
}

Player *XuiPlayerDetailsScene::GetTargetPlayer(
	void)
{
	return (mViewedPlayer.id!=PlayerId::Invalid) ? PlayerManager.FindPlayer(mViewedPlayer.id) : NULL;
}

LobbySlot *XuiPlayerDetailsScene::GetTargetLobbySlot(
	void)
{
	GameLobby &lobby= GameLobby::Get();
	LobbySlot *slot= (mViewedPlayer.id!=PlayerId::Invalid) ? lobby.FindSlot(mViewedPlayer.id) : NULL;
	
	if (slot==NULL)
	{
		// try to return an empty slot
		slot= lobby.FindSlot(PlayerClassification::Local);
	}
	
	return slot;
}

void XuiPlayerDetailsScene::NavigateBack()
{
	BYTE userIndex = XUSER_INDEX_ANY;
	Player *viewer = PlayerManager.FindPlayer(mViewingPlayerPid);
	if (viewer != NULL)
	{
		userIndex = viewer->GetControllerIndex();
	}

	// Note: FindBack doesn't return the scene to navigate back to.
	//       It returns the scene that knows what the back scene is.
	extern HXUIOBJ FindBack(HXUIOBJ ptr);
	HXUIOBJ root_scene = FindBack( mTabScene );
	HXUIOBJ back = XuiSceneGetBackScene( root_scene );
	XuiSceneNavigateBack( root_scene, back, userIndex );
}

bool XuiPlayerDetailsScene::HandleInit(
	HXUIOBJ hObj,
	void *initData)
{
	ASSERT(gPlayerDetailsSceneSingleton==NULL);
	gPlayerDetailsSceneSingleton= this;
	
	mViewingPlayerPid= Xui.GetCreator();
	ASSERT(mViewingPlayerPid!=PlayerId::Invalid);
	mTabScene= hObj;
	mFocusedElement= NULL;
	mHumanPlayerDetailsScene= NULL; // kHumanPlayerDetailsSceneName
	mHumanPlayerNameText= NULL; // kHumanPlayerNameTextName
	mHumanTeamLogoImage= NULL; // kHumanTeamLogoImageName
	mVoiceStatusImage= NULL; // kVoiceStatusImageName
	mHumanDescriptionText= NULL; // kNavHumanDescriptionTextName
	// human player
	mSendFriendRequestButton= NULL; // kSendFriendRequestButtonName;
	mPlayerReviewButton= NULL; // kPlayerReviewButtonName
	mViewGamercardButton= NULL; // kViewGamercardButtonName
	mBootPlayerButton= NULL; // kBootPlayerButtonName
	mGuestPlayerHasNoOptionsText= NULL; //kGuestPlayerHasNoOptionsTextName

	XuiClass::ItemRef itemList[]=
	{
		{&mHumanPlayerDetailsScene, kHumanPlayerDetailsSceneName, INVALID_STRING_ID},
		{&mHumanPlayerNameText, kHumanPlayerNameTextName, INVALID_STRING_ID},
		{&mHumanTeamLogoImage, kHumanTeamLogoImageName, INVALID_STRING_ID},
		{&mVoiceStatusImage, kVoiceStatusImageName, INVALID_STRING_ID},
		{&mHumanDescriptionText, kHumanDescriptionTextName, INVALID_STRING_ID},
		//{&mSendFriendRequestButton, kSendFriendRequestButtonName, IDS_SEND_FRIEND_REQUEST_BUTTON_DESCRIPTION},
		//{&mPlayerReviewButton, kPlayerReviewButtonName, IDS_SUBMIT_PLAYER_REVIEW_BUTTON_DESCRIPTION},
		//{&mViewGamercardButton, kViewGamercardButtonName, IDS_VIEW_GAMERCARD_BUTTON_DESCRIPTION},
		{&mBootPlayerButton, kBootPlayerButtonName, IDS_BOOT_PLAYER_BUTTON_DESCRIPTION},
		{&mGuestPlayerHasNoOptionsText, kGuestPlayerHasNoOptionsTextName, INVALID_STRING_ID},
		{&mBackButton, "BackButton", INVALID_STRING_ID},
	};
	
	Xui.FindChildren(mTabScene, itemList, countof(itemList), &mDescriptions);
	
	// initialize player snapshot
	GameLobby &lobby= GameLobby::Get();
	long selectedItemIndex= lobby.GetSelectedIndex();
	LobbySlot *slot= lobby.FindSlot(selectedItemIndex);
	PlayerId targetPid= (slot!=NULL) ? slot->GetPlayer() : PlayerId::Invalid;
	
	Player* targetPlayer = PlayerManager.FindPlayer( targetPid );
	if (targetPlayer != NULL)
	{
		ASSERT(targetPlayer!=NULL);
		mViewedPlayer.type= ViewedPlayerType::HumanPlayer;
		mViewedPlayer.id= targetPid;
		mViewedPlayer.xuid= targetPlayer->GetXuid();
		wcsncpy_s(mViewedPlayer.displayName, countof(mViewedPlayer.displayName), targetPlayer->GetGamerTag(), _TRUNCATE);

		// initialize the appropriate tab scene controls
		InitializeHumanPlayerTabScene();
	}
	else
	{
		//NavigateBack();
	}

	return true;
}

void XuiPlayerDetailsScene::HandleDestroy(HXUIOBJ hObj)
{
	mTabScene= NULL;
	mHumanPlayerDetailsScene= NULL;
	mHumanPlayerNameText= NULL;
	mHumanTeamLogoImage= NULL;
	mVoiceStatusImage= NULL;
	mHumanDescriptionText= NULL;
	mSendFriendRequestButton= NULL;
	mPlayerReviewButton= NULL;
	mViewGamercardButton= NULL;
	mBootPlayerButton= NULL;
	
	mViewedPlayer.type= ViewedPlayerType::Invalid;
	mViewedPlayer.id= PlayerId::Invalid;
	memset(&mViewedPlayer.xuid, 0, sizeof(mViewedPlayer.xuid));
	mViewedPlayer.displayName[0]= L'\0';
	
	gPlayerDetailsSceneSingleton= NULL;

	return;
}

bool XuiPlayerDetailsScene::HandleSetFocus(
	HXUIOBJ hObj)
{
	bool handled= false;
	LPCWSTR pszId;
	HRESULT hr;
	
	hr= XuiElementGetId(hObj, &pszId);
	if (SUCCEEDED(hr))
	{
		String<64> sendFriendRequestButtonName(kSendFriendRequestButtonName);
		String<64> playerReviewButtonName(kPlayerReviewButtonName);
		String<64> viewGamercardButtonName(kViewGamercardButtonName);
		String<64> bootPlayerButtonName(kBootPlayerButtonName);
		String<64> spinnerListItemControlName(kSpinnerListItemControlName);
		String<64> objectName(pszId);
		
		if (objectName==spinnerListItemControlName)
		{
			HXUIOBJ hParent;
			
			hr= XuiElementGetParent(hObj, &hParent);
			if (SUCCEEDED(hr))
			{
				hr= XuiElementGetId(hParent, &pszId);
				if (SUCCEEDED(hr))
				{
					objectName.Set(pszId);
					hObj= hParent;
				}
			}
		}
		
		if (objectName==sendFriendRequestButtonName) mFocusedElement= &mSendFriendRequestButton;
		else if (objectName==playerReviewButtonName) mFocusedElement= &mPlayerReviewButton;
		else if (objectName==viewGamercardButtonName) mFocusedElement= &mViewGamercardButton;
		else if (objectName==bootPlayerButtonName) mFocusedElement= &mBootPlayerButton;
		else mFocusedElement= NULL;
		
		handled= (mFocusedElement!=NULL);
	}
	
	return handled;
}

bool XuiPlayerDetailsScene::HandleKeyDown(
	BYTE userIndex,
	DWORD keyCode)
{
	bool handled= false;
	
	switch (keyCode)
	{
		// eat events which would cause the tab scene to try to switch tabs
		case VK_PAD_DPAD_LEFT:
		case VK_PAD_DPAD_RIGHT:
		case VK_PAD_LTHUMB_RIGHT:
		case VK_PAD_LTHUMB_LEFT:
		{
			handled= true;
			break;
		}
	}
	
	return handled;
}

bool XuiPlayerDetailsScene::HandlePress(
	HXUIOBJ hObj,
	BYTE controllerIndex)
{
	LPCWSTR pszId;
	HRESULT hr;
	bool handled= false;
	
	if ( hObj == mBackButton )
	{
		HXUIOBJ safe = NULL;
		HXUIOBJ root = NULL;
		if (XuiElementGetParent( mTabScene, &safe ) == S_OK)
		{
			if (XuiElementGetParent( safe, &root ) == S_OK)
			{
				HXUIOBJ back = XuiSceneGetBackScene( root );
				XuiSceneNavigateBack( root, back, XUSER_INDEX_ANY );
				handled = true;
			}
		}
	}
	else
	{
		hr= XuiElementGetId(hObj, &pszId);
		if (SUCCEEDED(hr))
		{
			String<64> sendFriendRequestButtonName(kSendFriendRequestButtonName);
			String<64> playerReviewButtonName(kPlayerReviewButtonName);
			String<64> viewGamercardButtonName(kViewGamercardButtonName);
			String<64> bootPlayerButtonName(kBootPlayerButtonName);
			String<64> objectName(pszId);
			
			if (objectName==sendFriendRequestButtonName) handled= HandleSendFriendRequest(controllerIndex);
			else if (objectName==playerReviewButtonName) handled= HandlePlayerReview(controllerIndex);
			else if (objectName==viewGamercardButtonName) handled= HandleViewGamercard(controllerIndex);
			else if (objectName==bootPlayerButtonName) handled= HandleBootPlayer(controllerIndex);
		}
	}
	
	return handled;
}

void XuiPlayerDetailsScene::InitializeHumanPlayerTabScene(
	void)
{
	// initialize buttons for viewing a human player
	PlayerId creatorPid= mViewingPlayerPid;
	Player *creatorPlayer= PlayerManager.FindPlayer(creatorPid);
	PlayerId targetPid= mViewedPlayer.id;
	ASSERT(creatorPlayer!=NULL);
	UserData *creatorUser= UserManager.GetUser(creatorPlayer->GetControllerIndex());
	ASSERT(creatorUser!=NULL);
	bool showFriendRequestButton= true;
	bool showPlayerReviewButton= true;
	bool showGamercardButton= true;
	bool showBootPlayerButton= true;
	bool showGuestPlayerHasNoOptionsText= false;
	
	// Don't allow booting of local players
	Player *target = PlayerManager.FindPlayer(targetPid);
	if ((target != NULL) && (target->IsLocal()))
	{
		showBootPlayerButton= false;
	}

	// Don't show boot option on clients or in matchmaking
	if (!Network.IsServer() || Matchmaking.IsStarted())
	{
		showBootPlayerButton= false;
	}

	if (creatorPid==targetPid)
	{
		showBootPlayerButton= false;
		showFriendRequestButton= false;
		showPlayerReviewButton= false;
	}
	if (creatorUser->IsSignedInToLive())
	{
		if (creatorUser->IsGuest())
		{
			showFriendRequestButton= false;
			showPlayerReviewButton= false;
			showGamercardButton= false;
			showBootPlayerButton= false;
			showGuestPlayerHasNoOptionsText= true;
		}
	}
	else
	{
		showFriendRequestButton= false;
		showPlayerReviewButton= false;
	}
	
	mSendFriendRequestButton.SetVisible(showFriendRequestButton);
	mPlayerReviewButton.SetVisible(showPlayerReviewButton);
	mViewGamercardButton.SetVisible(showGamercardButton);
	mBootPlayerButton.SetVisible(showBootPlayerButton);
	mGuestPlayerHasNoOptionsText.SetVisible(showGuestPlayerHasNoOptionsText);

	// Hide description for guest view (it contains placeholder text) 
	bool anyButtons = !showGuestPlayerHasNoOptionsText;
	mHumanDescriptionText.SetVisible( anyButtons );

	// view gamercard is the default focus element
	if (mViewGamercardButton.IsValid())
	{
		HRESULT hr= XuiElementSetFocus(mViewGamercardButton);
		
		if (!SUCCEEDED(hr))
		{
			WARNING("failed to set view gamercard control as the focused element!");
		}
	}
	
	return;
}

bool XuiPlayerDetailsScene::HandleSendFriendRequest(
	BYTE userIndex)
{
	Player *self= PlayerManager.FindPlayerByControllerIndex(userIndex);
	bool success= false;
	
	if (self!=NULL &&
		mViewedPlayer.xuid!=self->GetXuid())
	{
	/*
		DWORD result= XShowFriendRequestUI(userIndex, mViewedPlayer.xuid);
		success= (result==ERROR_SUCCESS);
	*/

	}
	
	if (!success)
	{
		Audio.Instance.PlayCue(AudioCue::InvalidClick);
		WARNING("failed to show friend request UI!");
	}
	
	return success;
}

bool XuiPlayerDetailsScene::HandlePlayerReview(
	BYTE userIndex)
{
	Player *self= PlayerManager.FindPlayerByControllerIndex(userIndex);
	bool success= false;
	
	if (self!=NULL &&
		mViewedPlayer.xuid!=self->GetXuid())
	{
		DWORD result= XShowPlayerReviewUI(userIndex, mViewedPlayer.xuid);
		success= (result==ERROR_SUCCESS);
	}
	
	if (!success)
	{
		Audio.Instance.PlayCue(AudioCue::InvalidClick);
		WARNING("failed to show player review UI!");
	}
	
	return success;
}

bool XuiPlayerDetailsScene::HandleViewGamercard(
	BYTE userIndex)
{
	DWORD result= XShowGamerCardUI(userIndex, mViewedPlayer.xuid);
	bool success= (result==ERROR_SUCCESS);
	
	if (!success)
	{
		Audio.Instance.PlayCue(AudioCue::InvalidClick);
		WARNING("failed to show gamercard UI!");
	}
	
	return success;
}

bool XuiPlayerDetailsScene::HandleBootPlayer(
	BYTE userIndex)
{
	// invoke a confirmation dialog
	XuiDialogInputStruct dialogInput= { HandleDialogFunctor() };
	DWORD errorMessageId= IDS_ALERT_BOOT_PLAYER_DIALOG_MESSAGE;
	DWORD customTitleId= IDS_ALERT_BOOT_PLAYER_DIALOG_TITLE;
	DWORD customOKButtonStringId= IDS_ALERT_BOOT_PLAYER_DIALOG_OK_BUTTON;
	DWORD customCancelStringButtonId= IDS_ALERT_BOOT_PLAYER_DIALOG_CANCEL_BUTTON;
	
	DisplayAlertDialog(
		userIndex,
		mTabScene,
		AlertDialogStyle::OKCancel,
		errorMessageId,
		customTitleId,
		&dialogInput,
		customOKButtonStringId,
		customCancelStringButtonId);
	
	return true;
}

void XuiPlayerDetailsScene::HandleDialog(
	XuiDialogReturnStruct &input)
{
	if (input.m_classId==XuiAlertDialog::StaticClassId())
	{
		if (input.m_resultEnum==XuiDialogReturnStruct::DIALOG_RESULT_OK)
		{
			NetSession *session= Network.GetSession();
			bool success= false;
			
			if ((session->IsLive() || session->IsSysLink()) && session->IsServer())
			{
				// cannot boot from matchmaking games
				bool canBoot= session->IsLive() ? !Matchmaking.IsStarted() : true;
				
				if (canBoot)
				{
					if (mViewedPlayer.id!=PlayerId::Invalid)
					{
						success= Game.BootPlayerFromGame(mViewedPlayer.id);
					}
				}
			}
			
			if (!success)
			{
				Audio.Instance.PlayCue(AudioCue::InvalidClick);
				WARNING("failed to boot selected player from the game");
			}
		}
	}
	
	return;
}

/* ---------- public code */

XuiPlayerDetailsScene *GetActivePlayerDetailsScene(
	void)
{
	return gPlayerDetailsSceneSingleton;
}
