//-----------------------------------------------------------------------------
// Implements our new game menu
//
// ChooseAdventure.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiChooseAdventure.h"
#include "UI\StringTable.h"
#include "Player\Adventure.h"
#include "Modes\PlayMode.h"
#include "Modes\TitleMode.h"
#include "Modes\AdventureMode.h"
#include "World\World.h"
#include "XuiMiniMapImage.h"
#include "XuiStartScreen.h"
#include "Util\LicenseManager.h"

int XuiChooseAdventure::m_adventure = 0;
int XuiChooseAdventure::m_challenge = 0;

bool XuiChooseAdventure::s_PlayEarnedAnimation = false;

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

XuiChooseAdventure::XuiChooseAdventure() : CustomXuiClass(L"ChooseAdventure", XUI_CLASS_SCENE)
{
	InitializeMembers();
}

XuiChooseAdventure::~XuiChooseAdventure()
{
	// d'tor doesn't have anything to do
}

//-----------------------------------------------------------------------------

HRESULT XuiChooseAdventure::CreateInstance( HXUIOBJ hObj )
{
	if (m_menu != NULL)
	{
		ERROR("Singleton!");
		return E_INVALIDARG;
	}

	return S_OK;
}

//-----------------------------------------------------------------------------

bool XuiChooseAdventure::HandleInit( HXUIOBJ hObj, void* data  )
{
	// Input parameter = controller index
	if (Global.GetActiveMode()->GetClassId() == AdventureMode::StaticClassId())
	{
		m_user = AdventureMode::GetUserIndex();
	}
	else
	{
		ERROR( "Trying to create ChooseAdventure screen when we're not in Adventure Mode" );
		m_user = (BYTE)data;
	}

	m_menu = hObj;
	m_startScreen = NULL;
	Game.SetMenuLocation( GameClass::ChooseAdventure, m_user );

	//we need to load up the adventures.
	Adventure.LoadAdventures();

	XuiStateObject treasure_chest;

	XuiClass::ItemRef itemList[] =
	{
		{ &m_ChallengeSpinner,	"ChallengeSpinner",	INVALID_STRING_ID },

		{ &m_EnemyFlag[0],	"EnemyFlag1",	INVALID_STRING_ID },
		{ &m_EnemyFlag[1],	"EnemyFlag2",	INVALID_STRING_ID },
		{ &m_EnemyFlag[2],	"EnemyFlag3",	INVALID_STRING_ID },
		{ &m_EnemyFlag[3],	"EnemyFlag4",	INVALID_STRING_ID },
		{ &m_EnemyFlag[4],	"EnemyFlag5",	INVALID_STRING_ID },
		{ &m_EnemyFlag[5],	"EnemyFlag6",	INVALID_STRING_ID },
		{ &m_EnemyFlag[6],	"EnemyFlag7",	INVALID_STRING_ID },

		{ &m_EnemyName[0],	"EnemyTeamName1",	INVALID_STRING_ID },
		{ &m_EnemyName[1],	"EnemyTeamName2",	INVALID_STRING_ID },
		{ &m_EnemyName[2],	"EnemyTeamName3",	INVALID_STRING_ID },
		{ &m_EnemyName[3],	"EnemyTeamName4",	INVALID_STRING_ID },
		{ &m_EnemyName[4],	"EnemyTeamName5",	INVALID_STRING_ID },
		{ &m_EnemyName[5],	"EnemyTeamName6",	INVALID_STRING_ID },
		{ &m_EnemyName[6],	"EnemyTeamName7",	INVALID_STRING_ID },

		{ &m_miniMap,		"MiniMapImage",		INVALID_STRING_ID },
		{ &m_flavorImage,	"LevelImage",		INVALID_STRING_ID },

		//testing colms new adventure setup design, remove this or the stuff that is unused above
		{ &m_LastMapTitleScene,		"LastMapTitleScene",	INVALID_STRING_ID },
		{ &m_LastMap,				"LastMap",				INVALID_STRING_ID },
		{ &m_LastMapTitle,			"LastMapTitle",			INVALID_STRING_ID },

		{ &m_CurrentMap,			"CurrentMap",			INVALID_STRING_ID },
		{ &m_MapName,				"MapNameDisplay",		INVALID_STRING_ID },
		{ &m_MapNumber,				"MapNumber",			INVALID_STRING_ID },
		{ &m_Difficulty,			"DifficultyDisplay",	INVALID_STRING_ID },
		{ &m_ChallengeName,			"ChallengeNameDisplay",	INVALID_STRING_ID },


		{ &m_NextMapTitleScene,		"NextMapTitleScene",	INVALID_STRING_ID },
		{ &m_NextMap,				"NextMap",				INVALID_STRING_ID },
		{ &m_NextMapTitle,			"NextMapTitle",			INVALID_STRING_ID },
		
		//{ &m_DownLThumbCapture,	"DownLThumbCapture",	INVALID_STRING_ID },
		//{ &m_UpLThumbCapture,		"UpLThumbCapture",		INVALID_STRING_ID },
		//{ &m_DownDPadCapture,		"DownDPadCapture",		INVALID_STRING_ID },
		//{ &m_UpDPadCapture,		"UpDPadCapture",		INVALID_STRING_ID },
		//button capture stuff

		{ &treasure_chest,			"Treasure",				INVALID_STRING_ID },
		{ &m_UpArrowButton,			"UpArrowButton",		INVALID_STRING_ID },
		{ &m_DownArrowButton,		"DownArrowButton",		INVALID_STRING_ID },
		//{ &m_EasyButton,			"EasyButton",			INVALID_STRING_ID },
		//{ &m_MediumButton,			"MediumButton",			INVALID_STRING_ID },
		//{ &m_HardButton,			"HardButton",			INVALID_STRING_ID },

		{ &m_StartButton,			"StartButton",			INVALID_STRING_ID },
		{ &m_BackButton,			"BackButton",			INVALID_STRING_ID }
	};
	Xui.FindChildren(m_menu, itemList, countof(itemList), NULL);


	// move startbutton and backbutton somewhere else if not widescreen
	if ( !ATG::g_Widescreen )
	{
		D3DXVECTOR3 pos;
		m_StartButton.GetPosition( &pos );
		pos.x = 385;
		pos.y = 175;
		m_StartButton.SetPosition( &pos );

		m_BackButton.GetPosition( &pos );
		pos.x = 385;
		pos.y = 210;
		m_BackButton.SetPosition( &pos );
	}
	else if ( ATG::g_BackBufferWidth < 1280 )
	{
		D3DXVECTOR3 pos;
		m_StartButton.GetPosition( &pos );
		pos.x = -35;
		pos.y = 30;
		m_StartButton.SetPosition( &pos );

		m_BackButton.GetPosition( &pos );
		pos.x = -35;
		pos.y = 94;
		m_BackButton.SetPosition( &pos );
	}


	// user with valid profile required for tracking completion
	UserData* user = UserManager.GetUser( m_user );
	assert( user );

	{	// Play the correct animation on the treasure chest
		TitleProfileSettings *settings = user->GetProfileSettings();
		int challenges_completed = 0;
		if (settings != NULL)
		{
			// TODO: Is there some constant we can replace this '21' with?
			for (int i = 0; i < 21; i++)
			{
				challenges_completed += (settings->GetAdventureBit(i) ? 1 : 0);
			}
		}
		ASSERT( challenges_completed >= 0 && challenges_completed <= 21 );
		WCHAR anim_name[64];
		const WCHAR *format_string = (s_PlayEarnedAnimation && (challenges_completed > 0)) ? L"Treasure_%d_Earned" : L"Treasure_%d";
		swprintf_s(anim_name, format_string, challenges_completed);
		Xui.PlayAnimation( treasure_chest, anim_name );
		s_PlayEarnedAnimation = false;
	}

	//play music if no music is playing.
	Audio.Instance.PlayMusic( AudioCue::TitleMusic );

	//update the current selection info
	bool playAnim = false;
	RefreshMapInfo( playAnim );

	return false;	// keep passing Init event to anyone else who cares
}

