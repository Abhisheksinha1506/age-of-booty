/*
XuiLobbyScreen.cpp
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Friday January 18, 2008 9:47am Stefan S.

*/

/* ---------- headers */

#include "stdafx.h"
//#include <xonline.h>

#include "Xui\XuiLobbyScreen.h"
#include "Xui\XuiLobbyList.h"
#include "Xui\XuiMapList.h"
#include "Xui\XuiMiniMapImage.h"
#include "Xui\XuiQuitDialog.h"
#include "Xui\XuiMatchmakingProgressScreen.h"
#include "Xui\XuiPlayerDetailsScreen.h"
#include "UI\StringTable.h"
#include "World\World.h"
#include "Player\PlayerManager.h"
#include "Modes\PlayMode.h"
#include "Modes\TitleMode.h"
#include "Modes\LobbyMode.h"
#include "Network\SignIn.h"
#include "Network\NetSession.h"
#include "Live\Matchmaking.h"

/* ---------- constants */

// XUI elements
static const WCHAR *kLobbyScreenClassName= L"LobbyScreen"; // formerly known as "LobbyMenu"
// scenes
static const char *kLobbyTabSceneName= "LobbyTabScene";
static const char *kLobbyTabSceneOfficialMatchName= "Tab1";
static const char *kLobbyTabSceneOfficialMatchTransitionToGameName = "Tab2";
static const char *kLobbyTabScenePrivateMatchMemberName= "Tab3";
static const char *kLobbyTabScenePrivateMatchLeaderName= "Tab4";
// controls
static const char *kPlayerListName= "PlayerList";
//static const char *kVotingOptionsListName= "VotingOptionsList";
static const char *kStartGameButtonName= "StartGameButton";
static const char *kChangeSettingsButtonName= "ChangeSettingsButton";
static const char *kChangeLobbyButtonName= "ChangeLobbyButton";
static const char *kInviteFriendsButtonName= "InviteFriendsButton";
static const char *kChooseMapButtonName= "ChooseMapButton";
static const char *kTeamPreviousButtonName= "TeamPreviousButton";
static const char *kTeamNextButtonName= "TeamNextButton";
static const WCHAR *kYButtonName= L"YButton";
static const WCHAR *kXButtonName= L"XButton";
static const char *kBackButtonName= "BackButton";
// information
// common
static const char *kPartyLeaderCalloutTextName= "PartyLeaderCalloutText"; // "so-and-so is the party leader"
static const char *kMatchTypeTextName= "MatchTypeText"; // "Match Type: blah"
static const char *kStatusTextName= "StatusText"; // "Ready to Start" etc.
//###stefan $NOTE don't update any more static const char *kChangeTeamCalloutTextName= "TeamChangeText"; // "< Change Team >"
// game options
static const char *kStartingResourcesTextName= "StartingResourcesText"; // "start with: blah"
static const char *kWinConditionsTextName= "WinConditionsText"; // "first to 5" etc.
static const char *kMapSizeTextName= "MapSizeText"; // "size: w x h" etc.
static const char *kMapNameTextName= "MapNameText"; // "treasure island"
// matchmaking
static const char *kProgressOverlayScene= "ProgressOverlay";
static const char *kProgressOverlaySpinnerImage= "OverlayProgressImage";
static const char *kProgressOverlayStatusText= "OverlayStatusText";
static const char *kPlaylistNameTextName= "PlaylistNameText"; // "4v4"
//static const char *kVotingStatusTextName= "VotingStatusText"; // "you have voted"
static const char *kCountdownTimerTextName= "CountdownTimerText"; // "10... 9... 8..."
static const char *kWaitingSpinnerImageName= "WaitingSpinnerImage";
// mini-map
static const char *kMiniMapImageName= "MiniMapImage";
static const char *kCALogoImageName= "CALogoImage";

static const long kMaximumInterfaceTextSize= 256;

/* ---------- private prototypes */

static bool UserIsGuest(BYTE controllerIndex);
static void UpdatePartyLeaderCalloutText(XuiStateObject &textElement);
static void UpdateMatchTypeText(XuiStateObject &textElement);
static void UpdateStatusText(XuiStateObject &textElement);
//###stefan $NOTE don't update any more static void UpdateChangeTeamCalloutText(XuiStateObject &textElement);
static void UpdateStartingResourcesText(XuiStateObject &textElement);
static void UpdateWinConditionsText(XuiStateObject &textElement);
static void UpdateMapSizeText(XuiStateObject &textElement);
static void UpdateMapNameText(XuiStateObject &textElement);
static void UpdatePlaylistNameText(XuiStateObject &textElement);
//static void UpdateVotingStatusText(XuiStateObject &textElement);
static void UpdateCountdownTimerText(XuiStateObject &textElement);
static void UpdateWaitingSpinnerImage(XuiStateObject &imageElement);
static void UpdateMiniMapImage(XuiStateObject &imageElement);
static void UpdateCALogoImage(XuiStateObject &imageElement);

//###stefan $NOTE unused static bool ChangeTeamsAllowedForController(BYTE controllerIndex);
static bool HandleTeamChange(BYTE controllerIndex, long direction);

/* ---------- XuiLobbyTabScene */

XuiLobbyTabScene::XuiLobbyTabScene(
	void) :
		CustomXuiClass(kLobbyScreenClassName, XUI_CLASS_TABSCENE),
		mLobbyTabScene(NULL)
{
	mTabSceneOfficialMatch= NULL;
	mTabSceneOfficialMatchTransitionToGame= NULL;
	mTabScenePrivateMatchMember= NULL;
	mTabScenePrivateMatchLeader= NULL;
	
	return;
}

XuiLobbyTabScene::~XuiLobbyTabScene(
	void)
{
	return;
}

void XuiLobbyTabScene::Update(
	void)
{
	UpdateCurrentTabScene();
	
	return;
}

