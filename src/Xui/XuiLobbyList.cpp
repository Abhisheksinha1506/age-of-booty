#include "stdafx.h"
#include "Xui\XuiLobbyList.h"
#include "Xui\XuiPlayerDetailsScreen.h"
#include "Xui\XuiNotSignedIn.h"
#include "Game.h"
#include "Player\PlayerManager.h"
#include "Player\PlayerController.h"
#include "Player\AICharacter.h"
#include "Player\Team.h"
#include "Network\NetConnection.h"
#include "Network\SignIn.h"
#include "Network\Packets.h" //JoinRequestPacket
#include "Network\NetSession.h"
#include "Live\Voice.h"
#include "Live\Matchmaking.h"

/* ---------- constants */

static const WCHAR *kLobbyPlayerListName= L"PlayerList";
static const WCHAR *NEUTRAL_TEAM_ROSTER_IMAGE = L"TeamUnassigned.png";

/* ---------- LobbyList */

LobbyList::LobbyList(
	void) :
		CXuiListImpl(),
		mDisplayedItemCount(0)
{
	return;
}

LobbyList::~LobbyList(
	void)
{
	return;
}

PlayerId LobbyList::GetSelectedPlayer(
	void)
{
	GameLobby &lobby= GameLobby::Get();
	PlayerId id= lobby.GetSelectedPlayer();
	
	return id;
}

// static
void LobbyList::UpdatePlayerListCursor(
	long oldItemIndex,
	long selectedItemIndex,
	HXUIOBJ hRootObj)
{
	if (oldItemIndex!=selectedItemIndex &&
		0<=selectedItemIndex && selectedItemIndex<GameLobby::kMaximumGamePlayerCount)
	{
		if (hRootObj==NULL)
		{
			// start at the very top
			hRootObj= Xui.GetCanvas();
		}
		
		// recursively look for all Xui elements which appear to be a PlayerList, and notify them of a selection change
		HXUIOBJ child= NULL;
		HRESULT hr= XuiElementGetFirstChild(hRootObj, &child);
		
		while (child!=NULL && SUCCEEDED(hr))
		{
			LPCWSTR objectNamePtr;
			
			hr= XuiElementGetId(child, &objectNamePtr);
			if (SUCCEEDED(hr))
			{
				String<64> lobbyListName(kLobbyPlayerListName);
				String<64> objectName(objectNamePtr);
				
				if (lobbyListName==objectName)
				{
					// this is a lobby list element
					HXUIOBJ hLobbyListObject= child;
					XUIMessage xuiMsg;
					XUINotify xuiNotify;
					XUINotifySelChanged xuiNotifySel;

					XuiNotifySelChanged(&xuiMsg, &xuiNotify, &xuiNotifySel, hLobbyListObject, selectedItemIndex, oldItemIndex);
					// send the XN_SELCHANGED notification within a XM_NOTIFY message
					XuiSendMessage(hLobbyListObject, &xuiMsg);
				}
			}
			
			// Recursively look at all objects under the passed in hRootObj
			UpdatePlayerListCursor(oldItemIndex, selectedItemIndex, child);
			hr= XuiElementGetNext(child, &child);
		}
	}
	
	return;
}

HRESULT LobbyList::OnInit(
	XUIMessageInit *pInitData,
	BOOL &bHandled)
{
	HRESULT hr;
	
	mDisplayedItemCount= GetDesiredItemCount();
	hr= InsertItems(0, mDisplayedItemCount);
	ASSERT(SUCCEEDED(hr));
	
	GameLobby::Get().SetSelectedIndex(0);
	
	Xui.UpdateSource.Request(UpdateFunctor());
	
	return hr;
}

HRESULT LobbyList::OnDestroy(
	void)
{
	Xui.UpdateSource.Cancel(UpdateFunctor());
	GameLobby::Get().SetSelectedIndex(-1);
	mDisplayedItemCount= 0;
	
	return S_OK;
}