//-----------------------------------------------------------------------------

void XuiChooseAdventure::RefreshMapInfo( bool playAnim )
{

	bool lastMapVisible = m_adventure > 0;
	bool nextMapVisible = m_adventure < (int)Adventure.GetNumAdventures()-1;
	m_LastMapTitleScene.SetState( lastMapVisible );
	m_NextMapTitleScene.SetState( nextMapVisible );

	if( lastMapVisible )
	{
		AdventureSetup *adventure = Adventure.GetAdventureSetup( m_adventure-1 );
		m_LastMapTitle.SetText( adventure->m_mapname );
	}
	if( nextMapVisible )
	{
		AdventureSetup *adventure = Adventure.GetAdventureSetup( m_adventure+1 );
		m_NextMapTitle.SetText( adventure->m_mapname );
	}
	if( playAnim )
	{
		Xui.PlayAnimation( m_LastMap, L"TransTo" );
		Xui.PlayAnimation( m_NextMap, L"TransTo" );
	}	

	wchar_t mapNumberString[MAX_PATH];
	swprintf_s( mapNumberString, MAX_PATH, L"%d / %d", m_adventure + 1, Adventure.GetNumAdventures() );
	XuiTextElementSetText( m_MapNumber, mapNumberString);
	
	int numChallenges = XuiListGetItemCount( m_ChallengeSpinner );
	if( numChallenges )
	{
		XuiListDeleteItems( m_ChallengeSpinner, 0, numChallenges );
	}
	
	numChallenges = Adventure.GetNumChallenges( m_adventure );
	AdventureSetup *adventureSetup = Adventure.GetAdventureSetup( m_adventure );
	XuiListInsertItems( m_ChallengeSpinner, 0, numChallenges );
	
	for( int challengeID = 0; challengeID < numChallenges; ++challengeID)
	{
		ChallengeSetup* challenge = Adventure.GetChallengeSetup( m_adventure, challengeID );
		if( challenge )
		{
			//XuiListSetText( m_ChallengeSpinner, challengeID, challenge->GetChallengeName() );
			bool bCompleted = Adventure.GetCompleted( m_user, m_adventure, challengeID );
			const WCHAR* icon = bCompleted ? challenge->GetTrophyIconPath() : challenge->GetEmptyTrophyIconPath();

			if (LicenseManager.GameIsTrialVersion(NULL))
			{
				if ((adventureSetup == NULL) || (adventureSetup->m_availableInTrialVersion == false))
				{
					icon = challenge->GetLockedIconPath();
				}
			}

			XuiListSetImagePath( m_ChallengeSpinner, challengeID, icon );
		}
	}

	XuiListSetCurSelVisible( m_ChallengeSpinner, m_challenge );

	if( adventureSetup )
	{
		XuiTextElementSetText( m_MapName, adventureSetup->m_mapname );
	}

	RefreshChallengeInfo( playAnim );
}

