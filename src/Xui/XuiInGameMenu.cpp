//-----------------------------------------------------------------------------
// Implements our xui in game menu
//
// InGameMenu.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiInGameMenu.h"
#include "Player\Player.h"
#include "Player\PlayerManager.h"
#include "Facets\PlayerFacet.h"
#include "XuiDebugAiStats.h"
#include "Network\NetSession.h"
#include "Network\SignIn.h"
#include "Live\Matchmaking.h"

#define INGAMEMENU_BUTTONSPAGE 0		//the 0th page is with the variable buttons list
#define INGAMEMENU_PLAYERLISTPAGE 1		//the first page has the player list

//only allow one player to have his Menu open at any one time.
static PlayerId m_activeId = PlayerId::Invalid;

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

//used to capture relevant XUI notifications about the variable button list
class InGameMenuButtons : public CXuiListImpl
{
public:

	XUI_IMPLEMENT_CLASS( InGameMenuButtons, L"VariableButtons", XUI_CLASS_LIST );

	InGameMenuButtons()
	{
	}

	virtual ~InGameMenuButtons() { } //do nothing

	HRESULT OnInit(XUIMessageInit *pInitData, BOOL &bHandled)
	{
		SetInstance();
		bHandled = TRUE;
		return S_OK;
	}

	HRESULT OnGetSourceDataText(XUIMessageGetSourceText *pGetSourceTextData, BOOL &bHandled)
	{
		HRESULT hr = E_FAIL;
		int iItem = pGetSourceTextData->iItem;
		if( iItem >= 0 && iItem < (int)m_buttonIds.size() )
		{
			DWORD id = m_buttonIds[iItem];
			pGetSourceTextData->szText = StringTable::Lookup( id );
			bHandled = TRUE;
			hr = S_OK;
		}

		return hr;
	}
	HRESULT OnGetItemCountAll(XUIMessageGetItemCount *pGetItemCountData, BOOL &bHandled)
	{
		pGetItemCountData->cItems = m_buttonIds.size();
		return S_OK;
	}

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_GET_ITEMCOUNT_ALL(OnGetItemCountAll)
		XUI_ON_XM_GET_SOURCE_TEXT(OnGetSourceDataText)
	XUI_END_MSG_MAP()

public:

	void push_back( DWORD buttonId )
	{
		m_buttonIds.push_back( buttonId );
	}

	unsigned size()
	{
		return m_buttonIds.size();
	}

	void Clear()
	{
		m_buttonIds.clear();
	}

	DWORD GetItem(unsigned value)
	{
		DWORD result = IDS_UNKNOWN;
		if( value <= m_buttonIds.size() )
		{
			result = m_buttonIds[value];
		}
		return result;			
	}

	bool Contains(DWORD stringId)
	{
		for (unsigned i = 0; i < m_buttonIds.size(); i++)
		{
			if (stringId == GetItem(i))
			{
				return true;
			}
		}
		return false;
	}

	static InGameMenuButtons* FromObject( HXUIOBJ hObj )
	{
		void *ptr = NULL;
		XuiElementGetUserData( hObj, &ptr );
		return (InGameMenuButtons*)ptr;
	}

protected:
	
	void SetInstance()
	{
		assert(m_hObj != NULL);
		// store THIS pointer in HXUIOBJ user data
		int hr = XuiElementSetUserData(m_hObj, this);
		assert(hr == 0);
	}

private:

	// list values are string id's for button text
	std::vector<DWORD> m_buttonIds;
};

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

XuiInGameMenu::XuiInGameMenu()
{
	//c'tor doesn't have anything to do
}

XuiInGameMenu::~XuiInGameMenu()
{
	//d'tor doesn't have anything to do
}

//-----------------------------------------------------------------------------

#include "Xui\XuiQuitDialog.h"

HRESULT XuiInGameMenu::OnCreate()
{
	HRESULT hr = S_OK;
	// Only allow one option menu to be opened at a time
	// and don't open the menu while the Quit dialog is open
	// otherwise they will be able to open a second Quit dialog which is not allowed.
	if( m_activeId != PlayerId::Invalid || XuiQuitDialog::IsOpen() )
	{
		Audio.Instance.PlayCue( AudioCue::InvalidMenuSelection );
		hr = E_ACCESSDENIED;
	}

	return hr;
}

//-----------------------------------------------------------------------------

