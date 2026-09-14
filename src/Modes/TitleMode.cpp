#include "stdafx.h"
#include "TitleMode.h"
#include "ATG\AtgInput.h"
#include "Modes\PlayMode.h"
#include "Modes\ViewMode.h"
#include "Player\Team.h"
#include "Player\PlayerManager.h"
#include "Facets\BuildingFacet.h"
#include "World\World.h"
#include "Network\NetSession.h"
#include "Live\Matchmaking.h"
#include "UI\StringTable.h"
#include "UI\ChatPanel.h"

//-----------------------------------------------------------------------------

TitleMode::TitleMode()
{
	m_page = PageId::None;
	TeamIndex = TeamId::Invalid;
	m_titleMenu = NULL;
}

TitleMode::~TitleMode()
{
}

//-----------------------------------------------------------------------------

void TitleMode::Begin()
{
	GameMode::Begin();

	// Stops matchmaking if it was going on
	Matchmaking.Stop();

	World.Reset();

	// If there's still a network session around, get rid of it
	// Necessary because exiting the tutorial takes us back to the title menu
	// TODO: Make Tutorial into a mode so it handles sessions more like the Lobby?
	Network.GetSession()->RequestDestroySession();

	m_titleMenu = Xui.SceneCreate( "TitleMenu.xur", PlayerId::Invalid );
	if( m_titleMenu != NULL )
	{
		XuiSceneNavigateFirst( Xui.GetCanvas(), m_titleMenu, XUSER_INDEX_NONE );
	}

	Game.SetStatus( GameClass::None );

	Audio.Instance.PlayMusic( AudioCue::TitleMusic );
}

//-----------------------------------------------------------------------------

void TitleMode::End()
{
	GameMode::End();

	if( m_titleMenu != NULL )
	{
		XuiDestroyObject( m_titleMenu );
		m_titleMenu = NULL;
	}
	Xui.ResetCanvas();
}

//-----------------------------------------------------------------------------

void TitleMode::DrawWorld()
{
}

//-----------------------------------------------------------------------------

void TitleMode::Update()
{
	Chat.Update();
}