void XuiLobbyTabScene::UpdateCurrentTabScene(
	void)
{
	if (mLobbyTabScene!=NULL)
	{
		HXUIOBJ currentTabScene;
		TabScene currentTab= (TabScene)XuiTabSceneGetCurrentTab(mLobbyTabScene, &currentTabScene);
		TabScene desiredTab= TabScene::Invalid;
		BOOL currentVisibility= XuiElementIsShown(mLobbyTabScene);
		BOOL desiredVisibility;
		bool disposeScreen= false;
		HRESULT hr;
		
		switch (Game.GetStatus())
		{
			case GameClass::None:
			{
				// no scene
				break;
			}
			case GameClass::Lobby:
			{
				if (Matchmaking.IsStarted())
				{
					if (Matchmaking.IsMapSelected())
					{
						desiredTab= TabScene::OfficialMatchTransitionToGame;
					}
					else
					{
						desiredTab= TabScene::OfficialMatch;
					}
				}
				else
				{
					NetSession *session= Network.GetSession();
					
					if (session->IsServer())
					{
						desiredTab= TabScene::PrivateMatchLeader;
					}
					else
					{
						desiredTab= TabScene::PrivateMatchMember;
					}
				}
				break;
			}
			case GameClass::Starting:
			{
				desiredTab= currentTab; //removed TabScene::TransitionToGame;
				break;
			}
			case GameClass::Playing:
			{
				disposeScreen= true;
				break;
			}
			case GameClass::PostGame:
			{
				// nothing to do here
				break;
			}
		}
		
		desiredVisibility= (desiredTab!=TabScene::Invalid);
		
		// update visibility changes
		if (currentVisibility!=desiredVisibility)
		{
			hr= XuiElementSetShow(mLobbyTabScene, desiredVisibility);
			if (SUCCEEDED(hr))
			{
				currentVisibility= desiredVisibility;
			}
			else
			{
				WARNING("###warning: failed to set lobby scene ui visibility");
			}
		}
		
		// update tab scene changes
		if (currentTab!=desiredTab)
		{
			if (currentVisibility)
			{
				hr= XuiTabSceneGoto(mLobbyTabScene, desiredTab, TRUE);
				
				if (SUCCEEDED(hr))
				{
					currentTab= (TabScene)XuiTabSceneGetCurrentTab(mLobbyTabScene, &currentTabScene);
					ASSERT(currentTab==desiredTab);
				}
				else
				{
					WARNING("###warning: failed to set the desired lobby tab scene!");
				}

				// close QuitDialog if it's open while being yanked from Private to Player match
				if (XuiQuitDialog::IsOpen())
				{
					XuiQuitDialog::Hide();
					XuiQuitDialog::Show(); // Note: this Show() function is not working yet?
				}

				// Closes player details scene if it's open
				XuiPlayerDetailsScene::DestroyInstance();
			}
		}
		
		// if visible, update displayed contents
		if (currentVisibility)
		{
			switch (currentTab)
			{
				case TabScene::OfficialMatch: UpdateOfficialMatchScene(); break;
				case TabScene::OfficialMatchTransitionToGame: UpdateOfficialMatchTransitionToGameScene(); break;
				case TabScene::PrivateMatchMember: UpdatePrivateMatchMemberScene(); break;
				case TabScene::PrivateMatchLeader: UpdatePrivateMatchLeaderScene(); break;
				default: break; // nothing to do
			}
		}
		
		// Hide ChangeTeam control when teams are being determined by matchmaking?
		if (currentTabScene != NULL)
		{
			bool canChangeTeams = false;
			for (unsigned user=0; user<XUSER_MAX_COUNT; ++user)
			{
				Player* player = PlayerManager.FindPlayerByControllerIndex( user );
				if (player != NULL)
				{
					if (player->IsFullLobbyMember()) //player->GetTeam() != TeamId::Neutral)
					{
						canChangeTeams = true;
					}
				}
			}
			if (Matchmaking.IsStarted() && canChangeTeams)
			{
				if (!Matchmaking.IsAllowedToChangeTeams())
				{
					canChangeTeams = false;
				}
				else
				{
					//Debug::Print("ok to change?\n");
				}
			}
			HXUIOBJ panel = Xui.FindChild( currentTabScene, L"ChangeFaction");
			if (panel != NULL)
			{
				// Todo: hard to cache when tab scene has not class?
				XuiElementSetShow(panel, canChangeTeams);
			}
		}

		if (disposeScreen)
		{
			// in practice, we never get here b/c higher-level code closes down this UI
			XuiDestroyObject(mLobbyTabScene);
			mLobbyTabScene= NULL;
		}
	}
	
	return;
}

