//-----------------------------------------------------------------------------
// Implements our new game menu
//
// OfficialMatch.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiOfficialMatch.h"
#include "UI\StringTable.h"
#include "UI\Strings.h"
#include "Live\Matchmaking.h"
#include "Live\MatchmakingConfig.h"
#include "Modes\LobbyMode.h"


// TODO: Get these values from Xbox Live title specific storage
std::vector<MatchType> s_supportedMatches;


struct MatchTypeData
{
	MatchTypeData( MatchType type, DWORD buttonText, DWORD descriptionText )
	{
		m_type = type;
		m_buttonText = buttonText;
		m_descriptionText = descriptionText;
	}

	MatchType m_type;
	DWORD m_buttonText;
	DWORD m_descriptionText;
};

MatchTypeData s_matchTypes[] = {
	MatchTypeData( MatchType::Any,			IDS_MenuItemLabelQuickMatch,	IDS_MenuItemDescriptionQuickMatch	),
	MatchTypeData( MatchType::_2v2,			IDS_MenuItemLabel2v2,			IDS_MenuItemDescription2v2			),
	MatchTypeData( MatchType::_3v3,			IDS_MenuItemLabel3v3,			IDS_MenuItemDescription3v3			),
	MatchTypeData( MatchType::_4v4,			IDS_MenuItemLabel4v4,			IDS_MenuItemDescription4v4			),
	MatchTypeData( MatchType::_2v2v2v2,		IDS_MenuItemLabel2v2v2v2,		IDS_MenuItemDescription2v2v2v2		),
};

//-----------------------------------------------------------------------------

class MatchTypeList : public CustomXuiClass
{
public:
	MatchTypeList() :
	  CustomXuiClass(L"MatchTypeList", XUI_CLASS_LIST)
	{
	}
	virtual ~MatchTypeList()
	{
	}

	virtual bool HandleGetSourceText( int iItem, LPCWSTR *outText )
	{
		if( iItem >= 0 && iItem < (int)s_supportedMatches.size() )
		{
			MatchType supported_type = s_supportedMatches[iItem];
			DWORD button_string_id = -1;
			for( int j = 0; j < countof(s_matchTypes); j++ )
			{
				if( s_matchTypes[j].m_type == supported_type )
				{
					button_string_id = s_matchTypes[j].m_buttonText;
					const WCHAR *label = StringTable::Lookup( button_string_id );
					(*outText) = label;
					return true;
				}
			}
		}

		return false;
	}

	virtual bool HandleGetItemCount( XUI_ITEMCOUNT countType, int *outCount )
	{
		if( countType == XUI_ITEMCOUNT_ALL )
		{
			(*outCount) = (int)s_supportedMatches.size();
			return true;
		}
		return false;
	}

	MatchTypeData* GetItem(unsigned index)
	{
		if( index >= 0 && index < (int)s_supportedMatches.size() )
		{
			MatchType type = s_supportedMatches[index];
			for( int i = 0; i < countof(s_matchTypes); i++ )
			{
				if( s_matchTypes[i].m_type == type )
				{
					return &s_matchTypes[i];
				}
			}
		}
		return NULL; // default = Invalid
	}
};
static MatchTypeList *s_matchTypeListInstance = NULL;


//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

XuiOfficialMatch::XuiOfficialMatch() : CustomXuiClass(L"OfficialMatch", XUI_CLASS_SCENE)
{
	InitializeMembers();

	ASSERT( s_matchTypeListInstance == NULL );
	s_matchTypeListInstance = new MatchTypeList();
}

XuiOfficialMatch::~XuiOfficialMatch()
{
	ASSERT( s_matchTypeListInstance != NULL );
	delete s_matchTypeListInstance;
	s_matchTypeListInstance = NULL;
}

//-----------------------------------------------------------------------------

HRESULT XuiOfficialMatch::CreateInstance( HXUIOBJ hObj )
{
	InitializeMembers();

	return S_OK;
}