HRESULT XuiInGameMenu::OnInit(XUIMessageInit *pInitData, BOOL& bHandled)
{
	XuiClass::ItemRef itemList[] =
	{
		{ &BackButton, "BackButton" },
		{ &VariableButtons, "VariableButtons" },
		{ &MenuTab,	"MenusTab" },
		{ &PauseText, "PauseIndication" },
	};
	Xui.FindChildren( m_hObj, itemList, countof(itemList) );

	int pid = (int)pInitData->pvInitData;
	m_playerId = PlayerId::FromInt(pid);
	m_activeId = m_playerId;

	Player* player = PlayerManager.FindPlayer( m_playerId );
	m_userIndex = (player != NULL) ? player->GetControllerIndex() : XUSER_INDEX_ANY;

	XuiTabSceneEnableTabbing( MenuTab, false ); //disable user tabbing

	if (Game.IsAdventure())
	{
		Game.Pause(GameClass::PauseReason::User);
	}
	PauseText.SetVisible( Game.IsPaused() );

	Xui.LockInput( m_userIndex, m_hObj );

	// time when panel opened
	m_initTicks = GetTickCount();

	return BuildList();
}

HRESULT XuiInGameMenu::OnDestroy()
{
	if (Game.IsAdventure())
	{
		Game.Resume(GameClass::PauseReason::User);
	}
	Xui.UnlockInput( m_userIndex, m_hObj );
	m_activeId = PlayerId::Invalid;
	return S_OK;
}

//-----------------------------------------------------------------------------

HRESULT XuiInGameMenu::BuildList()
{
	InGameMenuButtons*buttons = InGameMenuButtons::FromObject( VariableButtons );

	if( buttons == NULL )
	{
		ERROR("Invalid xui list?\n");
		return ERROR_INVALID_DATA;
	}

	buttons->Clear();

	Player *player = PlayerManager.FindPlayer( m_playerId );
	ASSERT( player != NULL );
	if( player )
	{
		buttons->push_back(IDS_PAUSEMENU_RESUME_GAME);
		buttons->push_back(IDS_PAUSEMENU_HELP_N_OPTIONS);

		// no player list in single player mdoes
		if (!Game.IsAdventure())
		{
			buttons->push_back(IDS_INGAMEMENU_PLAYERLIST);
		}

		//buttons->push_back(IDS_PAUSEMENU_LEADERBOARDS);
		//buttons->push_back(IDS_PAUSEMENU_ACHIEVEMENTS);
		buttons->push_back(IDS_PAUSEMENU_EXIT_GAME);

		// Show End Game option if we're the server in a non-official match
		bool isFullscreen = ( PlayerManager.NumLocalHumanPlayers() == 1 );
		bool isOfficialMatch = Matchmaking.IsStarted();
		if (Network.IsServer() && !isFullscreen && !isOfficialMatch)
		{
			buttons->push_back( IDS_INGAMEMENU_ENDGAME );
		}

		XuiListInsertItems( VariableButtons, 0, buttons->size() );
	}
	else
	{
		return ERROR_INVALID_DATA;
	}

	return S_OK;
}

//-----------------------------------------------------------------------------

void XuiInGameMenu::Signal( BaseSignal &sig )
{
	ClassId msg = sig.GetClassId();
	if( msg == Signal::SetMenu::StaticClassId() )
	{
		Signal::SetMenu &signal = (Signal::SetMenu&)sig;
		PlayerId pid = signal.Player->GetPlayerId();
		HXUIOBJ menu = Xui.SceneCreate( signal.Menu, pid, (void*)pid.Id );
		if( menu != NULL )
		{
			int userIndex = signal.Player->GetControllerIndex();
			ASSERT( userIndex != -1 );
			if( userIndex != -1 )
			{
				bool bStayVisible = true;
				XuiSceneNavigateForward( Xui.GetLayer(2), bStayVisible, menu, (BYTE)userIndex );
				XuiElementInitUserFocus( menu, (BYTE)userIndex, true );
			}
		}
	}
}

//-----------------------------------------------------------------------------