void XuiLobbyTabScene::UpdateOfficialMatchScene(
	void)
{
	// information
	// common
	//###stefan $NOTE don't update any more XuiStateObject changeTeamCalloutText= NULL; // kChangeTeamCalloutTextName
	XuiStateObject matchTypeText= NULL; // kMatchTypeTextName
	XuiStateObject statusText= NULL; // kStatusTextName
	// matchmaking
	XuiStateObject progressOverlayScene= NULL; //kProgressOverlayScene
	XuiStateObject progressOverlaySpinnerImage= NULL; //kProgressOverlaySpinnerImage
	XuiStateObject progressOverlayStatusText= NULL; //kProgressOverlayStatusText
	XuiStateObject playlistNameText= NULL; // kPlaylistNameTextName
	XuiStateObject votingStatusText= NULL; // kVotingStatusTextName
	XuiStateObject countdownTimerText= NULL; // kCountdownTimerTextName
	XuiStateObject waitingSpinnerImage= NULL; // kWaitingSpinnerImageName
	// mini-map
	XuiStateObject miniMapImage= NULL; // kMiniMapImageName
	XuiStateObject caLogoImage= NULL; // kCALogoImageName
	XuiClass::ItemRef itemList[]=
	{
		// information
		// common
		//###stefan $NOTE don't update any more {&changeTeamCalloutText, kChangeTeamCalloutTextName},
		{&matchTypeText, kMatchTypeTextName},
		{&statusText, kStatusTextName},
		// matchmaking
		{&progressOverlayScene, kProgressOverlayScene},
		//{&progressOverlaySpinnerImage, kProgressOverlaySpinnerImage},
		{&progressOverlayStatusText, kProgressOverlayStatusText},
		{&playlistNameText, kPlaylistNameTextName},
		//{&votingStatusText, kVotingStatusTextName},
		//{&countdownTimerText, kCountdownTimerTextName},
		//{&waitingSpinnerImage, kWaitingSpinnerImageName},
		// mini-map
		//{&miniMapImage, kMiniMapImageName},
		//{&caLogoImage, kCALogoImageName},
		{&mTeamPreviousButton, "Left_Bumper_Icon" },
		{&mTeamNextButton, "Right_Bumper_Icon" }
	};
	
	// find child objects for the current tab scene
	Xui.FindChildren(mTabSceneOfficialMatch, itemList, countof(itemList));
	// update child objects
	//###stefan $NOTE don't update any more UpdateChangeTeamCalloutText(changeTeamCalloutText);
	UpdateMatchTypeText(matchTypeText);
	UpdateStatusText(statusText);
	UpdatePlaylistNameText(playlistNameText);
	//UpdateVotingStatusText(votingStatusText);
	UpdateCountdownTimerText(countdownTimerText);
	UpdateWaitingSpinnerImage(waitingSpinnerImage);
	UpdateMiniMapImage(miniMapImage);
	UpdateCALogoImage(caLogoImage);
#if 1
	UpdateStatusText(progressOverlayStatusText);
	UpdateWaitingSpinnerImage(progressOverlaySpinnerImage);

#else
	//###stefan $TODO this needs work, specifically invoking the QuitConfirmationDialog from an overlayed scene does not work well
	// might want to just make this an additional scene in the matchmaking lobby tab, which we toggle visibility
	// monitor whether or not we need to display the progress overlay UI
	if (!XuiMatchmakingProgressScene::Active() &&
		!XuiQuitDialog::Active())
	{
		GameStartStatus status;
		GameLobby &lobby= GameLobby::Get();
		bool gameCanStart= lobby.GameCanStart(status);
		
		if (!gameCanStart)
		{
			HXUIOBJ parentScreen= Xui.GetTopParentScene(mTabSceneOfficialMatch, true);
			XuiDialogInputStruct nullDialogInput;
			HXUIOBJ progressOverlay= Xui.DisplayDialog(kMatchmakingProgressScreenResourceName, PlayerId::Invalid, &nullDialogInput, parentScreen, XUSER_INDEX_ANY);
			
			if (progressOverlay==NULL)
			{
				ERROR("failed to invoke matchmaking progress overlay UI!");
			}
		}
	}
#endif
	
	return;
}

void XuiLobbyTabScene::UpdateOfficialMatchTransitionToGameScene(
	void)
{
	// information
	// common
	XuiStateObject matchTypeText= NULL; // kMatchTypeTextName
	XuiStateObject statusText= NULL; // kStatusTextName
	XuiStateObject playlistNameText= NULL; // kPlaylistNameTextName
	// game options
	XuiStateObject startingResourcesText= NULL; // kStartingResourcesTextName
	XuiStateObject winConditionsText= NULL; // kWinConditionsTextName
	XuiStateObject mapSizeText= NULL; // kMapSizeTextName
	XuiStateObject mapNameText= NULL; // kMapNameTextName
	// mini-map
	XuiStateObject miniMapImage= NULL; // kMiniMapImageName
	XuiStateObject caLogoImage= NULL; // kCALogoImageName
	XuiClass::ItemRef itemList[]=
	{
		// information
		// common
		//###stefan $NOTE don't update any more {&changeTeamCalloutText, kChangeTeamCalloutTextName},
		{&matchTypeText, kMatchTypeTextName},
		{&statusText, kStatusTextName},
		{&playlistNameText, kPlaylistNameTextName},
		// game options
		{&startingResourcesText, kStartingResourcesTextName},
		{&winConditionsText, kWinConditionsTextName},
		{&mapSizeText, kMapSizeTextName},
		{&mapNameText, kMapNameTextName},
		// mini-map
		{&miniMapImage, kMiniMapImageName},
		{&caLogoImage, kCALogoImageName},
		{&mTeamPreviousButton, "Left_Bumper_Icon" },
		{&mTeamNextButton, "Right_Bumper_Icon" }
	};
	
	// find child objects for the current tab scene
	Xui.FindChildren(mTabSceneOfficialMatchTransitionToGame, itemList, countof(itemList));
	// update child objects
	UpdateMatchTypeText(matchTypeText);
	UpdateStatusText(statusText);
	UpdatePlaylistNameText(playlistNameText);
	UpdateStartingResourcesText(startingResourcesText);
	UpdateWinConditionsText(winConditionsText);
	UpdateMapSizeText(mapSizeText);
	UpdateMapNameText(mapNameText);
	UpdateMiniMapImage(miniMapImage);
	UpdateCALogoImage(caLogoImage);
	
	return;
}

void XuiLobbyTabScene::UpdatePrivateMatchMemberScene(
	void)
{
	// information
	// common
	//###stefan $NOTE don't update any more XuiStateObject changeTeamCalloutText= NULL; // kChangeTeamCalloutTextName
	XuiStateObject partyLeaderCalloutText= NULL; // kPartyLeaderCalloutTextName
	XuiStateObject matchTypeText= NULL; // kMatchTypeTextName
	XuiStateObject statusText= NULL; // kStatusTextName
	// game options
	XuiStateObject startingResourcesText= NULL; // kStartingResourcesTextName
	XuiStateObject winConditionsText= NULL; // kWinConditionsTextName
	XuiStateObject mapSizeText= NULL; // kMapSizeTextName
	XuiStateObject mapNameText= NULL; // kMapNameTextName
	// mini-map
	XuiStateObject miniMapImage= NULL; // kMiniMapImageName
	XuiStateObject caLogoImage= NULL; // kCALogoImageName
	XuiClass::ItemRef itemList[]=
	{
		// information
		// common
		//###stefan $NOTE don't update any more {&changeTeamCalloutText, kChangeTeamCalloutTextName},
		{&partyLeaderCalloutText, kPartyLeaderCalloutTextName},
		{&matchTypeText, kMatchTypeTextName},
		{&statusText, kStatusTextName},
		// game options
		{&startingResourcesText, kStartingResourcesTextName},
		{&winConditionsText, kWinConditionsTextName},
		{&mapSizeText, kMapSizeTextName},
		{&mapNameText, kMapNameTextName},
		// mini-map
		{&miniMapImage, kMiniMapImageName},
		{&caLogoImage, kCALogoImageName},
		{&mTeamPreviousButton, "Left_Bumper_Icon" },
		{&mTeamNextButton, "Right_Bumper_Icon" }
	};
	
	// find child objects for the current tab scene
	Xui.FindChildren(mTabScenePrivateMatchMember, itemList, countof(itemList));
	// update child objects
	//###stefan $NOTE don't update any more UpdateChangeTeamCalloutText(changeTeamCalloutText);
	UpdatePartyLeaderCalloutText(partyLeaderCalloutText);
	UpdateMatchTypeText(matchTypeText);
	UpdateStatusText(statusText);
	UpdateStartingResourcesText(startingResourcesText);
	UpdateWinConditionsText(winConditionsText);
	UpdateMapSizeText(mapSizeText);
	UpdateMapNameText(mapNameText);
	UpdateMiniMapImage(miniMapImage);
	UpdateCALogoImage(caLogoImage);
	
	return;
}

