#include "stdafx.h"
#include "XuiStartScreen.h"
#include "XuiMiniMapImage.h"

#include "Modes\PlayMode.h"

XuiStartScreen::XuiStartScreen()
{

}

XuiStartScreen::~XuiStartScreen()
{

}

void XuiStartScreen::SetChallenge( int adventureID, int challengeID, BYTE controllerIndex )
{
	m_adventureId = adventureID;
	m_challengeId = challengeID;
	m_controllerIndex = controllerIndex;

	const ChallengeSetup *challenge = Adventure.GetChallengeSetup( adventureID, challengeID );
	if( challenge )
	{
		// Pre-load map so #WinConditions are set before text is built.
		MapId mapId = challenge->GetMapId();
		if (!MapManager.IsLoaded(mapId))
		{
			Game.Settings.ChangeMap( mapId );
			// Make sure original maps are loaded immediately for challenges. 
			GameLobby::Get().UpdateMapLoading();
		}

		for( unsigned i=0; i< NUM_STARTSCREEN_ART; ++i )
		{
			XuiImageElementSetImagePath( m_flavorArt[i], challenge->GetStartScreenImagePath(i) );
		}
		for( unsigned i=0; i< NUM_STARTSCREEN_TXT; ++i )
		{
			m_flavorText[i].SetText( challenge->GetStartScreenText(i) );
		}

		if( m_miniMap )
		{
			XuiMiniMapImage *miniMap = XuiMiniMapImage::FromObject( m_miniMap );
			if( miniMap )
			{
				miniMap->SetMapId( challenge->GetMapId() );
			}
		}
	}
}

HRESULT XuiStartScreen::OnInit(XUIMessageInit *pInitData, BOOL& bHandled)
{
	ASSERT_MESSAGE( NUM_STARTSCREEN_TXT == 5, "If NUM_STARTSCREEN_TEXT changes, this list needs to change too" );
	XuiClass::ItemRef itemList[] =
	{
		{ &m_flavorArt[0], "flavorImage1" },
		{ &m_flavorArt[1], "flavorImage2" },
		{ &m_flavorArt[2], "flavorImage3" },
		{ &m_flavorArt[3], "flavorImage4" },

		{ &m_flavorText[0], "flavorText1" },
		{ &m_flavorText[1], "flavorText2" },
		{ &m_flavorText[2], "flavorText3" },
		{ &m_flavorText[3], "flavorText4" },
		{ &m_flavorText[4], "flavorText5" },

		{ &m_miniMap, "MiniMapImage" },
		{ &m_backButton, "backButton" },
		{ &m_forwardButton, "forwardButton" },
	};

	Xui.FindChildren( m_hObj, itemList, countof( itemList ) );

	m_adventureId = -1;
	m_challengeId = -1;

	SetInstance();

	return S_OK;

}

HRESULT XuiStartScreen::OnDestroy()
{
	return S_OK;
}

HRESULT XuiStartScreen::OnNotifyPress(HXUIOBJ hObj, BOOL& bHandled)
{
	if( hObj == m_forwardButton )
	{
		if( m_challengeId >= 0 && m_adventureId >= 0 )
		{
			Adventure.LoadAdventures();

			bool ready_to_start = Adventure.StartAdventure( m_adventureId, m_challengeId, m_controllerIndex );
			if( ready_to_start )
			{
				// Mode is already changed by GameStart command
				// Global.ChangeGameMode( PlayMode::StaticClassId() );
			}
		}
		bHandled = true;
	}
	else if( hObj == m_backButton )
	{
		NavigateBack();
		bHandled = true;
	}

	return S_OK;
}