HRESULT LobbyList::OnNotifyPressEx(
	HXUIOBJ hObj,
	XUINotifyPress *msg,
	BOOL &bHandled)
{
	GameLobby &lobby= GameLobby::Get();
	long selectedIndex= GetCurSel();
	LobbySlot *selectedSlot= lobby.FindSlot(selectedIndex);
	
	if (SignIn.IsSignedIn(msg->UserIndex))
	{
		Player *controllerPlayer= PlayerManager.FindPlayerByControllerIndex(msg->UserIndex);
		
		if (controllerPlayer!=NULL)
		{
			if (selectedSlot!=NULL)
			{
				switch( Game.GetStatus() )
				{
				case GameClass::Lobby:
					{
						bool canViewSlotDetails = false;
						if (Matchmaking.IsStarted())
						{
							PlayerId pid = selectedSlot->GetPlayer();
							if (pid != PlayerId::Invalid)
							{
								canViewSlotDetails = Game.CanSeePlayerDetails( pid );
							}
							else // no AI characters in matchmaking
							{
								canViewSlotDetails = false;
							}
						}
						else // Local or Private matches
						{
							if (Network.IsServer())
							{
								// server can view all slots and add AI characters
								canViewSlotDetails = true;
							}
							else // clients can view (human) occupied slots
							{
								PlayerId pid = selectedSlot->GetPlayer();
								Player* player = PlayerManager.FindPlayer(pid);
								if( player )
								{
									// PCI don't let clients view AI details
									// or the panel will have to be made server/client safe
									canViewSlotDetails = player->IsHuman();
								}
							}
						}
						if (canViewSlotDetails)
						{
							PlayerId pid = selectedSlot->GetPlayer();
							Player* play = PlayerManager.FindPlayer( pid );
							if (play != NULL && play->IsGuest())
							{
								canViewSlotDetails = false;
							}
						}
						if (canViewSlotDetails)
						{
							Player *ownerPlayer= PlayerManager.FindPlayerByControllerIndex(msg->UserIndex);
							PlayerId ownerPid= (ownerPlayer!=NULL) ? ownerPlayer->GetPlayerId() : PlayerId::Invalid;

							HXUIOBJ playerDetails = NULL;
							PlayerId pid = selectedSlot->GetPlayer();
							Player* player = PlayerManager.FindPlayer(pid);
							if( player && player->IsHuman() )
							{
								playerDetails = Xui.SceneCreate("PlayerDetailsScreen.xur", ownerPid);
							}
							else
							{
								playerDetails = Xui.SceneCreate("SelectComputerPlayer.xur", ownerPid);
							}

							HXUIOBJ currentScene= Xui.GetTopParentScene(hObj, true);
							ASSERT(currentScene!=NULL);
							if (playerDetails!=NULL)
							{
								bool stayVisible = true;
								HRESULT hr= XuiSceneNavigateForward(currentScene, stayVisible, playerDetails, msg->UserIndex);
								if (!SUCCEEDED(hr))
								{
									ERROR("failed to navigate to Player Details screen (hr= 0x%08lX)", hr);
								}
							}

							bHandled= TRUE;
						}
						else
						{
							// client cannot view details
							Audio.Instance.PlayCue(AudioCue::InvalidClick);
						}
						break;
					}
				case GameClass::Playing:
					{
						if(!selectedSlot->IsEmpty() )
						{
							PlayerId pid = selectedSlot->GetPlayer();
							Player *player = PlayerManager.FindPlayer(pid);
							if( player->IsHuman() )
							{
								XShowGamerCardUI(msg->UserIndex, player->GetXuid());
								bHandled= TRUE;
							}
						}
						break;
					}
				}
				
			}
		}
	}
	else
	{
		// they are not signed in; show the sign-in ui
		//###stefan $OBSOLETE sign-in code in GameLobby handles this now
		//XuiDialogCallback callbackFunction= Functor1<LobbyList, XuiDialogReturnStruct&>(this, &LobbyList::HandleDialog);
		XuiDialogInputStruct dialogInput; //= { callbackFunction };
		HXUIOBJ parentScene= Xui.GetTopParentScene(hObj, true);
		
		Xui.DisplayDialog(kSignInDialogResourceName, PlayerId::Invalid, &dialogInput, parentScene, msg->UserIndex);
		bHandled= TRUE;
	}
	
	return S_OK;
}

HRESULT LobbyList::OnGetSourceDataImage(
	XUIMessageGetSourceImage *pGetSourceImageData,
	BOOL &bHandled)
{
	GameLobby &lobby= GameLobby::Get();
	LobbySlot *slot= lobby.FindSlot(pGetSourceImageData->iItem);
	PlayerId pid= (slot!=NULL) ? slot->GetPlayer() : PlayerId::Invalid;
	Player *player= PlayerManager.FindPlayer(pid);
	
	if (player!=NULL)
	{
		switch (pGetSourceImageData->iData)
		{
			case LobbyList::ImageDataAssociation::TeamLogo:
			{
				const WCHAR *picturePath= NULL;
				TeamId team = TeamId::Neutral;

				if (player->IsFullLobbyMember())
				{
					team = player->GetTeam();

					// Check if our local lobby owner is a full member.  If they're
					// not, don't show images for remote players
					Player *lobby_owner = PlayerManager.FindPlayer( Game.GetLobbyOwner() );
					if ((lobby_owner != NULL) &&
						(lobby_owner->IsFullLobbyMember() == false)
						)
					{
						team = TeamId::Neutral;
					}
				}

				if (0<=team.Id && team.Id<GameLobby::kMaximumGamePlayerCount)
				{
					Team::TeamInfo *teamInfo= Team::GetTeamInfo(team);
					
					picturePath= teamInfo->m_rosterImage.c_str();
				}
				else if (team == TeamId::Neutral)
				{
					picturePath= NEUTRAL_TEAM_ROSTER_IMAGE;
				}
				else
				{
					ERROR("Need to support all teams for roster team pictures.\n");
				}
				
				pGetSourceImageData->szPath= picturePath;
				bHandled= TRUE;
				break;
			}
			case LobbyList::ImageDataAssociation::VoiceStatus:
			{
				const WCHAR *picturePath= NULL;
				
				if (Game.CanSeePlayerDetails( player->GetPlayerId() ))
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
				
				pGetSourceImageData->szPath= picturePath;
				bHandled= TRUE;				
				break;
			}
			case LobbyList::ImageDataAssociation::PartyLeader:
			{
				NetSession *session= Network.GetSession();
				const bool networkedLeader= (session!=NULL && (session->IsSysLink() || session->IsLive()) && lobby.PlayerIsHost(pid));
				const WCHAR *picturePath= ((Matchmaking.IsStarted() == false) && networkedLeader) ? PARTY_LEADER_IMG : NULL;
				
				pGetSourceImageData->szPath= picturePath;
				bHandled= TRUE;				
				break;
			}
		}
	}
    
    return S_OK;
}