void XuiLobbyTabScene::UpdatePrivateMatchLeaderScene(
	void)
{
	// controls
	XuiStateObject changeLobbyButton= NULL; // kChangeLobbyButtonName
	XuiStateObject changeMapButton= NULL; // kChooseMapButtonName
	// information
	// common
	//###stefan $NOTE don't update any more XuiStateObject changeTeamCalloutText= NULL; // kChangeTeamCalloutTextName
	XuiStateObject matchTypeText= NULL; // kMatchTypeTextName
	XuiStateObject statusText= NULL; // kStatusTextName
	// game options
	XuiStateObject startingResourcesText= NULL; // kStartingResourcesTextName
	XuiStateObject winConditionsText= NULL; // kWinConditionsTextName
	XuiStateObject mapSizeText= NULL; // kMapSizeTextName
	XuiStateObject mapNameText= NULL; // kMapNameTextName
	// mini-map
	XuiStateObject miniMapImage= NULL; // kMiniMapImageName
	XuiStateObject caLogoImage= NULL; // kCALogoImageName
	XuiClass::ItemRef itemList[]=
	{
		// controls
		{&changeLobbyButton, kChangeLobbyButtonName},
		{&changeMapButton, kChooseMapButtonName},
		// information
		// common
		//###stefan $NOTE don't update any more {&changeTeamCalloutText, kChangeTeamCalloutTextName},
		{&matchTypeText, kMatchTypeTextName},
		{&statusText, kStatusTextName},
		// game options
		{&startingResourcesText, kStartingResourcesTextName},
		{&winConditionsText, kWinConditionsTextName},
		{&mapSizeText, kMapSizeTextName},
		{&mapNameText, kMapNameTextName},
		// mini-map
		{&miniMapImage, kMiniMapImageName},
		{&caLogoImage, kCALogoImageName},
		{&mTeamPreviousButton, "Left_Bumper_Icon" },
		{&mTeamNextButton, "Right_Bumper_Icon" },
		{&mInviteFriendsButton, kInviteFriendsButtonName},
	};
	
	// find child objects for the current tab scene
	Xui.FindChildren(mTabScenePrivateMatchLeader, itemList, countof(itemList));
	// update child objects
	//###stefan $NOTE don't update any more UpdateChangeTeamCalloutText(changeTeamCalloutText);
	UpdateMatchTypeText(matchTypeText);
	UpdateStatusText(statusText);
	UpdateStartingResourcesText(startingResourcesText);
	UpdateWinConditionsText(winConditionsText);
	UpdateMapSizeText(mapSizeText);
	UpdateMapNameText(mapNameText);
	UpdateMiniMapImage(miniMapImage);
	UpdateCALogoImage(caLogoImage);
	// if this is not a Live-enabled game, hide the change-lobby button
	if (!Network.GetSession()->IsLive())
	{
		changeLobbyButton.SetVisible(false);
	}
	
	return;
}

// static
void XuiLobbyTabScene::RegisterControls(
	void)
{
#if defined(USE_NEW_PREGAME_LOBBY_SCREEN)
	HRESULT hr= LobbyList::Register();
	
	if (FAILED(hr))
	{
		ERROR("###error: failed to register lobby list controls!");
	}
#endif //USE_NEW_PREGAME_LOBBY_SCREEN
	
	return;
}

HRESULT XuiLobbyTabScene::CreateInstance(
	HXUIOBJ hObj)
{
	HRESULT result= S_OK;
	
	if (mLobbyTabScene != NULL)
	{
		ERROR("###error: you cannot have more than one instance of the Lobby Screen");
		result= E_FAIL;
	}
	if (Game.GetLobbyOwner() == PlayerId::Invalid)
	{
		WARNING("###warning: there is no lobby owner");
	}
	
	return result;
}

bool XuiLobbyTabScene::HandleInit(
	HXUIOBJ hObj)
{
	// disable user-tabbing; it's controlled programatically
	XuiTabSceneEnableTabbing(hObj, FALSE);
	
	// locate tabs
	mLobbyTabScene= hObj;

	XuiClass::ItemRef sceneItemList[]=
	{
		{&mTabSceneOfficialMatch, kLobbyTabSceneOfficialMatchName},
		{&mTabSceneOfficialMatchTransitionToGame, kLobbyTabSceneOfficialMatchTransitionToGameName},
		{&mTabScenePrivateMatchMember, kLobbyTabScenePrivateMatchMemberName},
		{&mTabScenePrivateMatchLeader, kLobbyTabScenePrivateMatchLeaderName},
	};
	Xui.FindDirectChildren(mLobbyTabScene, sceneItemList, countof(sceneItemList));

	XuiClass::ItemRef buttonList[]=
	{
		{&mStartGameButton, kStartGameButtonName },
		{&mChangeSettingsButton, kChangeSettingsButtonName },
		{&mChangeLobbyButton, kChangeLobbyButtonName },
		{&mChooseMapButton, kChooseMapButtonName },
		{&mBackButton, kBackButtonName },
	};
	Xui.FindChildren(mLobbyTabScene, buttonList, countof(buttonList));

	// default to Start Game button if we are the host box in a private match
	if (Network.IsServer() &&
		Game.GetStatus()==GameClass::Lobby &&
		!Matchmaking.IsStarted())
	{
		if (mStartGameButton.IsValid())
		{
			HRESULT hr= XuiElementSetFocus(mStartGameButton);
			
			if (!SUCCEEDED(hr))
			{
				WARNING("Failed to set initial focus to Start Game button in the lobby");
			}
		}
	}

	for (int i = 0; i < XUSER_MAX_COUNT; i++)
	{
		m_lshoulderDown[i] = false;
		m_rshoulderDown[i] = false;
	}

	
	Functor1<XuiLobbyTabScene, XINPUT_KEYSTROKE&> input_func(this, &XuiLobbyTabScene::CustomInputHandler);
	Xui.SetCustomInputHandler( input_func );

	return false; // keep passing Init message up the chain
}

