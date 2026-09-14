//-----------------------------------------------------------------------------
// Implements our new game menu
//
// GameOver.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiGameOver.h"
#include "UI\StringTable.h"
#include "Modes\PlayMode.h"
#include "Modes\TitleMode.h"
#include "Modes\AdventureMode.h"
#include "Modes\LobbyMode.h"
#include "Util\Parse.h"

//this is the amount of time the victory screen stays up.
#define END_VIEW_TIME 10.0f
// short amount of time when leader ends game
#define END_VIEW_LEADER_TIME 2.5f
// shortest amount of time when challenge is aborted
#define END_VIEW_ADVENTURE_TIME 0.25f // ie. menu immediately closes!

XuiGameOver * XuiGameOver::s_GameOverInst = NULL;

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

XuiGameOver::XuiGameOver() : CustomXuiClass(L"GameOver", XUI_CLASS_SCENE)
{
	InitializeMembers();
	s_GameOverInst = this;
}

XuiGameOver::~XuiGameOver()
{
	// d'tor doesn't have anything to do
}

void XuiGameOver::Update()
{
	if (m_menu == NULL)
	{
		return;
	}

	// Update can happen for several frames after game is over
	bool firstTime = (m_endTimer > 0);

	m_endTimer -= Global.GetDT();

	if( m_endTimer <= 0 || m_bForceQuit)
	{
		if( Game.IsOver() )
		{
			// Only the lobby owner is allowed to signal the return to the lobby
			if( Network.IsServer() )
			{
				if (firstTime)
				{
					if ( Game.IsAdventure() )
					{
						PlayerList players = PlayerManager.GetLocalPlayers();
						FOREACH( PlayerList, players, it )
						{
							(*it)->SetQuit();
						}
						Global.ChangeGameMode( AdventureMode::StaticClassId() );
					}
					else if (Game.Tutorial != NULL)
					{
						PlayerList players = PlayerManager.GetLocalPlayers();
						FOREACH( PlayerList, players, it )
						{
							(*it)->SetQuit();
						}
					}
					else // I must be multiplayer.
					{
						Router.ReturnToLobby();
					}
				}
			}
			else if( m_endTimer < -2.0f )
			{
				// If client has been waiting too long, return to lobby
				Global.ChangeGameMode( LobbyMode::StaticClassId() );
			}
		}
	}
	if( m_endTimer < 1.0f && m_bNeedToFade)
	{
		m_bNeedToFade = false;
		Xui.PlayAnimation( m_menu, L"Fade" );
	}
}

//-----------------------------------------------------------------------------

HRESULT XuiGameOver::CreateInstance( HXUIOBJ hObj )
{
	if (m_menu != NULL)
	{
	//	ERROR("Singleton!");
		return E_INVALIDARG;
	}

	return S_OK;
}

//-----------------------------------------------------------------------------