//-----------------------------------------------------------------------------

bool XuiOfficialMatch::HandleInit( HXUIOBJ hObj )
{
	s_supportedMatches = MatchmakingConfig.GetSupportedMatchTypes();

	m_menu = hObj;

	XuiClass::ItemRef itemList[] =
	{
		{ &m_MatchTypeList,		"MatchTypeList" },
		{ &m_DescriptionText,	"DescriptionText" },
	};
	Xui.FindChildren(m_menu, itemList, countof(itemList), NULL);

	XuiListInsertItems( m_MatchTypeList, 0, s_supportedMatches.size() );

	return false;	// keep passing Init event to anyone else who cares
}

//-----------------------------------------------------------------------------

void XuiOfficialMatch::HandleDestroy( HXUIOBJ hObj )
{
	//###stefan $REVIEW access violation later on in Xui call chain in some cases if you do this?
	//InitializeMembers();
}

//-----------------------------------------------------------------------------

bool XuiOfficialMatch::HandleSelectionChanged( HXUIOBJ hObj, int oldItem, int newItem )
{
	if( hObj == m_MatchTypeList )
	{
		if( newItem >= 0 && newItem < (int)s_supportedMatches.size() )
		{
			MatchType type = s_supportedMatches[ newItem ];
			for( int i = 0; i < countof(s_matchTypes); i++ )
			{
				if( s_matchTypes[i].m_type == type )
				{
					DWORD description_id = s_matchTypes[i].m_descriptionText;
					const WCHAR *description = StringTable::Lookup( description_id );
					m_DescriptionText.SetText( description );
					break;
				}
			}
		}
		else
		{
			m_DescriptionText.SetText( "" );
		}
	}
	return false;
}

//-----------------------------------------------------------------------------

extern bool ShowLiveBlocked( BYTE controller_index );
extern bool ShowMultiplayerBlocked( BYTE controller_index );

bool XuiOfficialMatch::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	bool press_handled = false;
	
	if( hObj == m_MatchTypeList )
	{
		if( ShowLiveBlocked( controller_index ))
		{
			// failed
		}
		else if (ShowMultiplayerBlocked( controller_index ))
		{
			// failed
		}
		else
		{
			int selected = XuiListGetCurSel( m_MatchTypeList, NULL );
			if( selected >= 0 && selected < (int)s_supportedMatches.size() )
			{
				MatchType type = s_supportedMatches[ selected ];

				// See if we're trying to bring a group from a private game
				// into matchmaking
				BYTE lobby_owner = controller_index;
				bool too_many_players = false;
				if( Global.GetActiveMode()->GetClassId() == LobbyMode::StaticClassId() )
				{
					// If we're already in a lobby, make the same user own the
					// matchmaking lobby
					lobby_owner = LobbyMode::GetUserIndex();
					if( type != MatchType::Any )
					{
						int max_players = Matchmaking.GetNumPlayersForMatchType( type );
						int num_humans = PlayerManager.NumHumanPlayers();
						too_many_players = (num_humans > max_players);
					}
				}

				if( too_many_players )
				{
					DisplayAlertDialog(
						controller_index,
						NULL,
						AlertDialogStyle::OK,
						IDS_ALERT_TOO_MANY_PLAYERS_FOR_MATCHMAKING_MESSAGE);
				}
				else
				{
					LobbyMode::SetUserIndex( lobby_owner );
					Global.ChangeGameMode( LobbyMode::StaticClassId() );

					bool ranked_match = false;
					Matchmaking.Start( lobby_owner, type, ranked_match );
					NavBackOneScene(hObj, controller_index);
				}
				press_handled = true;
			}
		}
	}

	return press_handled;
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void XuiOfficialMatch::InitializeMembers()
{
	m_menu = NULL;

	m_MatchTypeList = NULL;

	m_DescriptionText = NULL;
}