void XuiLobbyTabScene::HandleDestroy( HXUIOBJ hObj )
{
	Xui.ClearCustomInputHandler();

	mLobbyTabScene= NULL;
	mTabSceneOfficialMatch= NULL;
	mTabSceneOfficialMatchTransitionToGame= NULL;
	mTabScenePrivateMatchMember= NULL;
	mTabScenePrivateMatchLeader= NULL;
	
	return;
}


//-----------------------------------------------------------------------------

void XuiLobbyTabScene::CustomInputHandler(XINPUT_KEYSTROKE &keyStroke)
{
	BYTE user = keyStroke.UserIndex;

	// Check if the lobby screen has focus (there could be an alert dialog)
	static HXUICLASS lobby_screen_class = XuiFindClass( L"LobbyScreen" );
	bool lobby_screen_has_focus = false;
	HXUIOBJ node = XuiElementGetFocus();
	while(node != NULL)
	{
		HXUICLASS node_class = XuiGetObjectClass( node );
		if (node_class != lobby_screen_class)
		{
			XuiElementGetParent( node, &node );
		}
		else
		{
			lobby_screen_has_focus = true;
			break;
		}
	}

	if (lobby_screen_has_focus)
	{
		// If some element in the lobby has focus, do custom input handling
		// depending if the user is signed in or is ghosted
		bool signed_in = SignIn.IsSignedIn(user);
		UserData *data = UserManager.GetUser(user);
		bool ghosted = ((data != NULL) && data->IsHidden());

		if (!signed_in)
		{
			// Ignore all input from users that aren't signed in except when they
			// press 'A', 'X' or 'Start'.  In those cases, show the 4-way sign in
			if ((keyStroke.Flags == XINPUT_KEYSTROKE_KEYDOWN) && ((keyStroke.VirtualKey == VK_PAD_A) || (keyStroke.VirtualKey == VK_PAD_X) || (keyStroke.VirtualKey == VK_PAD_START)))
			{
				HandleShowSignInUI(user);
			}
		}
		else if (ghosted)
		{
			// Only pay attention to 'X' and 'Start' from ghosted users
			if ((keyStroke.Flags == XINPUT_KEYSTROKE_KEYDOWN) && ((keyStroke.VirtualKey == VK_PAD_X) || (keyStroke.VirtualKey == VK_PAD_START)))
			{
				HandleJoinLeaveButton(user);
			}
		}
		else
		{
			ASSERT( signed_in && !ghosted );
			// If user is signed in and not ghosted, let xui handle input
			XuiProcessInput(&keyStroke);
		}
	}
	else
	{
		// Lobby doesn't have focus, so let xui handle all input
		XuiProcessInput(&keyStroke);
	}
}

//-----------------------------------------------------------------------------

//###stefan $REVIEW
// capture low-level button presses for these
// the Xui tabbed-scene interface seems to eat up shoulder button presses despite everything I have tried
bool XuiLobbyTabScene::HandleKeyDown(
	BYTE userIndex,
	DWORD keyCode)
{
	bool handled= false;

	// early out if user index is out of range
	if (userIndex >= XUSER_MAX_COUNT)
	{
		return handled;
	}

	switch (keyCode)
	{
		case VK_PAD_LSHOULDER:
			if(!m_lshoulderDown[userIndex])
			{
				m_lshoulderDown[userIndex] = true;
				handled= HandlePreviousTeamButton(userIndex);
			}
			break;

		case VK_PAD_RSHOULDER:
			if(!m_rshoulderDown[userIndex])
			{
				m_rshoulderDown[userIndex] = true;
				handled= HandleNextTeamButton(userIndex);
			}
			break;
	}
	
	return handled;
}

bool XuiLobbyTabScene::HandleKeyUp( BYTE userIndex, DWORD keyCode )
{
	bool handled = false;

	// early out if user index is out of range
	if (userIndex >= XUSER_MAX_COUNT)
	{
		return handled;
	}

	switch (keyCode)
	{
		case VK_PAD_LSHOULDER:
			m_lshoulderDown[userIndex] = false;
			break;
		case VK_PAD_RSHOULDER:
			m_rshoulderDown[userIndex] = false;
			break;
	}

	return handled;
}

//-----------------------------------------------------------------------------