HRESULT XuiInGameMenu::OnNotifyPress(HXUIOBJ hSource, BOOL& bHandled)
{
	bHandled = false;

	// Time since panel opened in milliseconds.
	DWORD dt = GetTickCount() - m_initTicks;
	if (dt < 600) // fraction of a second
	{
		WARNING("Immediate click ignored. (%d ms)", dt); // Todo: cleanup transition from game input to xui input?
		bHandled = true;
		return S_OK;
	}

	Player *player = PlayerManager.FindPlayer( m_playerId );
	if (player == NULL)
	{
		ERROR("XuiInGameMenu failed.");
		return S_OK;
	}

	BYTE controllerIndex = player->GetControllerIndex();

	bool closeMenu = false;
	if( hSource == BackButton )
	{
		int tab = XuiTabSceneGetCurrentTab( MenuTab, NULL );
		switch( tab )
		{
		case INGAMEMENU_BUTTONSPAGE:
			{
				// Clean up the player's menu
				closeMenu = true;
				//player->GetPlayerFacet()->ReturnToGameFromMenu();
				bHandled = true;
				break;
			}
		case INGAMEMENU_PLAYERLISTPAGE:
			{
				XuiTabSceneGoto( MenuTab, INGAMEMENU_BUTTONSPAGE, TRUE );
				break;
			}
		}
	}
	else if( hSource == VariableButtons )
	{
		int sel = XuiListGetCurSel( VariableButtons, NULL );
		InGameMenuButtons *buttons = InGameMenuButtons::FromObject( VariableButtons );
		DWORD id = buttons->GetItem(sel);
		switch( id )
		{
		case IDS_PAUSEMENU_HELP_N_OPTIONS:
			{
				void *data = (void*)controllerIndex;
				bool stayVisible = false;

				HXUIOBJ fwd = Xui.SceneCreate("InGameHelpAndOptions.xur", PlayerId::Invalid, data );
				HRESULT hr = XuiSceneNavigateForward( m_hObj, stayVisible, fwd, controllerIndex );
				bHandled = true;
				break;
			}
		case IDS_PAUSEMENU_LEADERBOARDS:
			{
				if (SignIn.IsSignedInToLive(controllerIndex))
				{
					// Guests aren't allowed to view leaderboard
					if (UserManager.GetUser(controllerIndex)->IsGuest())
					{
						DisplayAlertDialog(
							controllerIndex, // user to whom this error message applies
							m_hObj, // the invoking UI object
							AlertDialogStyle::OK,
							IDS_ALERT_GUEST_ACCOUNT_BLOCKED);
					}
					else
					{
						void *data = (void*)controllerIndex;
						bool stayVisible = true;

						HXUIOBJ fwd = Xui.SceneCreate("Leaderboards.xur", PlayerId::Invalid, data);
						// Note: XuiSceneNavigateBack() will destroy this scene later
						HRESULT hr = XuiSceneNavigateForward( m_hObj, stayVisible, fwd, controllerIndex );
						if (hr != S_OK)
						{
							ERROR("menu failed?\n");
						}
					}
				}
				else
				{
					DisplayAlertDialog(
						controllerIndex, // user to whom this error message applies
						m_hObj, // the invoking UI object
						AlertDialogStyle::OK,
						IDS_ALERT_ACTION_REQUIRES_LIVE_SIGN_IN_MESSAGE);
				}
			}
			break;
		/*
		case IDS_PAUSEMENU_ACHIEVEMENTS:
			{
				if (SignIn.IsSignedIn(controllerIndex))
				{
					HRESULT hr = XShowAchievementsUI( controllerIndex );
					assert(hr == 0);
				}
			}
			break;
		*/

		case IDS_PAUSEMENU_RESUME_GAME:
			{
				closeMenu = true;
				//player->GetPlayerFacet()->ReturnToGameFromMenu();
				bHandled = true;
				break;
			}
		/*XXX
		case IDS_INGAMEMENU_SETVOLUME:
			{
				HXUIOBJ volume = Xui.SceneCreate( "SetGameVolume.xur", m_playerId, &controllerIndex );
				if( volume )
				{
					bool bStayVisible = true;
					XuiSceneNavigateForward( m_hObj, bStayVisible, volume, controllerIndex );
				}
				break;
			}
		*/
		case IDS_INGAMEMENU_PLAYERLIST:
			{
				XuiTabSceneGoto( MenuTab, INGAMEMENU_PLAYERLISTPAGE, TRUE );
				break;
			}
		case IDS_PAUSEMENU_EXIT_GAME:	//intentionally falling through...
		case IDS_INGAMEMENU_ENDGAME:	//intentionally falling through...
			{
				// true => only the initiating player will leave the game
				// false => The leader has ended the game and returns everyone to lobby
				bool player_quit_game = false;
				if (buttons->Contains( IDS_INGAMEMENU_ENDGAME ))
				{
					// If menu has both "end game" and "exit game", exit game makes just me leave
					player_quit_game = (id == IDS_PAUSEMENU_EXIT_GAME);
				}
				else
				{
					bool isOfficialMatch = Matchmaking.IsStarted();
					player_quit_game = (!Network.IsServer() || isOfficialMatch);
				}

				HXUIOBJ fwd = Xui.SceneCreate("QuitDialog.xur", m_playerId, &player_quit_game );
				bool bStayVisible = false;
				//HRESULT hr = XuiSceneNavigateForward( m_hObj, bStayVisible, fwd, controllerIndex );
				//Todo: why doesn't navigate first work here?
				HRESULT hr = XuiSceneNavigateFirst( m_hObj, fwd, controllerIndex );
				XuiElementInitUserFocus( fwd, controllerIndex, true );
				if (hr != S_OK)
				{
					ERROR("menu failed?\n");
				}
				else
				{
					closeMenu = true;
				}
				bHandled = true;
				break;
			}
		default:
				WARNING("Undefined button id (%d)!\n", id );
				break;
		}
	}

	if( closeMenu )
	{
		XuiDestroyObject(m_hObj);
	}

	return S_OK;
}

//-----------------------------------------------------------------------------
// Static member functions
//-----------------------------------------------------------------------------

void XuiInGameMenu::RegisterControls()
{
	XuiInGameMenu::Register();

	HRESULT hr = InGameMenuButtons::Register();
	ASSERT( hr == S_OK );
}
