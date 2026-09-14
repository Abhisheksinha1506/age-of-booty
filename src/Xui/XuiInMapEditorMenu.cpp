#include "stdafx.h"
#include "XuiInMapEditorMenu.h"

#include "Modes\MapEditorMode.h"
#include "Util\LicenseManager.h"

XuiInMapEditorMenu::XuiInMapEditorMenu() : CustomXuiClass( L"MapEditorMenu", XUI_CLASS_SCENE )
{
	InitializeMembers();
}

XuiInMapEditorMenu::~XuiInMapEditorMenu()
{
	//nothing for d'tor to do
}

HRESULT XuiInMapEditorMenu::CreateInstance(HXUIOBJ obj)
{
	if( m_root != NULL )
	{
		ERROR("XuiInMapEditorMenu is a singleton, cannot create a second instance.\n");
		return E_FAIL;
	}
	else if( MapEditorMode::Instance == NULL )
	{
		ERROR("XuiInMapEditorMenu cannot exist without a MapEditorMode instance.\n");
		return E_FAIL;
	}

	return S_OK;
}

bool XuiInMapEditorMenu::HandleInit( HXUIOBJ hObj )
{
	InitializeMembers();
	m_root = hObj;

	XuiClass::ItemRef itemList[] =
	{
		{ &m_saveMapButton, "saveMapButton" },
		{ &m_saveMapAsButton, "saveMapAsButton" },
		{ &m_loadMapButton, "loadMapButton" },
		{ &m_mainMenuButton, "mainMenuButton" },
		{ &m_backButton, "backButton" },
		{ &m_resizeMapButton, "resizeMapButton" },
		{ &m_deviceSelectButton, "deviceSelectButton" },
	};

	Xui.FindChildren( m_root, itemList, countof(itemList));

	if( MapEditorMode::Instance->IsSaveEnabled() )
	{
		m_saveMapButton.SetVisible( true );
		XuiElementSetFocus( m_saveMapAsButton );
	}
	else
	{
		m_saveMapButton.SetVisible( false );
		XuiElementSetFocus( m_saveMapButton );
	}

	MapEditorMode::Instance->ActivateMenu();
	return false; //pass this message down to anyone interested
}

bool XuiInMapEditorMenu::HandlePress(HXUIOBJ hObj, BYTE controller_index)
{
	if( hObj == m_backButton )
	{
		XuiDestroyObject( m_root );
		m_root = NULL;
	}
	if( hObj == m_mainMenuButton )
	{
		MapEditorMode::Instance->OnQuit();
		XuiDestroyObject( m_root );
		m_root = NULL;
	}
	else if( hObj == m_saveMapButton )
	{
		if (LicenseManager.GameIsFullVersion())
		{
			// Only allow saving in full version
			MapEditorMode::Instance->OnSave();
			XuiDestroyObject( m_root );
			m_root = NULL;
		}
		else // Game is trial version
		{
			// Show upsell message in trial
			LicenseManager.DisplayTrySaveMapTrialDialog( controller_index, m_root );
		}
	}
	else if( hObj == m_saveMapAsButton )
	{
		if (LicenseManager.GameIsFullVersion())
		{
			// Only allow saving in full version
			MapEditorMode::Instance->OnSaveAs();
			XuiDestroyObject( m_root );
			m_root = NULL;
		}
		else // Game is trial version
		{
			// Show upsell message in trial
			LicenseManager.DisplayTrySaveMapTrialDialog( controller_index, m_root );
		}
	}
	else if( hObj == m_resizeMapButton )
	{
		HXUIOBJ resizeDiag = Xui.SceneCreate( "MapSize.xur", PlayerId::Invalid );
		bool bStayVisible = true;
		XuiSceneNavigateForward( Xui.GetLayer(2), bStayVisible, resizeDiag, MapEditorMode::GetUserIndex() );
		XuiDestroyObject( m_root );
		m_root = NULL;
	}
	else if( hObj == m_loadMapButton )
	{
		MapEditorMode::Instance->LaunchMapBrowser();
		XuiDestroyObject( m_root );
		m_root = NULL;
	}
#if 0 // unused feature
	else if( hObj == m_shareMapButton )
	{
		MapEditorMode::Instance->OnSaveShareButton();
		XuiDestroyObject( m_root );
		m_root = NULL;
	}
	else if( hObj == m_loadSharedMapButton )
	{
		MapEditorMode::Instance->OnLoadShareButton();
		XuiDestroyObject( m_root );
		m_root = NULL;
	}
#endif
	else if( hObj == m_deviceSelectButton )
	{
		bool forceShow = true;
		UserManager.RequestDevice( controller_index, forceShow );
	}
	return false;
}

void XuiInMapEditorMenu::HandleDestroy( HXUIOBJ hObj )
{
	MapEditorMode::Instance->DeactivateMenu();
	InitializeMembers();
}

void XuiInMapEditorMenu::InitializeMembers()
{
	m_root = NULL;
	m_saveMapButton = NULL;
	m_saveMapAsButton = NULL;
	m_loadMapButton = NULL;
	m_mainMenuButton = NULL;
	m_backButton = NULL;
	m_resizeMapButton = NULL;
}