bool XuiLobbyTabScene::HandlePress(	HXUIOBJ hObj, BYTE controllerIndex )
{
	bool handled = false;
	
	// Don't allow hidden players to press these buttons?
	Player* player = PlayerManager.FindPlayerByControllerIndex( controllerIndex );
	if (player != NULL)
	{
		LPCWSTR obj_id = NULL;
		XuiElementGetId( hObj, &obj_id );
		if (wcsicmp(obj_id, kYButtonName) == 0)
		{
			handled = HandleFriendsListButton(controllerIndex);
		}
		else if (wcsicmp(obj_id, L"LocalJoinLeaveButton" ) == 0)
		{
			handled = HandleJoinLeaveButton(controllerIndex);
		}
		else if (hObj == mInviteFriendsButton)
		{
			handled = HandleInviteFriendsButton(controllerIndex);
		}
		else if (hObj == mBackButton)
		{
			handled = HandleBackButton(controllerIndex);
		}
		else if (hObj == mChangeSettingsButton)
		{
			handled = HandleChangeSettingsButton(controllerIndex);
		}
		else if (hObj == mChangeLobbyButton)
		{
			handled = HandleSwitchLobbyButton(controllerIndex);
		}
		else if (hObj == mChooseMapButton)
		{
			handled = HandleChooseMapButton(controllerIndex);
		}
		else if (hObj == mStartGameButton)
		{
			handled = HandleStartGameButton(controllerIndex);
		}
#if 1 // Todo: not able to capture shoulder buttons with XUI file?
		else if (hObj == mTeamPreviousButton )
		{
			handled = HandlePreviousTeamButton(controllerIndex);
		}
		else if (hObj == mTeamNextButton )
		{
			handled = HandleNextTeamButton(controllerIndex);
		}
#endif
	}
	
	return handled;
}

//

bool XuiLobbyTabScene::HandleInviteFriendsButton(BYTE controllerIndex)
{
	bool handled = false;

	NetworkClass::GamespyBuddyList::const_iterator it = Network.mGamespyBuddies.begin();
	for ( ; it != Network.mGamespyBuddies.end(); ++it )
	{
		const NetworkClass::GamespyBuddyInfo & b = *it;
		Network.GamespyInvitePlayer( b.mProfile, (const gsi_char*) L"age of booty testing" );
	}

	return handled;
}

//-----------------------------------------------------------------------------

bool XuiLobbyTabScene::HandleJoinLeaveButton(BYTE userIndex)
{
	bool handled = true;

	Player* player = PlayerManager.FindPlayerByControllerIndex( userIndex );
	UserData* user = UserManager.GetUser( userIndex );
	if (player != NULL)
	{
		bool is_guest = UserManager.GetUser(userIndex)->IsGuest();
		bool handle_like_back_button = false;
		{
			int num_non_guests = 0;
			if (!is_guest)
			{
				// If player isn't a guest, see if they're the only non-guest left
				int num_local_non_guests = false;
				PlayerList players = PlayerManager.GetPlayerList();
				FOREACH (PlayerList, players, it)
				{
					Player *player = *it;
					if (player->IsLocal() && player->IsHuman())
					{
						UserData *u = UserManager.GetUser(player->GetControllerIndex());
						ASSERT( u != NULL );
						if ((u != NULL) && (u->IsGuest() == false))
						{
							num_local_non_guests++;
						}
					}
				}

				if (num_local_non_guests == 1)
				{
					// If we're the only non-guest account left then handle
					// the 'x' button press like a back button press
					handle_like_back_button = true;
				}
			}
		}

		if (handle_like_back_button)
		{
			handled = HandleBackButton( userIndex );
		}
		else
		{
			if (!Matchmaking.IsStarted() || Matchmaking.IsAllowedToHidePlayers())
			{
				if (is_guest)
				{
					ASSERT_MESSAGE( PlayerManager.GetLocalPlayers().size() > 1, "A guest account should never be the last player in the lobby" );
					user->SetHidden(true);
					player->SetQuit();
				}
				else
				{
					// Hide ourselves and all accounts that we're sponsoring
					for (int i = 0; i < XUSER_MAX_COUNT; i++)
					{
						if (SignIn.IsSignedIn(i))
						{
							UserData *u = UserManager.GetUser(i);
							if (u->GetSponsorUserIndex() == userIndex)
							{
								u->SetHidden( true );
								Player *sponsored_player = PlayerManager.FindPlayerByControllerIndex(i);
								if (sponsored_player != NULL)
								{
									sponsored_player->SetQuit();
								}
							}
						}
					}
				}
			}
		}
	}
	else // this controller has not player in the game
	{
		GameLobby& lobby = GameLobby::Get();

		bool game_is_full = true;
		LobbySlot* availableSlot = lobby.FindSlot(PlayerClassification::Local);
		if (availableSlot!=NULL)
		{
			// If there's an available slot, assume game is not full.
			// This could change a little later if we're a guest
			game_is_full = false;

			if (user->IsGuest())
			{
				int sponsor_index = user->GetSponsorUserIndex();
				Player *sponsor = PlayerManager.FindPlayerByControllerIndex(sponsor_index);
				if (sponsor == NULL)
				{
					int num_empty = lobby.GetNumEmptySlots(PlayerClassification::Local);
					game_is_full = (num_empty < 2);	// need enough room for guest and sponsor

					if (!game_is_full)
					{
						// Unhide player's sponsor and add them to game.
						UserData *sponsor_user = UserManager.GetUser(sponsor_index);
						sponsor_user->SetHidden( false );
						GameLobby::Get().AddLocalPlayer(NULL, sponsor_index);
					}
				}
			}

			if (!game_is_full)
			{
				user->SetHidden(false); // unhide player so it can enter lobby

				if (user->IsSignedIn())
				{
					GameLobby::Get().AddLocalPlayer(NULL, userIndex);
				}
				else
				{
					handled = HandleShowSignInUI(userIndex);
				}
			}
		}

		if (game_is_full)	// no empty slots or not enough empty slots
		{
			DisplayAlertDialog( userIndex, mLobbyTabScene, AlertDialogStyle::OK, IDS_ERROR_UNABLE_TO_JOIN_GAME_NO_AVAILABLE_SLOTS);
		}
	}

	return handled;
}

#if 0 // not anymore
		else
		{
		}
#endif

//-----------------------------------------------------------------------------

extern bool ShowFriends( BYTE controller_index );

bool XuiLobbyTabScene::HandleFriendsListButton(BYTE controllerIndex)
{
	HXUIOBJ currentTabScene;
	TabScene currentTab= (TabScene)XuiTabSceneGetCurrentTab(mLobbyTabScene, &currentTabScene);
	// Disable y-button (don't show friends list) if we're in match transition screen.
	if (currentTab != OfficialMatchTransitionToGame)
	{
		ShowFriends( controllerIndex );
	}
	return true;
}

//-----------------------------------------------------------------------------