HRESULT LobbyList::OnGetSourceDataText(
	XUIMessageGetSourceText *pGetSourceTextData,
	BOOL &bHandled)
{
    switch (pGetSourceTextData->iData)
	{
		case LobbyList::TextDataAssociation::PlayerName:
		{
			GameLobby &lobby= GameLobby::Get();
			LobbySlot *slot= lobby.FindSlot(pGetSourceTextData->iItem);
			const WCHAR *text= (slot!=NULL) ? slot->FormatText() : L"";
	        
			pGetSourceTextData->szText= text;
			bHandled= TRUE;
			break;
		}
    }
    
    return S_OK;
}

HRESULT LobbyList::OnGetItemCountAll(
	XUIMessageGetItemCount *pGetItemCountData,
	BOOL &bHandled)
{
	pGetItemCountData->cItems= mDisplayedItemCount;
	bHandled= TRUE;
    
    return S_OK;
}

HRESULT LobbyList::OnSelectChanged(
	HXUIOBJ hObj,
	XUINotifySelChanged* pData,
	BOOL &bHandled)
{
	GameLobby &lobby= GameLobby::Get();
	
	// update the LobbyList
	lobby.SetSelectedIndex(pData->iItem);
	// and make sure we are in sync, too (it might be the LobbyList updating us due to a sort operation)
	{
		long currentSelectedItem= GetCurSel();
		
		if (pData->iItem!=currentSelectedItem)
		{
			HRESULT hr= SetCurSel(pData->iItem);
			
			if (!SUCCEEDED(hr))
			{
				ERROR("failed to update lobby player list to desired item #%ld", pData->iItem);
			}
		}
	}
	
	return S_OK;
}

void LobbyList::OnUpdate(
	void)
{
	const long desiredItemCount= GetDesiredItemCount();
	const long actualItemCount= mDisplayedItemCount;
	
	if (actualItemCount!=desiredItemCount)
	{
		const long selectedItem= GameLobby::Get().GetSelectedIndex();
		HRESULT hr;
		
		// must update cached item count so that OnGetItemCountAll() returns the desired item count
		mDisplayedItemCount= desiredItemCount;
		
		if (actualItemCount<desiredItemCount)
		{
			// need to add some items
			hr= InsertItems(actualItemCount, (desiredItemCount-actualItemCount));
			ASSERT(SUCCEEDED(hr));
		}
		else if (actualItemCount>desiredItemCount)
		{
			// need to remove some items
			hr= DeleteItems(desiredItemCount, (actualItemCount-desiredItemCount));
			ASSERT(SUCCEEDED(hr));
		}
		
		hr= SetCurSel(selectedItem);
		ASSERT(SUCCEEDED(hr));
	}
	
	return;
}

long LobbyList::GetDesiredItemCount(
	void)
{
	const long activePlayerCount= PlayerManager.NumPlayers();
	const long maximumPlayerCount= GameLobby::kMaximumGamePlayerCount;
	long playlistMaximumPlayerCount= maximumPlayerCount;
	if (Matchmaking.IsStarted())
	{
		MatchType match_type = Matchmaking.GetRequestedMatchType();

		switch (match_type)
		{
			case MatchType::None:
				ERROR( "When is MatchType::None the requested match type?" );
			case MatchType::Any:
			{
				XSESSION_LOCAL_DETAILS *details = Network.GetSession()->GetDetails();
				if (details != NULL)
				{
					// When in quickmatch, try to use session details
					playlistMaximumPlayerCount = details->dwMaxPublicSlots;
				}
				else
				{
					// If details are NULL, use current player count
					playlistMaximumPlayerCount = activePlayerCount;
				}
				break;
			}

			default:
				playlistMaximumPlayerCount = Matchmaking.GetNumPlayersForMatchType(match_type);
				break;
		}
	}

	long count;
	switch (Game.GetStatus())
	{
		case GameClass::Playing:
		{
			count= activePlayerCount;
			break;
		}
		case GameClass::Lobby:
		case GameClass::Starting:
		case GameClass::PostGame:
		default:
		{
			count= Matchmaking.IsStarted() ? Math::Max(playlistMaximumPlayerCount, activePlayerCount) : maximumPlayerCount;
			break;
		}
	}
	
	return count;
}