//-----------------------------------------------------------------------------

void XuiChooseAdventure::RefreshChallengeInfo( bool playAnim )
{
	ChallengeSetup *challengeSetup = Adventure.GetChallengeSetup( m_adventure, m_challenge );
	if( challengeSetup )
	{
		m_ChallengeName.SetText( challengeSetup->GetChallengeName() );
		m_Difficulty.SetText( challengeSetup->GetDifficultyString() );

		XuiMiniMapImage* image = XuiMiniMapImage::FromObject(m_miniMap);
		if( image )
		{
			MapId curMapId = challengeSetup->GetMapId();
			image->SetMapId( curMapId );
		}

		for( int index = 0; index < NUM_ENEMY_FLAGS ; ++index )
		{
			TeamId compID = Adventure.GetChallengeEnemyTeam( m_adventure, m_challenge, index );
			if( compID != TeamId::Invalid )
			{		
				XuiElementSetOpacity( m_EnemyFlag[index], 1.0f );
				XuiElementSetOpacity( m_EnemyName[index], 1.0f );
				XuiImageElementSetImagePath( m_EnemyFlag[index], Team::GetTeamInfo( compID )->m_flagIcon.c_str() );
				XuiTextElementSetText( m_EnemyName[index], Team::GetTeamInfo( compID )->m_name.c_str() );
			}
			else
			{
				XuiElementSetOpacity( m_EnemyFlag[index], 0.0f );
				XuiElementSetOpacity( m_EnemyName[index], 0.0f );
			}
		}

		XuiImageElementSetImagePath( m_flavorImage, challengeSetup->GetFlavorArtPath() );
		if( playAnim )
		{
			Xui.PlayAnimation( m_CurrentMap, L"TransTo" );
		}
	}
}