bool XuiLobbyTabScene::HandleBackButton(
	BYTE controllerIndex)
{
	HXUIOBJ currentTabScene;
	TabScene currentTab= (TabScene)XuiTabSceneGetCurrentTab(mLobbyTabScene, &currentTabScene);
	Player *player= PlayerManager.FindPlayerByControllerIndex(controllerIndex);

	// Back button is disabled if we're in transition screen
	//if( (currentTab != OfficialMatchTransitionToGame) && (player != NULL) )
	if ( player != NULL )
	{
		PlayerId pid= player->GetPlayerId();
		HXUIOBJ forwardScene= Xui.SceneCreate("QuitDialog.xur", pid);
		HXUIOBJ parentScene= Xui.GetTopParentScene(mLobbyTabScene, true);
		HRESULT hr= XuiSceneNavigateForward(parentScene, true, forwardScene, controllerIndex);
		
		if (SUCCEEDED(hr))
		{
			// success
		}
		else
		{
			Audio.Instance.PlayCue(AudioCue::InvalidClick);
			WARNING("failed to navigate to confirmation UI for leaving lobby!");
		}
	}
	
	return true;
}

//-----------------------------------------------------------------------------

bool XuiLobbyTabScene::HandlePreviousTeamButton(
	BYTE controllerIndex)
{
	return HandleTeamChange(controllerIndex, -1);
}

bool XuiLobbyTabScene::HandleNextTeamButton(
	BYTE controllerIndex)
{
	return HandleTeamChange(controllerIndex, +1);
}

//-----------------------------------------------------------------------------

bool XuiLobbyTabScene::HandleChangeSettingsButton(
	BYTE controllerIndex)
{
	bool handled = false;

	// If we're in the restricted trial, don't allow changing of settings
	if (LicenseManager.IsInRestrictedTrial())
	{
		LicenseManager.DisplayFeatureProhibitedInTrialVersionUI( controllerIndex );
		handled= true; // button press was handled
	}

	// If we're not in the trial, the button press is content driven
	return handled;
}

//-----------------------------------------------------------------------------

bool XuiLobbyTabScene::HandleSwitchLobbyButton(
	BYTE controllerIndex)
{
	// handled in content now
	bool handled= false;
	/*
	bool handled= true;
	
	// Only allow us to swtich over to Official Match if we're hosting a Live game
	NetSession *session= Network.GetSession();
	if (session->IsServer() && session->IsLive() && (Matchmaking.IsStarted()==false))
	{
		// TODO: Let leader select the match type when choosing Offical Match
		bool ranked_match = false;
		Matchmaking.Start(controllerIndex, MatchType::Any, ranked_match);
	}
	else
	{
		Audio.Instance.PlayCue(AudioCue::InvalidClick);
	}*/
	
	return handled;
}

//-----------------------------------------------------------------------------

