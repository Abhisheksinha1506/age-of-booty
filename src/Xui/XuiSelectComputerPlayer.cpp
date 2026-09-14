#include "stdafx.h"
#include "XuiSelectComputerPlayer.h"
#include "Facets\AIFacet.h"

const int InvalidButtonIndex = -1;

static const WCHAR* NoName = NULL; // StringTable::Lookup(IDS_PLAYER_NAME_NONE);

//-----------------------------------------------------------------------------

XuiSelectComputerPlayer::XuiSelectComputerPlayer()
{
}

XuiSelectComputerPlayer::~XuiSelectComputerPlayer()
{
}

//-----------------------------------------------------------------------------

HRESULT XuiSelectComputerPlayer::OnInit(XUIMessageInit *pInitData, BOOL& bHandled)
{
	NoName = StringTable::Lookup(IDS_PLAYER_NAME_NONE);

	XuiClass::ItemRef itemList[] =
	{
		{&CharacterName, "AIPlayerNameText"},
		{&CharacterDescription, "AIStrategyText"},
		{&TeamPanel, "TeamPanel"},
		{&CharacterImage, "AICharacterImage"},
		{&CharacterFlagImage, "AITeamLogoImage"},
		{&CharacterTeamName, "Faction_Name"},
		{&FaceButton[0], "AI_Off"},
		{&FaceButton[1], "AI_1_Headshot"},
		{&FaceButton[2], "AI_2_Headshot"},
		{&FaceButton[3], "AI_3_Headshot"},
		{&FaceButton[4], "AI_4_Headshot"},
		{&FaceButton[5], "AI_5_Headshot"},
		{&FaceButton[6], "AI_6_Headshot"},
		{&FaceButton[7], "AI_7_Headshot"},
		{&m_backButton, "XuiBackButton1"},
		{&m_LeftShoulder, "LeftShoulder"},
		{&m_RightShoulder, "RightShoulder"}
	};
	Xui.FindChildren(m_hObj, itemList, countof(itemList));

	// Build list of characters usable in multiplayer.
	std::vector<AICharacter*> charList;
	AICharacterManager::GetMultiplayerCharacters( charList );
	for (unsigned i=0; i<countof(m_characterList); ++i)
	{
		unsigned index = i-1;
		if (i == 0 || index >= charList.size())
		{
			m_characterList[i] = InvalidCharacterId; // Off
		}
		else
		{
			AICharacter* ch = charList[index];
			m_characterList[i] = ch->GetId();
		}
	}

	// Initialize player info
	GameLobby& lobby = GameLobby::Get();
	int slotIndex = lobby.GetSelectedIndex();
	LobbySlot *slot = lobby.FindSlot( slotIndex );
	bool off = false;
	if (slot->IsEmpty())
	{
		// Reserve slot with NoName player
		int characterId = m_characterList[1];
		Player* player = slot->NewPlayerAI( characterId );
		if (player!=NULL)
		{
			off = true;
			player->SetGamerTag( NoName );
			// tell clients about new player
			Router.InitPlayer(player);
		}
	}
	PlayerId pid = (slot!=NULL) ? slot->GetPlayer() : PlayerId::Invalid;
	SetPlayer( pid, off );

	// Select current character button.
	PlayerId userPlayer = Xui.GetCreator();
	Player* player = PlayerManager.FindPlayer( userPlayer );
	if (player == NULL)
	{
		ERROR("Invalid user.");
		XuiDestroyObject( m_hObj );
		return S_OK;
	}
	BYTE userIndex = player->GetControllerIndex();
	int buttonIndex = CharacterToButton( m_characterId );
	HRESULT hr = XuiElementSetUserFocus( FaceButton[ buttonIndex ], userIndex );
	ASSERT(hr == S_OK);

	return S_OK;
}

HRESULT XuiSelectComputerPlayer::OnDestroy()
{
	return S_OK;
}

//-----------------------------------------------------------------------------