bool XuiGameOver::HandleInit( HXUIOBJ hObj, void* data  )
{
	m_menu = hObj;

	m_endTimer = END_VIEW_TIME;
	m_bForceQuit = false;
	m_bNeedToFade = true;

	XuiClass::ItemRef itemList[] =
	{
		{ &m_winnerText,		"WinnerText",	INVALID_STRING_ID },		
		{ &m_winnerImage,		"WinnerImage",	INVALID_STRING_ID },		
		{ &m_scoreList,			"ScoreList",	INVALID_STRING_ID },	
		{ &m_gameOverScene,		"GameOverScene",	INVALID_STRING_ID },	
		{ &m_mainExitScene,		"MainExitScene",	INVALID_STRING_ID },	
	};
	Xui.FindChildren(m_menu, itemList, countof(itemList), NULL);

	Xui.PlayAnimation( m_menu, L"Normal" );

	TeamRankList rankList;
	Game.GetTeamRanks( rankList );

	//ok we can have a single winner, a tie, or no winner.

	int numWinners = 0;
	for( unsigned int i = 0; i < rankList.size(); ++i )
	{
		if( rankList[i].m_rank == 1 )
		{
			++numWinners;
		}
	}

	bool playedGong = false;
	if( Game.Settings.TimeLimit <= 0 )
	{
		playedGong = true;
		Audio.Instance.PlayCue( AudioCue::EndGameGong );
	}

	bool leaderEndedGame = Game.GetWinner() == TeamId::Neutral || numWinners == 0;
	bool stalemate = (numWinners > 1) || (Game.GetWinner() == TeamId::Invalid);
	if( leaderEndedGame )
	{
		// shorter than normal victory delays
		if (Game.IsAdventure())
		{
			m_endTimer = END_VIEW_ADVENTURE_TIME;
			// Hide all ending game messages when leaving adventures
			XuiElementSetOpacity( m_gameOverScene, 0.0f );
			XuiElementSetOpacity( m_mainExitScene, 0.0f );
		}
		else
		{
			m_endTimer = END_VIEW_LEADER_TIME;
			// If we're not in an adventure, show "Leader has ended game"
			XuiElementSetOpacity( m_gameOverScene, 1.0f );
			XuiElementSetOpacity( m_mainExitScene, 0.0f );
		}

		//no winner, "The leader has ended the game."
		//Only play gong (if it wasn't a timed game gong plays automatically, if it was
		//a timed game we need to play the gong ourselves.
		if( !playedGong )
		{
			Audio.Instance.PlayCue( AudioCue::EndGameGong );
		}
	}
	else if ( stalemate )//tie game
	{
		//Everyone hears STALEMATEY!
		//Play Lose Music
		Audio.Instance.PlayCue( AudioCue::NotWinMusic );
		Audio.Instance.PlayInteractiveCue( AudioCue::Stalematey );
		XuiElementSetOpacity( m_gameOverScene , 0.0f );
		XuiElementSetOpacity( m_mainExitScene , 1.0f );
		XuiTextElementSetText( m_winnerText, StringTable::Lookup( IDS_GameOverScreen_Tie ) );
		XuiElementSetOpacity( m_winnerImage, 1.0f ); //the default image should be the stalematy image.
	}
	else
	{
		//there was a winner or a loser
		XuiElementSetOpacity( m_gameOverScene , 0.0f );
		XuiElementSetOpacity( m_mainExitScene , 1.0f );
		Team::TeamInfo * winnerInfo = Team::GetTeamInfo( Game.GetWinner() );
		if (winnerInfo != NULL)
		{
			XuiTextElementSetText( m_winnerText, winnerInfo->m_victoryString.c_str() );
			XuiImageElementSetImagePath( m_winnerImage, winnerInfo->m_xuiVictoryFlagName.c_str() );
		}
		else
		{
			ERROR( "Couldn't find Team Info for team id #%d", Game.GetWinner().Id );
		}
		XuiElementSetOpacity( m_winnerImage, 1.0f );

		bool winMusic = false;
		PlayerList players;
		PlayerManager.GetPlayers<MatchLocalHumanPlayers>(players);
		unsigned size = players.size();
		for( unsigned i=0; i<size; ++i )
		{
			Player *player = players[i];
			player->StopVibration();
			if( player->GetTeam() == Game.GetWinner() )
			{
				winMusic = true;
				break;
			}
		}

		//if there was even one local winner
		if( winMusic )
		{
			Audio.Instance.PlayInteractiveCue( AudioCue::Victory );
			Audio.Instance.PlayCue( AudioCue::WinMusic );
		}
		else
		{
			//if no local players are on the winning team play the lose music
			Audio.Instance.PlayCue( AudioCue::NotWinMusic );
		}
	}

	//set up the score board

	int numScores = XuiListGetItemCount( m_scoreList );
	if( numScores )
	{
		XuiListDeleteItems( m_scoreList, 0, numScores );
	}

	numScores = rankList.size();
	XuiListInsertItems( m_scoreList, 0, numScores );
	for( int rankID = 0; rankID < numScores; ++rankID)
	{
		Team::TeamInfo * teamInfo = Team::GetTeamInfo( rankList[rankID].m_teamId );
		String<32> scoreString;
		scoreString.SetNumber( rankList[rankID].m_score );
		XuiListSetText( m_scoreList, rankID, scoreString );
		XuiListSetImagePath( m_scoreList, rankID, teamInfo->m_hudScoreTexture.c_str() );
	}

	Audio.Instance.Enable = false;

	return false;	// keep passing Init event to anyone else who cares
}

//-----------------------------------------------------------------------------

void XuiGameOver::HandleDestroy(HXUIOBJ hObj)
{
	InitializeMembers();
	if ( Audio.Instance.AllowEnable )
	{
		Audio.Instance.Enable = true;
	}
}

//-----------------------------------------------------------------------------

bool XuiGameOver::HandleRender( HXUIOBJ hObj )
{
	if (m_menu == NULL)
	{
		return false; // menu not active
	}

	return false;
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void XuiGameOver::InitializeMembers()
{
	m_menu = NULL;

	m_winnerText = NULL;
	m_winnerImage = NULL;
	m_scoreList = NULL;

	m_endTimer = END_VIEW_TIME;
	m_bForceQuit = false;
	m_bNeedToFade = true;
}
