#include "stdafx.h"
#include "XuiTitleSafeAdjust.h"
#include "XuiTitleSafeArea.h"

#include "Util\Functor.h"
#include "Util\Timing.h"

const short FULL_THROTTLE = 20000; //the limit before assuming the stick is fully pressed
const int FULL_SPEED = 2;

// If these values change, make sure to update ProfileSettings::Validate()
static const int MIN_TITLE_SAFE_VALUE = 0;
static const int MAX_TITLE_SAFE_VALUE = 100;

XuiTitleSafeAdjust::XuiTitleSafeAdjust() : CustomXuiClass( L"TitleSafeAdjust", XUI_CLASS_SCENE )
{
	
}

XuiTitleSafeAdjust::~XuiTitleSafeAdjust()
{
	//nothing for d'tor to do
}

void XuiTitleSafeAdjust::InitializeMembers()
{
	m_root = NULL;
	m_dpadUpButton = NULL;
	m_dpadDownButton = NULL;
	m_dpadLeftButton = NULL;
	m_dpadRightButton = NULL;
	m_backButton = NULL;

	m_width = -1;
	m_height = -1;

	m_userIndex = XUSER_INDEX_ANY;
}

//-----------------------------------------------------------------------------

bool XuiTitleSafeAdjust::HandleInit(HXUIOBJ hObj)
{
	InitializeMembers();
	GetUpdateEventSource().Request( GetUpdateFunctor() );

	// Use profile title safe area settings while the adjust screen is up
	XuiTitleSafeArea::UseCustomTitleSafeArea( true );

	XuiClass::ItemRef items[] =
	{
		{ &m_dpadUpButton		, "dpad_up" },
		{ &m_dpadDownButton		, "dpad_down" },
		{ &m_dpadLeftButton		, "dpad_left" },
		{ &m_dpadRightButton	, "dpad_right" },
		{ &m_backButton			, "backButton" },
	};

	m_root = hObj;
	Xui.FindChildren( m_root, items, countof(items) );

	m_width = -1;
	m_height = -1;

	UserManager.UserChanged.Request( SignInFunction() );

	return false;
}

void XuiTitleSafeAdjust::HandleDestroy(HXUIOBJ hObj)
{
	// Turns of using profile title safe area settings when exiting adjustment screen
	XuiTitleSafeArea::UseCustomTitleSafeArea( false );

	UserData *data = UserManager.GetUser( m_userIndex );
	if( data )
	{
		if (data->IsSignedIn())
		{
			TitleProfileSettings *settings = data->GetProfileSettings();
			if( settings )
			{
				settings->Save();
			}
		}
	}

	GetUpdateEventSource().Cancel( GetUpdateFunctor() );

	UserManager.UserChanged.Cancel( SignInFunction() );
}

//-----------------------------------------------------------------------------

void XuiTitleSafeAdjust::OnUpdate()
{
	bool dirty = false;
	if( m_userIndex >= 0 && m_userIndex < 4 )
	{
		ATG::GAMEPAD *pad = ATG::Input::GetPad( m_userIndex );
		if( pad )
		{
			short thresh = XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE;
			int modx, mody;
					
			modx = abs(pad->sThumbLX) > FULL_THROTTLE ? FULL_SPEED : 1;
			mody = abs(pad->sThumbLY) > FULL_THROTTLE ? FULL_SPEED : 1;

			if( pad->sThumbLX > thresh ) // push right on stick
			{
				m_width = Math::Clamp<int>(m_width+modx, MIN_TITLE_SAFE_VALUE, MAX_TITLE_SAFE_VALUE );
				dirty = true;
			}
			else if( pad->sThumbLX < -thresh ) // push left on stick
			{
				m_width = Math::Clamp<int>(m_width-modx, MIN_TITLE_SAFE_VALUE, MAX_TITLE_SAFE_VALUE );
				dirty = true;
			}

			if( pad->sThumbLY > thresh ) // push up on stick
			{
				m_height = Math::Clamp<int>(m_height+mody, MIN_TITLE_SAFE_VALUE, MAX_TITLE_SAFE_VALUE );
				dirty = true;
			}
			else if( pad->sThumbLY < -thresh ) // push down on stick
			{
				m_height = Math::Clamp<int>(m_height-mody, MIN_TITLE_SAFE_VALUE, MAX_TITLE_SAFE_VALUE );
				dirty = true;
			}
		}

		if( dirty )
		{
			UpdateTitleSafe();
		}
	}
}