//-----------------------------------------------------------------------------

void XuiChooseAdventure::HandleDestroy(HXUIOBJ hObj)
{
	if( m_startScreen )
	{
		XuiDestroyObject( m_startScreen );
	}
	InitializeMembers();
	Game.SetMenuLocation( GameClass::MainMenu, XUSER_INDEX_ANY );
}

//-----------------------------------------------------------------------------

void XuiChooseAdventure::NavigateBack()
{
	BYTE user = GameLobby::Get().GetLobbyOwnerIndex();
	HXUIOBJ back = XuiSceneGetBackScene(m_menu);
	assert(back != NULL);
	HRESULT hr = XuiSceneNavigateBack(m_menu, back, XUSER_INDEX_ANY);
	if (hr != S_OK)
	{
		ERROR("Navigate failed?\n");
	}
}

//-----------------------------------------------------------------------------

bool XuiChooseAdventure::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	bool press_handled = false;

	
	bool playAnim = false;
	if( hObj == m_UpArrowButton || hObj == m_UpLThumbCapture || hObj == m_UpDPadCapture )
	{
		int newAdventure = 0;
		newAdventure = Math::Clamp<int>( m_adventure-1, 0, Adventure.GetNumAdventures()-1 );
		playAnim = newAdventure != m_adventure;
		if( playAnim )
		{
			Xui.PlayAnimation( m_LastMap, L"TransFrom" );
			Xui.PlayAnimation( m_CurrentMap, L"TransFrom" );
		}
		m_adventure = newAdventure;
	}
	else if ( hObj == m_DownArrowButton || hObj == m_DownLThumbCapture || hObj == m_DownDPadCapture )
	{
		int newAdventure = 0;
		newAdventure = Math::Clamp<int>( m_adventure+1, 0, Adventure.GetNumAdventures()-1 );
		playAnim = newAdventure != m_adventure;
		if( playAnim )
		{
			Xui.PlayAnimation( m_NextMap, L"TransFrom" );
			Xui.PlayAnimation( m_CurrentMap, L"TransFrom" );
		}
		m_adventure = newAdventure;
	}
	//XXX
	//code added for pc build where we are using buttons to change
	//the challenge between easy, medium and hard
	else if ( hObj == m_EasyButton )
	{
		XuiListSetCurSel( m_ChallengeSpinner, 0 );
	}	
	else if ( hObj == m_MediumButton )
	{
		XuiListSetCurSel( m_ChallengeSpinner, 1 );
	}
	else if ( hObj == m_HardButton )
	{
		XuiListSetCurSel( m_ChallengeSpinner, 2 );
	}

	//XXX
	// on pc, use the startbutton to start game instead of hitting xbox 'a' button when
	// challenge spinner is active
	if( hObj == m_StartButton /*m_ChallengeSpinner*/ )
	{
		if( m_adventure != -1  && m_challenge != -1)
		{
			AdventureSetup *adventureSetup= Adventure.GetAdventureSetup(m_adventure);
			
			assert(adventureSetup!=NULL);
			
			if (LicenseManager.GameIsFullVersion() || adventureSetup->m_availableInTrialVersion)
			{
				if( m_startScreen )
				{
					XuiDestroyObject( m_startScreen );
				}

				m_startScreen = Xui.SceneCreate( "StartScreen.xur", m_playerId );
				if( m_startScreen )
				{
					XuiStartScreen *xuiStartScreen = XuiStartScreen::FromObject( m_startScreen );
					if( xuiStartScreen )
					{
						xuiStartScreen->SetChallenge( m_adventure, m_challenge, controller_index );

						bool bStayVisible = true;
						XuiSceneNavigateForward( m_menu, bStayVisible, m_startScreen, controller_index );
					}
				}
			}
			else
			{
				LicenseManager.DisplayFeatureProhibitedInTrialVersionUI(controller_index, hObj);
			}
		}
	}
	else if ( hObj == m_BackButton )
	{
		Global.ChangeGameMode( TitleMode::StaticClassId() );
	}

	RefreshMapInfo( playAnim );

	return press_handled;
}

