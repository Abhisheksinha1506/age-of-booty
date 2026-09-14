#include "stdafx.h"
#include "XuiVolumeControl.h"
#include "Player\Adventure.h"
#include "ATG\AtgApp.h"

XuiVolumeControl::XuiVolumeControl() : CustomXuiClass( L"XuiSetVolume", XUI_CLASS_SCENE )
{
	m_range = 0;
}

bool XuiVolumeControl::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	bool bHandled = false;
	if( hObj == m_backButton )
	{
		UserData *data = UserManager.GetUser( controller_index );
		if( data )
		{
			TitleProfileSettings *settings = data->GetProfileSettings();
			if( settings )
			{
				settings->SetVolume( Audio.Instance.GetVolume() );
#ifndef GAMESPY_BETA_BUILD
				//settings->Save();
#endif
			}
		}
		bHandled = true;
		HXUIOBJ backScene = XuiSceneGetBackScene( m_root );
		if( backScene )
		{
			XuiSceneNavigateBack( m_root, backScene, controller_index );
		}
		else
		{
			XuiDestroyObject( m_root );
		}
	}
	/*
	else if ( m_640x480Button && hObj == m_640x480Button )
	{
		if ( m_CheckedButton != m_640x480Button )
		{
			XuiCheckboxSetCheck( hObj, true );
			XuiCheckboxSetCheck( m_800x600Button, false );
			XuiCheckboxSetCheck( m_1024x768Button, false );
			XuiCheckboxSetCheck( m_1280x720Button, false );
			XuiCheckboxSetCheck( m_1152x720Button, false );

			m_CheckedButton = m_640x480Button;
			gApp->SwitchRes( 640, 480 );
		}
	}
	*/
	else if ( m_800x600Button && hObj == m_800x600Button )
	{
		if ( m_CheckedButton != m_800x600Button )
		{
			XuiCheckboxSetCheck( hObj, true );
			//XuiCheckboxSetCheck( m_640x480Button, false );
			XuiCheckboxSetCheck( m_1024x768Button, false );
			XuiCheckboxSetCheck( m_1280x720Button, false );
			XuiCheckboxSetCheck( m_1152x720Button, false );

			m_CheckedButton = m_800x600Button;
			gApp->SwitchRes( 800, 600 );
		}
	}
	else if ( m_1024x768Button && hObj == m_1024x768Button )
	{
		if ( m_CheckedButton != m_1024x768Button )
		{
			XuiCheckboxSetCheck( hObj, true );
			//XuiCheckboxSetCheck( m_640x480Button, false );
			XuiCheckboxSetCheck( m_800x600Button, false );
			XuiCheckboxSetCheck( m_1280x720Button, false );
			XuiCheckboxSetCheck( m_1152x720Button, false );

			m_CheckedButton = m_1024x768Button;
			gApp->SwitchRes( 1024, 768 );
		}
	}
	else if ( m_1280x720Button && hObj == m_1280x720Button )
	{
		if ( m_CheckedButton != m_1280x720Button )
		{
			XuiCheckboxSetCheck( hObj, true );
			//XuiCheckboxSetCheck( m_640x480Button, false );
			XuiCheckboxSetCheck( m_800x600Button, false );
			XuiCheckboxSetCheck( m_1024x768Button, false );
			XuiCheckboxSetCheck( m_1152x720Button, false );

			m_CheckedButton = m_1280x720Button;
			gApp->SwitchRes( 1280, 720 );
		}
	}
	else if ( m_1152x720Button && hObj == m_1152x720Button )
	{
		if ( m_CheckedButton != m_1152x720Button )
		{
			XuiCheckboxSetCheck( hObj, true );
			//XuiCheckboxSetCheck( m_640x480Button, false );
			XuiCheckboxSetCheck( m_800x600Button, false );
			XuiCheckboxSetCheck( m_1280x720Button, false );
			XuiCheckboxSetCheck( m_1024x768Button, false );

			m_CheckedButton = m_1152x720Button;
			gApp->SwitchRes( 1152, 720 );
		}
	}
	else if ( m_fullScreenButton && hObj == m_fullScreenButton )
	{
		XuiCheckboxSetCheck( m_fullScreenButton, !ATG::Application::m_Fullscreen );
		gApp->ToggleFullscreen();
	}
	else if ( m_lowDetailButton && hObj == m_lowDetailButton )
	{
		XuiCheckboxSetCheck( m_lowDetailButton, !ATG::Application::m_LowDetail );
		gApp->ToggleLowDetail();
	}

	return bHandled;
}

//-----------------------------------------------------------------------------

