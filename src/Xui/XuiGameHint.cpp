//-----------------------------------------------------------------------------
// Implements our xui in game menu
//
// InGameMenu.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiGameHint.h"
#include "UI\Tutorial.h"

GameHintInfo::GameHintInfo( PlayerId player, unsigned int titleId, unsigned int messageId, const WCHAR* imagePath ):
m_playerId(player),
m_titleId(titleId),
m_messageId(messageId)
{
	m_hintImage = new WCHAR[ wcslen( imagePath ) + 1 ];
	wcscpy( m_hintImage, imagePath );
}

GameHintInfo::~GameHintInfo()
{
	delete [] m_hintImage;
}

//-----------------------------------------------------------------------------

XuiGameHint* XuiGameHint::m_instance = NULL;

XuiGameHint::GameHintInfoQueue XuiGameHint::m_gameHintInfoQueue;

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

XuiGameHint::XuiGameHint()
{
	m_instance = this;
}

XuiGameHint::~XuiGameHint()
{
	m_instance = NULL;
}

//-----------------------------------------------------------------------------

void XuiGameHint::Signal( BaseSignal &sig )
{
	ClassId msg = sig.GetClassId();
	if( msg == Signal::GameHint::StaticClassId() )
	{
		Signal::GameHint &signal = (Signal::GameHint&)sig;

		GameHintInfo* gameHintInfo = new GameHintInfo( signal.Player, signal.TitleId, signal.MessageId, signal.ImagePath );
		m_gameHintInfoQueue.push( gameHintInfo );

		if( m_instance == NULL )
		{
			HXUIOBJ menu = Xui.SceneCreate( "GameHint.xur", m_gameHintInfoQueue.front()->m_playerId, 0 );
			if( menu != NULL )
			{
				Player* player = PlayerManager.FindPlayer( m_gameHintInfoQueue.front()->m_playerId );
				if( player != NULL )
				{
					int userIndex = player->GetControllerIndex();
					ASSERT( userIndex != -1 );
					if( userIndex != -1 )
					{
						// PCI - I changed this to NavigateFirst so that the menu
						// would become a new child of the layer.
						// NavigateForward makes the menu the next sibling to the layer.
						// It doesn't make much difference, but keeps the hierarchy cleaner.
#if 0
						bool bStayVisible = true;
						//XuiSceneNavigateForward( Xui.GetLayer(3), bStayVisible, menu, (BYTE)userIndex );
#else
						XuiSceneNavigateFirst( Xui.GetLayer(3), menu, (BYTE)userIndex );
#endif
						XuiElementInitUserFocus( menu, (BYTE)userIndex, true );
					}
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

HRESULT XuiGameHint::CreateInstance( HXUIOBJ hObj )
{
	if( Xui.IsLocked( GetUserIndex() ) )
	{
		return E_FAIL;
	}
	return S_OK;
}

HRESULT XuiGameHint::OnInit(XUIMessageInit *pInitData, BOOL& bHandled)
{
	XuiClass::ItemRef itemList[] =
	{
		{ &OkButton, "OkButton" },
		//{ &DisableGameHintsButton, "DisableButton" },
		{ &GameHintMessage, "MessageText" },
		{ &GameHintTitle, "Title" },
	};
	Xui.FindChildren( m_hObj, itemList, countof(itemList) );

	GameHintInfo* gameHintInfo = m_gameHintInfoQueue.front();

	if( GameHintTitle != NULL )
	{
		GameHintTitle.SetText( StringTable::Lookup( gameHintInfo->m_titleId ) );
	}

	if( GameHintMessage != NULL )
	{
		GameHintMessage.SetText( StringTable::Lookup( gameHintInfo->m_messageId ) );
	}

	m_playerId = Xui.GetCreator();

	if (Game.IsAdventure())
	{
		Game.Pause( GameClass::PauseReason::User );
	}

	Xui.LockInput( GetUserIndex(), m_hObj );

	return S_OK;
}

HRESULT XuiGameHint::OnDestroy()
{
	Game.Resume( GameClass::PauseReason::User );
	Xui.UnlockInput( GetUserIndex(), m_hObj );

	return S_OK;
}

//-----------------------------------------------------------------------------

BYTE XuiGameHint::GetUserIndex()
{
	Player* player = PlayerManager.FindPlayer( m_playerId );
	if (player != NULL)
	{
		return player->GetControllerIndex();
	}
	return XUSER_INDEX_NONE;
}

//-----------------------------------------------------------------------------

HRESULT XuiGameHint::OnNotifyPress(HXUIOBJ hSource, BOOL& bHandled)
{
	bHandled = false;

	Player *player = PlayerManager.FindPlayer( m_playerId );
	if (player == NULL)
	{
		ERROR("XuiGameHint failed.");
		return S_OK;
	}

	bool stopHints = false;
	if( hSource == OkButton )
	{
		bHandled = true;
	}
	else if( hSource && hSource == DisableGameHintsButton )
	{
		bHandled = true;
		stopHints = true;
	}

	if( bHandled )
	{
		delete m_gameHintInfoQueue.front();
		m_gameHintInfoQueue.pop();

		if( stopHints )
		{
			SetTutorialEnabled( false, m_playerId, true );
			while( !m_gameHintInfoQueue.empty() )
			{
				delete m_gameHintInfoQueue.front();
				m_gameHintInfoQueue.pop();
			}
		}

		if( m_gameHintInfoQueue.empty() )
		{
			XuiDestroyObject(m_hObj);
		}
		else
		{
			GameHintInfo* gameHintInfo = m_gameHintInfoQueue.front();

			if( GameHintTitle != NULL )
			{
				GameHintTitle.SetText( StringTable::Lookup( gameHintInfo->m_titleId ) );
			}

			if( GameHintMessage != NULL )
			{
				GameHintMessage.SetText( StringTable::Lookup( gameHintInfo->m_messageId ) );
			}
		}
	}

	return S_OK;
}