bool XuiLobbyTabScene::HandleChooseMapButton(
	BYTE controllerIndex)
{
	bool handled= false;

	// If we're in the restricted trial, don't allow selecting map
	if (LicenseManager.IsInRestrictedTrial())
	{
		LicenseManager.DisplayFeatureProhibitedInTrialVersionUI( controllerIndex );
		handled= true;
	}
	else
	{
		Player *player= PlayerManager.FindPlayerByControllerIndex(controllerIndex);
		
		if (player!=NULL)
		{
			HXUIOBJ parentScreen= Xui.GetTopParentScene(mLobbyTabScene, true);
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
	
	return handled;
}

//-----------------------------------------------------------------------------

bool XuiLobbyTabScene::HandleStartGameButton(
	BYTE controllerIndex)
{
	GameLobby &lobby= GameLobby::Get();
	GameStartStatus startStatus;
	
	if (lobby.StartGame(startStatus))
	{
		// success - switch to "game-starting" UI
		UpdateCurrentTabScene();
	}
	else
	{
		DWORD msg = IDS_ERROR_FAILED_TO_START_GAME;
		if (startStatus == GameStartStatus::StartStatusErrorInvalidTeams)
		{
			// Note: this is a re-using of an existing string to avoid creating a new string!
			msg = IDS_GAME_START_STATUS_ERROR_INVALID_TEAMS;
		}
		DisplayAlertDialog(controllerIndex, mLobbyTabScene, AlertDialogStyle::OK, msg);
	}
	
	return true;
}

//-----------------------------------------------------------------------------

bool XuiLobbyTabScene::HandleShowSignInUI(
	BYTE controllerIndex)
{
	DWORD dwFlags= 0;//Network.GetSession()->IsLive() ? XSSUI_FLAGS_SHOWONLYONLINEENABLED : 0;
	DWORD result;
	
	result= XShowSigninUI(XUSER_MAX_COUNT, dwFlags);
	if (!SUCCEEDED(result))
	{
		Audio.Instance.PlayCue(AudioCue::InvalidClick);
		WARNING("###warning: failed to show sign-in UI!");
	}
	
	return true;
}

//-----------------------------------------------------------------------------
// private code
//-----------------------------------------------------------------------------

static bool UserIsGuest(
	BYTE controllerIndex)
{
	UserData* user= UserManager.GetUser(controllerIndex);
	bool guest= (user!=NULL) ? user->IsGuest() : false;
	
	return guest;
}

static void UpdatePartyLeaderCalloutText(
	XuiStateObject &textElement)
{
	WCHAR buffer[kMaximumInterfaceTextSize];
	
	InterfaceStringBuildFromId(buffer, countof(buffer), IDS_PARTY_LEADER_NAME);
	textElement.SetText(buffer);
	
	return;
}

static void UpdateMatchTypeText(
	XuiStateObject &textElement)
{
	WCHAR buffer[kMaximumInterfaceTextSize];
	
	InterfaceStringBuildFromId(buffer, countof(buffer), IDS_MATCH_TYPE);
	textElement.SetText(buffer);
	
	return;
}

static void UpdateStatusText(
	XuiStateObject &textElement)
{
	WCHAR buffer[kMaximumInterfaceTextSize];
	
	InterfaceStringBuildFromId(buffer, countof(buffer), IDS_GAME_START_STATUS);
	textElement.SetText(buffer);
	
	return;
}

/*###stefan $NOTE don't update any more 
static void UpdateChangeTeamCalloutText(
	XuiStateObject &textElement)
{
	bool visible= false;
	
	// if we can change the team for the currently selected lobby player,
	// show the element; otherwise, hide it
	for (BYTE controllerIndex= 0; controllerIndex<XUSER_MAX_COUNT && !visible; controllerIndex++)
	{
		Player *localPlayer= PlayerManager.FindPlayerByControllerIndex(controllerIndex);
		
		if (localPlayer!=NULL)
		{
			if (ChangeTeamsAllowedForController(controllerIndex))
			{
				visible= true;
			}
		}
	}
	
	textElement.SetVisible(visible);
	
	return;
}*/

static void UpdateStartingResourcesText(
	XuiStateObject &textElement)
{
	WCHAR buffer[kMaximumInterfaceTextSize];
	
	InterfaceStringBuildFromId(buffer, countof(buffer), IDS_STARTING_RESOURCES);
	textElement.SetText(buffer);
	
	return;
}

static void UpdateWinConditionsText(
	XuiStateObject &textElement)
{
	WCHAR buffer[kMaximumInterfaceTextSize];
	
	InterfaceStringBuildFromId(buffer, countof(buffer), IDS_WIN_CONDITIONS);
	textElement.SetText(buffer);
	
	return;
}

static void UpdateMapSizeText(
	XuiStateObject &textElement)
{
	WCHAR buffer[kMaximumInterfaceTextSize];
	
	InterfaceStringBuildFromId(buffer, countof(buffer), IDS_MAP_SIZE);
	textElement.SetText(buffer);
	
	return;
}

static void UpdateMapNameText(
	XuiStateObject &textElement)
{
	WCHAR buffer[kMaximumInterfaceTextSize];
	
	InterfaceStringBuildFromId(buffer, countof(buffer), IDS_MAP_NAME);
	textElement.SetText(buffer);
	
	return;
}

static void UpdatePlaylistNameText(
	XuiStateObject &textElement)
{
	WCHAR buffer[kMaximumInterfaceTextSize];
	
	InterfaceStringBuildFromId(buffer, countof(buffer), IDS_PLAYLIST_NAME);
	textElement.SetText(buffer);
	
	return;
}

static void UpdateVotingStatusText(
	XuiStateObject &textElement)
{
	//###stefan $TODO implement me
	return;
}

static void UpdateCountdownTimerText(
	XuiStateObject &textElement)
{
	bool visible= (Matchmaking.IsStarted() && Matchmaking.GetStatus()==MatchmakingStatus::HostCountdown);
	
	if (visible)
	{
		WCHAR buffer[kMaximumInterfaceTextSize];
		
		InterfaceStringBuildFromId(buffer, countof(buffer), IDS_GAME_COUNTDOWN_TIMER);
		textElement.SetText(buffer);
	}
	
	textElement.SetVisible(visible);
	
	return;
}

static void UpdateWaitingSpinnerImage(
	XuiStateObject &imageElement)
{
	bool visible= (Matchmaking.IsStarted() && Matchmaking.GetStatus()!=MatchmakingStatus::HostCountdown);
	
	imageElement.SetVisible(visible);
	
	return;
}

#include "World\MapManager.h"

static void UpdateMapId()
{
	if (MapManager.Find( Game.Settings.Map ) == NULL)
	{
		//WARNING("Only the lobby should change the map!");
		//Game.Settings.ChangeMap( MapManager.GetDefaultMap() );
	}
}

static void UpdateMiniMapImage(
	XuiStateObject &imageElement)
{
	UpdateMapId();

	XuiMiniMapImage *image= XuiMiniMapImage::FromObject(imageElement);
	
	if (image!=NULL)
	{
		MapId currentMapId = World.Map.GetMapId();
		image->SetMapId( currentMapId );
	}
	
	return;
}

static void UpdateCALogoImage(
	XuiStateObject &imageElement)
{
	UpdateMapId();

	// show for CA-authored maps, hide otherwise
	bool visible= false;
	const MapInfo *mapInfo= MapManager.Find(Game.Settings.Map);
	
	if (mapInfo!=NULL)
	{
		switch (mapInfo->GetSource())
		{
			case MapSource::Original:
			case MapSource::Download:
				visible= true;
				break;
		}
	}
	
	imageElement.SetVisible(visible);
	
	return;
}

/* ###stefan $NOTE unused now
static bool ChangeTeamsAllowedForController(
	BYTE controllerIndex)
{
	bool canChangeTeam= false;
	GameLobby &lobby= GameLobby::Get();
	PlayerId selectedPlayerId= lobby.GetSelectedPlayer();
	Player *selectedPlayer= PlayerManager.FindPlayer(selectedPlayerId);
	
	if (selectedPlayer!=NULL)
	{
		Player *controllerPlayer= PlayerManager.FindPlayerByControllerIndex(controllerIndex);
		bool isHost= lobby.LocalPlayerIsHost(controllerIndex);
		
		// AI player team can only be changed by the host
		if (selectedPlayer->IsAi() && isHost)
		{
			canChangeTeam= true;
		}
		// otherwise, you can only change your own player's team
		else if (controllerPlayer==selectedPlayer)
		{
			ASSERT(controllerPlayer->IsHuman());
			ASSERT(controllerPlayer->IsLocal());
			canChangeTeam= true;
		}
	}
	
	return canChangeTeam;
}*/

static bool HandleTeamChange(
	BYTE controllerIndex,
	long direction)
{
	const bool forward= (direction>=0);
	bool handled= false;
	
	// Don't allow changing teams if we're not connected to a server
	bool can_change_teams = true;
	if (!Network.IsServer())
	{
		can_change_teams = Network.GetSession()->IsJoined();
	}

	if (can_change_teams)
	{
		// change team for yourself only & always
		Player *player= PlayerManager.FindPlayerByControllerIndex(controllerIndex);
		
		if (player!=NULL)
		{
			Router.RequestTeamChange(player->GetPlayerId(), forward);
			Audio.Instance.PlayCue( AudioCue::TeamChange );
			handled= true;
		}
	}
	
	return handled;
}