bool XuiVolumeControl::HandleInit( HXUIOBJ hObj , void* input )
{
	m_root = hObj;
	XuiClass::ItemRef items[] = 
	{
		{ &m_volumeSlider, "volumeSlider" },
		{ &m_lowDetailButton, "lowDetailCheckbox" },
		{ &m_backButton, "backButton" },
		//{ &m_640x480Button, "640x480Checkbox" },
		{ &m_800x600Button, "800x600Checkbox" },
		{ &m_1024x768Button, "1024x768Checkbox" },
		{ &m_1280x720Button, "1280x720Checkbox" },
		{ &m_1152x720Button, "1152x720Checkbox" },
		{ &m_fullScreenButton, "fullScreenCheckbox" }
	};

	Xui.FindChildren(m_root, items, countof(items) );

	float volume = -1.0f;

	// Hack to allow Set Volume NavButton work in adventure pause screen
	BYTE temp_user_index = XUSER_INDEX_NONE;
	if ((input == NULL) && Game.IsAdventure() && (PlayerManager.NumHumanPlayers() == 1))
	{
		for (int i = 0; i < XUSER_MAX_COUNT; i++)
		{
			Player *player = PlayerManager.FindPlayerByControllerIndex(i);
			if (player != NULL)
			{
				temp_user_index = i;
				input = (void*)&temp_user_index;
				break;
			}
		}
	}

	if( input )
	{
		BYTE m_userIndex = *(BYTE*)input;
		UserData *data = UserManager.GetUser( m_userIndex );
		if( data )
		{
			TitleProfileSettings *settings = data->GetProfileSettings();
			if( settings )
			{
				volume = settings->GetVolume();
			}
		}
	}

	// Volume won't get set if we are in split screen and not the lobby owner
	if( volume == -1.0f )
	{
		volume = Audio.Instance.GetVolume();
	}

	// maybe should hardcode 0 for min and 100 for max values of volume slider
	// RangeMin and RangeMax should be defined in SetGameVolume.xui
	XuiSliderSetRange( m_volumeSlider, 0, 100 );

	int min, max = 0;
	XuiSliderGetRange( m_volumeSlider, &min, &max );
	HRESULT sync = XuiElementSyncVisual( m_volumeSlider );
	m_range = max-min;
	XuiSliderSetValue( m_volumeSlider, (int)(min+volume*m_range) );



	// figure out which resolution we are in
	int dx, dy;
	int tx, ty;
	int button = 0;

	tx = ATG::g_BackBufferWidth - 800;
	ty = ATG::g_BackBufferHeight - 600;

	dx = abs(tx);
	dy = abs(ty);

	tx = abs(ATG::g_BackBufferWidth - 1024);
	ty = abs(ATG::g_BackBufferHeight - 768);
	
	if ( tx <= dx && ty <= dy )
	{
		dx = tx;
		dy = ty;
		button = 1;
	}

	tx = abs(ATG::g_BackBufferWidth - 1280);
	ty = abs(ATG::g_BackBufferHeight - 720);
	
	if ( tx <= dx && ty <= dy )
	{
		dx = tx;
		dy = ty;
		button = 2;
	}

	tx = abs(ATG::g_BackBufferWidth - 1152);
	ty = abs(ATG::g_BackBufferHeight - 720);

	if ( tx <= dx && ty <= dy )
	{
		dx = tx;
		dy = ty;
		button = 3;
	}

	if ( m_800x600Button )
	{
		XuiCheckboxSetOnlyFlag( m_800x600Button, true );
	}

	if ( m_1024x768Button )
	{
		XuiCheckboxSetOnlyFlag( m_1024x768Button, true );
	}

	if ( m_1280x720Button )
	{
		XuiCheckboxSetOnlyFlag( m_1280x720Button, true );
	}

	if ( m_1152x720Button )
	{
		XuiCheckboxSetOnlyFlag( m_1152x720Button, true );
	}
		
	switch( button )
	{
		case 0:
			m_CheckedButton = m_800x600Button;
			XuiCheckboxSetCheck( m_800x600Button, true );
			XuiCheckboxSetCheck( m_1024x768Button, false );
			XuiCheckboxSetCheck( m_1280x720Button, false );
			XuiCheckboxSetCheck( m_1152x720Button, false );
			break;
		case 1:
			m_CheckedButton = m_1024x768Button;
			XuiCheckboxSetCheck( m_800x600Button, false );
			XuiCheckboxSetCheck( m_1024x768Button, true );
			XuiCheckboxSetCheck( m_1280x720Button, false );
			XuiCheckboxSetCheck( m_1152x720Button, false );
			break;
		case 2:
			m_CheckedButton = m_1280x720Button;
			XuiCheckboxSetCheck( m_800x600Button, false );
			XuiCheckboxSetCheck( m_1024x768Button, false );
			XuiCheckboxSetCheck( m_1280x720Button, true );
			XuiCheckboxSetCheck( m_1152x720Button, false );
			break;
		case 3:
			m_CheckedButton = m_1152x720Button;
			XuiCheckboxSetCheck( m_800x600Button, false );
			XuiCheckboxSetCheck( m_1024x768Button, false );
			XuiCheckboxSetCheck( m_1280x720Button, false );
			XuiCheckboxSetCheck( m_1152x720Button, true );
			break;
		default:
			break;
	};

	XuiCheckboxSetCheck( m_fullScreenButton, ATG::Application::m_Fullscreen );

	XuiCheckboxSetCheck( m_lowDetailButton, ATG::Application::m_LowDetail );

	UserManager.UserChanged.Request( SignInFunction() );

	return false;
}

//-----------------------------------------------------------------------------

void XuiVolumeControl::HandleDestroy( HXUIOBJ hObj )
{
	UserManager.UserChanged.Cancel( SignInFunction() );
}

//-----------------------------------------------------------------------------

extern DWORD GetFocusUser();

void XuiVolumeControl::OnSignInChanged( BaseSignal* data )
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

//-----------------------------------------------------------------------------

bool XuiVolumeControl::HandleValueChanged( HXUIOBJ hObj, int value )
{
	
	int min = 0;
	int max = 0;
	XuiSliderGetRange( m_volumeSlider, &min, &max );
	m_range = max-min;
	float volume = 1.0f;
	if( m_range > 0 )
	{		
		volume = float(value-min) / (m_range);
	}
	Audio.Instance.SetVolume( volume );
	return true;
}