#include "stdafx.h"
#include "XuiTownSetting.h"

#include "Modes\MapEditorMode.h"
#include "UI\StringTable.h"

XuiTownSetting::XuiTownSetting(): CustomXuiClass( L"XuiEditorTownSettings", XUI_CLASS_SCENE )
{

}

XuiTownSetting::~XuiTownSetting()
{

}

HRESULT XuiTownSetting::CreateInstance( HXUIOBJ hObj )
{
	if( MapEditorMode::Instance == NULL )
	{
		ERROR( "XuiTownSetting cannot exist without a MapEditorMode instance.\n");
		return E_FAIL;
	}

	InitializeMembers();
	return S_OK;
	
}

void XuiTownSetting::HandleDestroy( HXUIOBJ hObj )
{
	InitializeMembers();
	MapEditorMode::Instance->DeactivateMenu();
}

bool XuiTownSetting::HandleInit( HXUIOBJ hObj, void* data )
{
	m_rootObj = hObj;
	XuiClass::ItemRef items[] =
	{
		{ &m_renameTownButton, "renameTownButton" },
		{ &m_townUpgradeSlider, "townUpgradeSlider" },
		{ &m_townUpgradeText, "townUpgradeText" },
	};

	Xui.FindChildren( m_rootObj, items, countof(items), NULL);

	if( data != NULL )
	{
		m_buildingFacet = static_cast<BuildingFacet*>(data);
	}

	GetValues();
	MapEditorMode::Instance->ActivateMenu();
	return false;
}

bool XuiTownSetting::HandleValueChanged(HXUIOBJ hObj, int value )
{
	SetValues();		
	return true;
}

void XuiTownSetting::GetValues()
{
	MapEditorMode *mode = MapEditorMode::Instance;
	if( mode )
	{
		Point hexPos = mode->GetCamera()->GetCursorHexPos();
		if( m_buildingFacet )
		{
			TownUpgrade::Enum currentLevel = m_buildingFacet->GetUpgradeLevel();
			m_townUpgradeSlider.SetValue( currentLevel );
		}
	}
}

void XuiTownSetting::SetValues()
{
	if( m_rootObj != NULL )
	{
		int newUpgrade = m_townUpgradeSlider.GetValue();
		switch( newUpgrade )
		{
		case 0: m_result = TownUpgrade::Plundered; break;
		case 1: m_result = TownUpgrade::Zero; break;
		case 2: m_result = TownUpgrade::Upgrade1; break;
		case 3: m_result = TownUpgrade::Upgrade2; break;
		default: 
			{
				Debug::Print( "Unknown slider setting?\n");
				m_result = TownUpgrade::Upgrade1; 
				break;
			}
		}		

		char upgradeTextId[MAX_DISPLAYNAME_LENGTH];
		sprintf( upgradeTextId, "IDS_TownUpgrade%d", newUpgrade );
		const WCHAR *text = StringTable::LookupId( upgradeTextId );
		m_townUpgradeText.SetText( text );

		if( m_buildingFacet )
		{
			m_buildingFacet->SetUpgradeLevel( m_result );
			CombatFacet *combatFacet = m_buildingFacet->GetParent()->GetFacet<CombatFacet>();
			if( combatFacet )
			{
				combatFacet->SetHealth( combatFacet->GetMaxHealth() );
			}
		}
	}
}

bool XuiTownSetting::HandlePress(HXUIOBJ hObj, BYTE controller_index)
{

	if( hObj == m_renameTownButton )
	{
		HXUIOBJ m_chooseTownName = Xui.SceneCreate( "ChooseTownName.xur", PlayerId::Invalid, (void*)m_buildingFacet );
		bool stayVisible = true;
		XuiSceneNavigateForward( m_rootObj, stayVisible, m_chooseTownName, MapEditorMode::GetUserIndex() );
	}
	else
	{
		XuiDestroyObject( m_rootObj );
		m_rootObj = NULL;
	}

	return false; //handle this button press, don't pass it on 
	//(because we'll be destroying ourselves after this)
}

void XuiTownSetting::InitializeMembers()
{
	m_renameTownButton = NULL;
	m_townUpgradeSlider = NULL;
	m_townUpgradeText = NULL;
	m_rootObj = NULL;

	m_buildingFacet = NULL;
}