//-----------------------------------------------------------------------------

static const int deltaSpeed = 5; //the speed at which the dpad changes the title safe

bool XuiTitleSafeAdjust::HandlePress(HXUIOBJ hObj, BYTE controller_index)
{
	ASSERT( controller_index == m_userIndex );
	bool bHandled = false;

	if( hObj == m_dpadUpButton )
	{
		m_height = Math::Clamp<int>(m_height+deltaSpeed, MIN_TITLE_SAFE_VALUE, MAX_TITLE_SAFE_VALUE );
		bHandled = true;
	}
	else if( hObj == m_dpadDownButton )
	{
		m_height = Math::Clamp<int>(m_height-deltaSpeed, MIN_TITLE_SAFE_VALUE, MAX_TITLE_SAFE_VALUE );
		bHandled = true;
	}
	else if( hObj == m_dpadLeftButton )
	{
		m_width = Math::Clamp<int>(m_width-deltaSpeed, MIN_TITLE_SAFE_VALUE, MAX_TITLE_SAFE_VALUE );
		bHandled = true;
	}
	else if( hObj == m_dpadRightButton )
	{
		m_width = Math::Clamp<int>(m_width+deltaSpeed, MIN_TITLE_SAFE_VALUE, MAX_TITLE_SAFE_VALUE );
		bHandled = true;
	}
	else if( hObj == m_backButton )
	{
		HXUIOBJ back = XuiSceneGetBackScene( m_root );
		if( back )
		{
			XuiSceneNavigateBack( m_root, back, XUSER_INDEX_ANY );
		}
		else
		{
			XuiDestroyObject( m_root );
		}
		bHandled = true;
	}

	UpdateTitleSafe();
	return bHandled;
}

//-----------------------------------------------------------------------------

bool XuiTitleSafeAdjust::OnSetFocus(XUIMessageSetFocus* msg)
{
	bool bHandled = false;
	if( m_height < 0 || m_width < 0 )
	{
		BYTE userIndex = msg->UserIndex;
		UserData *data = UserManager.GetUser( userIndex );
		if( data )
		{
			TitleProfileSettings *settings = data->GetProfileSettings();
			if( settings )
			{
				const ProfileSettings &psettings = settings->GetProfileSettings();
				m_height = psettings.TitleSafeHeight;
				m_width = psettings.TitleSafeWidth;
				Config.TitleSafeWidthPercent = m_width;
				Config.TitleSafeHeightPercent = m_height;
				Xui.Signal( Signal::TitleSafeAreaChanged() );
				m_userIndex = userIndex;
			}
		}
		bHandled = true;
	}

	return bHandled;
}

void XuiTitleSafeAdjust::UpdateTitleSafe()
{
	UserData *userData = UserManager.GetUser( m_userIndex );
	if( userData )
	{
		TitleProfileSettings *settings = userData->GetProfileSettings();
		if( settings )
		{
			settings->ChangeTitleSafeArea( m_width, m_height );
			Config.TitleSafeWidthPercent = m_width;
			Config.TitleSafeHeightPercent = m_height;
			Xui.Signal( Signal::TitleSafeAreaChanged() );
		}
	}
}

//-----------------------------------------------------------------------------

extern DWORD GetFocusUser();

void XuiTitleSafeAdjust::OnSignInChanged( BaseSignal* data )
{
	ASSERT( data->GetClassId() == SignInEventSignal::StaticClassId() );
	SignInEventSignal* signal = static_cast<SignInEventSignal*>(data);

	// If user signs out or is disconnected from LIVE, return to title menu
	if (signal->IsSignOut())
	{
		DWORD user = GetFocusUser();
		if (user == XUSER_INDEX_ANY || user == signal->m_controllerId)
		{
			if (!Xui.IsAlertQueued())
			{
				DisplayAlertDialog(
					XUSER_INDEX_ANY,
					NULL,
					AlertDialogStyle::OK,
					IDS_SIGNED_OUT_WHILE_IN_MENU );
			}

			// Navigate back to main menu
			if (!Global.IsChangingModes())
			{
				Global.ResetMode();
			}
		}
	}
}