const AICharacter* GetComputerPlayer( Player* player )
{
	if (player != NULL)
	{
		AIFacet* facet = player->GetShip()->GetFacet<AIFacet>();
		if (facet != NULL)
		{
			return facet->GetCharacter();
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

void XuiSelectComputerPlayer::SetCharacter( CharacterId id )
{
	const AICharacter* ai = (id != InvalidCharacterId) ? AICharacterManager::GetCharacter( id ) : NULL;
	if (ai != NULL)
	{
		m_characterId = id;
		CharacterName.SetText( ai->GetDisplayName() );
		CharacterDescription.SetText( ai->GetDescription() );
		CharacterImage.SetImage( ai->GetImageFile() );
		TeamPanel.SetVisible( true );
	}
	else
	{
		m_characterId = InvalidCharacterId;
		const WCHAR* none = StringTable::Lookup(IDS_PLAYER_NAME_NONE);
		CharacterName.SetText( none );
		CharacterDescription.SetText( L"" );
		CharacterImage.SetImage( L"AI_Off_Portrait.png" );
		TeamPanel.SetVisible( false );
	}
}

//-----------------------------------------------------------------------------

void XuiSelectComputerPlayer::SetTeam( TeamId teamId )
{
	m_teamId = teamId;

	Team::TeamInfo* info = Team::GetTeamInfo( teamId );
	if (info != NULL)
	{
		CharacterFlagImage.SetImage( info->m_xuiFlagName.c_str() );
		CharacterTeamName.SetText( info->m_name.c_str() );
	}
	else
	{
		CharacterFlagImage.SetImage( L"" );
		CharacterTeamName.SetText( L"" );
	}
}

//-----------------------------------------------------------------------------

void XuiSelectComputerPlayer::SetPlayer( PlayerId pid, bool off )
{
	m_viewPlayer = pid;

	CharacterId profileId = InvalidCharacterId;

	// Default to first team.
	TeamId teamId = TeamId::FromInt(0);

	Player* player = PlayerManager.FindPlayer( pid );
	if (player != NULL)
	{
		if (!off) // ignore current character?
		{
			const AICharacter* ai = GetComputerPlayer( player );
			if (ai)
			{
				profileId = ai->GetId();
			}
		}
		teamId = player->GetTeam();
	}

	SetTeam( teamId );
	SetCharacter( profileId );
}

//-----------------------------------------------------------------------------

void XuiSelectComputerPlayer::SaveCharacter()
{
	GameLobby& lobby = GameLobby::Get();
	int slotIndex = lobby.GetSelectedIndex();
	LobbySlot *slot = lobby.FindSlot( slotIndex );
	if (slot!=NULL)
	{
		if (slot->IsEmpty())
		{
			if (m_characterId != InvalidCharacterId)
			{
				// assign a new AI character automatically
				Player* player = PlayerManager.NewPlayerAI( m_characterId, m_teamId );
				if (player!=NULL)
				{
					// tell clients about new player
					Router.InitPlayer(player);
				}
			}
		}
		else
		{
			PlayerId pid = slot->GetPlayer();
			Player* player = PlayerManager.FindPlayer( pid );
			if (player != NULL && player->IsAi() )
			{
				if (m_characterId != InvalidCharacterId)
				{
					// Update player information
					player->SetAICharacter( m_characterId, true );
					slot->FormatText(); // update slot with new character name
					Router.UpdatePlayer(player);
					if (m_teamId != player->GetTeam())
					{
						Router.RequestTeamChange(pid, m_teamId);
					}
					// re-sort after name/team change
					lobby.MakeDirty();
				}
				else // destroy player
				{
					Router.LeaveGame( pid );
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

void XuiSelectComputerPlayer::UpdateSlot()
{
	GameLobby& lobby = GameLobby::Get();
	int slotIndex = lobby.GetSelectedIndex();
	LobbySlot *slot = lobby.FindSlot( slotIndex );
	if (slot!=NULL)
	{
		if (!slot->IsEmpty())
		{
			PlayerId pid = slot->GetPlayer();
			Player* player = PlayerManager.FindPlayer( pid );
			if (player != NULL && player->IsAi() )
			{
				if (m_characterId != InvalidCharacterId)
				{
					// Update player information
					player->SetAICharacter( m_characterId, true );
					slot->FormatText(); // update slot with new character name
				}
				else // Off but reserved
				{
					player->SetGamerTag( NoName );
				}
				Router.UpdatePlayer(player);
				if (m_teamId != player->GetTeam())
				{
					Router.RequestTeamChange(pid, m_teamId);
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

#include "Live\Matchmaking.h"

// TODO: synchronize with TeamChange in Network.cpp?
TeamId NextTeam( TeamId teamId, bool forward )
{
	int delta = forward ? +1 : -1;
	for (int i = 1; i < TeamId::MaxNumTeams; i++)
	{
		int value = (teamId.Id + (i * delta) + TeamId::MaxNumTeams) % TeamId::MaxNumTeams;
		TeamId new_team = TeamId::FromInt(value);
		bool full = Matchmaking.IsStarted() && Matchmaking.IsTeamFull(new_team);
		if ((new_team != TeamId::Neutral) && !full)
		{
			return new_team;
		}
	}
	return teamId;
}

//-----------------------------------------------------------------------------

int XuiSelectComputerPlayer::WhichButton( HXUIOBJ obj )
{
	for (unsigned i=0; i<countof(FaceButton); ++i)
	{
		if( obj == FaceButton[i] )
		{
			return i;
		}
	}
	return InvalidButtonIndex;
}

HRESULT XuiSelectComputerPlayer::OnNotifyPress(HXUIOBJ hSource, BOOL& bHandled)
{
	bHandled = false;

	int buttonIndex = WhichButton( hSource );
	if (buttonIndex != InvalidButtonIndex)
	{
		CharacterId profileId = ButtonToCharacter( buttonIndex );
		SetCharacter( profileId );
		UpdateSlot();

	/*
		// Save and Close this panel.
		SaveCharacter();
		NavigateBack();
	*/
		bHandled = true;
	}

	//XXX 
	//Added code here to handle button presses that on 360 are handled
	//in the OnKeyDown() method
	if ( hSource == m_backButton )
	{
		SaveCharacter();
		NavigateBack();
		bHandled = true;
	}
	else if ( hSource == m_LeftShoulder )
	{
		SetTeam( NextTeam( m_teamId, false ) );
		UpdateSlot();
		bHandled = true;
	}
	else if ( hSource == m_RightShoulder )
	{
		SetTeam( NextTeam( m_teamId, true ) );
		UpdateSlot();
		bHandled = true;
	}

	return S_OK;
}

HRESULT XuiSelectComputerPlayer::OnNotifySetFocus(HXUIOBJ hSource, XUINotifyFocus *pNotifyFocusData, BOOL& bHandled)
{
/*
	int buttonIndex = WhichButton(hSource);
	if (buttonIndex != InvalidButtonIndex)
	{
		CharacterId profileId = ButtonToCharacter( buttonIndex );
		SetCharacter( profileId );
		UpdateSlot();
		bHandled = true;
	}
*/
	return S_OK;
}

//-----------------------------------------------------------------------------


HRESULT XuiSelectComputerPlayer::OnKeyDown(XUIMessageInput* pInputData, BOOL& bHandled)
{
	switch (pInputData->dwKeyCode)
	{
		case VK_PAD_B:
		case VK_PAD_BACK:
			// Save and close the panel.
			SaveCharacter();
			NavigateBack();
			bHandled = true;
			break;
		case VK_PAD_LSHOULDER:
			SetTeam( NextTeam( m_teamId, false ) );
			UpdateSlot();
			bHandled = true;
			break;
		case VK_PAD_RSHOULDER:
			SetTeam( NextTeam( m_teamId, true ) );
			UpdateSlot();
			bHandled = true;
			break;
	};
	return S_OK;
}

//-----------------------------------------------------------------------------

void XuiSelectComputerPlayer::NavigateBack()
{
	HXUIOBJ safe = NULL;
	HXUIOBJ root = NULL;
	if (XuiElementGetParent( m_hObj, &safe ) == S_OK)
	{
		if (XuiElementGetParent( safe, &root ) == S_OK)
		{
			HXUIOBJ back = XuiSceneGetBackScene( root );
			XuiSceneNavigateBack( root, back, XUSER_INDEX_ANY );
			return;
		}
	}
	WARNING("NavigateBack failed.");
}
