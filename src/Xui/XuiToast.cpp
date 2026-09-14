//-----------------------------------------------------------------------------
// Draws a notification for player events
//
// MiniStats.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiToast.h"
#include "Player\PlayerManager.h"
#include "Modes\GameMode.h"
#include "Modes\PlayMode.h"
#include "UI\StringTable.h"

struct ToastPanel
{
	HXUIOBJ m_panel;
	XuiStateObject m_toastMessage;
	bool m_shown;

	ToastPanel()
	{
		m_panel = NULL;
		m_shown = false;
	}

	~ToastPanel()
	{
		XuiDestroyObject( m_panel );
	}

	bool Create( const WCHAR* message )
	{
		if( m_panel == NULL )
		{
			m_panel = Xui.SceneCreate( "Toast.xur", PlayerId::Invalid );
		}

		FindItems();

		if ( m_toastMessage != NULL )
		{
			m_toastMessage.SetText( message );

			return true;
		}

		return false;
	}

	void Destroy()
	{
		if( m_panel != NULL )
		{
			XuiElementSetShow( m_panel, false );
			m_shown = false;
		}
	}

	void Show()
	{
		if (!m_shown)
		{
			XuiElementSetShow( m_panel, true );
			XuiSceneNavigateFirst( Xui.GetCanvas(), m_panel, XUSER_INDEX_NONE );
			m_shown = true;
		}
	}

	void FindItems()
	{
		XuiClass::ItemRef itemList[] =
		{
			{ &m_toastMessage,				"ToastMessage" },
		};
		Xui.FindChildren( m_panel, itemList, countof(itemList) );
	}
};

ToastMessage::ToastMessage( const wchar_t* message ):
m_message( NULL )
{
	ASSERT( message );

	m_message = new wchar_t[wcslen(message) + 1];

	wcscpy(m_message, message);
}

ToastMessage::~ToastMessage()
{
	delete [] m_message;
}

const wchar_t* ToastMessage::GetMessage()
{
	return m_message;
}

//-----------------------------------------------------------------------------
XuiToast* XuiToast::m_Instance = 0;

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

XuiToast::XuiToast()
: CustomXuiClass(L"XuiToast", XUI_CLASS_SCENE)
{
	ASSERT(m_Instance == NULL);
	m_Instance = this;

	InitializeMembers();

	FunctorSignal<XuiToast> player_func(this, &XuiToast::OnPlayerEvent);
	PlayerEvents.Request( player_func );

	Xui.UpdateSource.Request( UpdateFunctor() );
}

XuiToast::~XuiToast()
{
	ASSERT(m_Instance == this);

	Xui.UpdateSource.Cancel( UpdateFunctor() );

	// Cancel player events
	FunctorSignal<XuiToast> player_func(this, &XuiToast::OnPlayerEvent);
	PlayerEvents.Cancel( player_func );
}

XuiToast* XuiToast::GetSingletonPtr()
{
	return m_Instance;
}

void XuiToast::ShowToast( const WCHAR* message )
{
	m_Instance->m_toastMessageQueue.push( new ToastMessage( message ) );
}

HRESULT XuiToast::CreateInstance( HXUIOBJ hObj )
{
	return S_OK;
}

HRESULT XuiToast::DestroyInstance()
{
	InitializeMembers();
	return S_OK;
}

bool XuiToast::HandleInit( HXUIOBJ hObj )
{
	return false;	// keep passing Init event to anyone else who cares
}

void XuiToast::OnUpdate()
{
	if(0 < m_toastMessageQueue.size() && m_toastMessageExpired)
	{
		if ( m_currentToastPanel == NULL )
		{
			m_currentToastPanel = new ToastPanel();
		}
		else
		{
			m_currentToastPanel->Destroy();
		}

		ToastMessage* topMessage = m_toastMessageQueue.front();

		m_currentToastPanel->Create( topMessage->GetMessage() );

		m_currentToastPanel->Show();

		m_toastMessageQueue.pop();
		delete topMessage;

		m_toastMessageTime = 0.0f;
		m_toastMessageExpired = false;
	}

	if( ( !m_toastMessageExpired ) && ( m_currentToastPanel != NULL ) )
	{
		m_toastMessageTime += Global.GetDT();

		if( Config.ToastExpireTime < m_toastMessageTime )
		{
			m_toastMessageExpired = true;
			m_currentToastPanel->Destroy();
		}
	}
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------

void XuiToast::InitializeMembers()
{
	m_currentToastPanel = NULL;
	m_toastMessageTime = 0.0f;
	m_toastMessageExpired = true;
}

//-----------------------------------------------------------------------------
// Called whenever players join or leave.
void XuiToast::OnPlayerEvent( BaseSignal *data )
{
	BaseSignal &sig = *(BaseSignal*)data;
	if( sig.GetClassId() == PlayerEventSignal::StaticClassId() )
	{
		PlayerEventSignal& pev = *(PlayerEventSignal*)data;
		PlayerId pid = pev.m_playerId;
		if( pev.IsAdd() )
		{
		}
		else if( pev.IsRemove() )
		{
			GameMode* currentMode = Global.GetActiveMode();
			if( currentMode != NULL && currentMode->GetClassId() == PlayMode::StaticClassId() )
			{
				Player* foundPlayer = PlayerManager.FindPlayer( pid );
				if( foundPlayer != NULL )
				{
					// only show toast for remote players leaving the game.
					if( !foundPlayer->IsLocal() )
					{
						const WCHAR* gamerTag = foundPlayer->GetGamerTag();

						const WCHAR* localizedMessage = StringTable::Lookup( IDS_INGAMETOAST_PLAYER_LEFT_GAME );

						WCHAR buffer[128];
						swprintf_s( buffer, localizedMessage, gamerTag );

						ShowToast( buffer );
					}
				}
				else
				{
					ShowToast( StringTable::Lookup( IDS_INGAMETOAST_UNKNOWN_PLAYER_LEFT_GAME ) );
				}
			}
		}
	}
}