bool XuiChooseAdventure::HandleSelectionChanged( HXUIOBJ hObj, int oldItem, int newItem )
{
	bool bHandled = false;
	if ( hObj == m_ChallengeSpinner )
	{
		if( oldItem != -1 )
		{
			m_challenge = newItem;
		}
		bool playAnim = false;
		RefreshChallengeInfo( playAnim );
		bHandled = true;
	}
	return bHandled;
}

//-----------------------------------------------------------------------------
bool XuiChooseAdventure::HandleRender( HXUIOBJ hObj )
{
	if (m_menu == NULL)
	{
		return false; // menu not active
	}

	//we need to update the trophy icons and the Abutton display.
	if( m_ChallengeSpinner )
	{
		int numChallenges = Adventure.GetNumChallenges( m_adventure );
		AdventureSetup *adventureSetup = Adventure.GetAdventureSetup( m_adventure );
		for( int challengeID = 0; challengeID < numChallenges; ++challengeID)
		{
			const ChallengeSetup *challenge = Adventure.GetChallengeSetup( m_adventure, challengeID );
			if( challenge )
			{
				bool bCompleted = Adventure.GetCompleted( m_user, m_adventure, challengeID );
				const WCHAR* icon = bCompleted ? challenge->GetTrophyIconPath() : challenge->GetEmptyTrophyIconPath();

				if (LicenseManager.GameIsTrialVersion(NULL))
				{
					if ((adventureSetup == NULL) || (adventureSetup->m_availableInTrialVersion == false))
					{
						icon = challenge->GetLockedIconPath();
					}
				}

				XuiListSetImagePath( m_ChallengeSpinner, challengeID, icon );
			}
		}
		HXUIOBJ focus = XuiElementGetUserFocus( m_user );
		HXUIOBJ parent;
		if( XuiElementGetParent( focus, &parent ) == S_OK )
		{
		/*
			if(parent == m_ChallengeSpinner)
			{
				XuiElementSetOpacity( m_AButtonKey, 1.0f );
			}
			else
			{
				XuiElementSetOpacity( m_AButtonKey, 0.0f );
			}	
		*/
		}
	}
	return false;
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void XuiChooseAdventure::InitializeMembers()
{
	m_menu = NULL;
	m_startScreen = NULL;
	
	m_ChallengeSpinner = NULL;
	m_MapName = NULL;
	m_ChallengeName = NULL;
	m_Difficulty = NULL;

	for( int index = 0; index < NUM_ENEMY_FLAGS ; ++index )
	{
		m_EnemyFlag[index] = NULL;
		m_EnemyName[index] = NULL;
	}

	m_miniMap = NULL;
}
