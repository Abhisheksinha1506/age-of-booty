//-----------------------------------------------------------------------------
// Implements our map selection list
//
// WinConditions.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "Xui\XuiGameOptions.h"
#include "Xui\CustomXuiDialog.h"
#include "Xui\XuiDescriptionScene.h"
#include "Network\NetSession.h"

#include "Modes\MapEditorMode.h"
#include "World\World.h"

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------

//#include <xuiapp.h> // CXuiListImpl

static XuiObjectDescriptionMap s_Descriptions;

class BaseOption : public CXuiListImpl
{
protected:

	void* m_settingPtr;
	int m_descriptionId;

public:

	BaseOption(void* setting, int description)
	{
		ASSERT(setting != NULL);
		m_settingPtr = setting;
		m_descriptionId = description;
	}

	virtual void LoadValue() = 0;
	virtual void StoreValue() = 0;

	HRESULT OnInit(XUIMessageInit *pInitData, BOOL &bHandled)
	{
		LoadValue();
		s_Descriptions[ m_hObj ] = m_descriptionId;
		return S_OK;
	}

	HRESULT OnDestroy(void)
	{
		//StoreValue();
		s_Descriptions.erase( m_hObj );
		return S_OK;
	}

	HRESULT OnKillFocus(HXUIOBJ hObjGettingFocus, BOOL& bHandled)
	{
		StoreValue();
		return S_OK;
	}

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_DESTROY(OnDestroy)
		XUI_ON_XM_KILL_FOCUS(OnKillFocus)
	XUI_END_MSG_MAP()
};

class SliderOption : public BaseOption
{
public:

	SliderOption(int* setting, int description) : BaseOption(setting,description)
	{
	}

	void LoadValue() // load settings into XUI object
	{
		//
		// call XuiElementSyncVisual to make the position and size of the element
		// match the position and size of the visual
		// this is necessary so that mouse press events are interpreted correctly
		// for the element
		// e.g. the user can grab the slider and drag the slider to change the value
		HRESULT sync = XuiElementSyncVisual( m_hObj );
		HRESULT ok = XuiSliderSetValue( m_hObj, *(int*)m_settingPtr );
		ASSERT(ok == 0);
	}
	void StoreValue() // store settings from XUI object
	{
		int value = 0;
		HRESULT ok = XuiSliderGetValue(m_hObj, &value);
		ASSERT(ok == 0);
		*(int*)m_settingPtr = value;
	}
};

class CheckerOption : public BaseOption
{
public:

	CheckerOption(bool* setting, int description) : BaseOption(setting,description)
	{
	}

	void LoadValue() // load settings into XUI object
	{
		BOOL value = *(bool*)m_settingPtr ? TRUE : FALSE;
		XuiCheckboxSetCheck( m_hObj, value );
	}
	void StoreValue() // store settings from XUI object
	{
		bool result = XuiCheckboxIsChecked( m_hObj ) ? true : false;
		*(bool*)m_settingPtr = result;
	}
};

//-----------------------------------------------------------------------------

class NavButtonDescriptionBase : public CXuiNavButtonImpl
{
protected:
	DWORD m_descriptionId;

public:
	NavButtonDescriptionBase(int description) { m_descriptionId = description; }

	HRESULT OnInit(XUIMessageInit *pInitData, BOOL &bHandled)
	{
		s_Descriptions[ m_hObj ] = m_descriptionId;
		return S_OK;
	}

	HRESULT OnDestroy(void)
	{
		s_Descriptions.erase( m_hObj );
		return S_OK;
	}

	HRESULT OnSetFocus(HXUIOBJ hObjLosingFocus, BOOL& bHandled)
	{
		XuiDescriptionScene::UpdateDescription( m_hObj );
		return S_OK;
	}

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_DESTROY(OnDestroy)
		XUI_ON_XM_SET_FOCUS(OnSetFocus)
	XUI_END_MSG_MAP()
};

#define OPTION_NAV_BUTTON(className, ids_description) \
	class className : public NavButtonDescriptionBase \
	{ \
	public: \
		XUI_IMPLEMENT_CLASS(className, L#className, XUI_CLASS_NAVBUTTON); \
		className() : NavButtonDescriptionBase(ids_description) {} \
	};

OPTION_NAV_BUTTON( QuickGuideNavButton, IDS_MenuItemDescriptionQuickGuideNavButton );
OPTION_NAV_BUTTON( GameControlsNavButton, IDS_MenuItemDescriptionGameControlsNavButton );
OPTION_NAV_BUTTON( ManualNavButton, IDS_MenuItemDescriptionManualNavButton );

OPTION_NAV_BUTTON( MapEditorControlsNavButton, IDS_MenuItemDescriptionMapEditorControlsNavButton );
OPTION_NAV_BUTTON( MapEditorGuideNavButton, IDS_MenuItemDescriptionMapEditorGuideNavButton );

OPTION_NAV_BUTTON( NavButtonLesson1, IDS_MenuItemDescriptionLesson1 );
OPTION_NAV_BUTTON( NavButtonLesson2, IDS_MenuItemDescriptionLesson2 );
OPTION_NAV_BUTTON( NavButtonLesson3, IDS_MenuItemDescriptionLesson3 );
OPTION_NAV_BUTTON( NavButtonLesson4, IDS_MenuItemDescriptionLesson4 );

//-----------------------------------------------------------------------------
// Xui buttons are implemented by CXuiControlImpl
class ButtonDescriptionBase : public CXuiControlImpl
{
protected:
	DWORD m_descriptionId;

public:
	ButtonDescriptionBase(int description) { m_descriptionId = description; }

	HRESULT OnInit(XUIMessageInit *pInitData, BOOL &bHandled)
	{
		s_Descriptions[ m_hObj ] = m_descriptionId;
		return S_OK;
	}

	HRESULT OnDestroy(void)
	{
		s_Descriptions.erase( m_hObj );
		return S_OK;
	}

	HRESULT OnSetFocus(HXUIOBJ hObjLosingFocus, BOOL& bHandled)
	{
		XuiDescriptionScene::UpdateDescription( m_hObj );
		return S_OK;
	}

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_DESTROY(OnDestroy)
		XUI_ON_XM_SET_FOCUS(OnSetFocus)
	XUI_END_MSG_MAP()
};

#define OPTION_BUTTON(className, ids_description) \
	class className : public ButtonDescriptionBase \
	{ \
	public: \
		XUI_IMPLEMENT_CLASS(className, L#className, XUI_CLASS_BUTTON); \
		className() : ButtonDescriptionBase(ids_description) {} \
	};

//-----------------------------------------------------------------------------


#include "XuiNotSignedIn.h"
#include "XuiMapEditorEula.h"
#include "Network\SignIn.h"

class MapEditorAgreementButton : public ButtonDescriptionBase
{
public:
	XUI_IMPLEMENT_CLASS(MapEditorAgreementButton, L"MapEditorAgreementButton", XUI_CLASS_BUTTON);
	MapEditorAgreementButton() : ButtonDescriptionBase(IDS_MenuItemDescriptionMapEditorAgreementButton) {}

	void __fastcall MapEditorAgreement(XuiDialogReturnStruct &returnData)
	{
		// nop
	}

	HRESULT OnPress(XUIMessagePress *pPressData, BOOL& bHandled)
	{
		BYTE controller_index = pPressData->UserIndex;
		HXUIOBJ root = m_hObj;
		HXUIOBJ parent = NULL;
		do
		{
			LPCWSTR pszId = NULL;
			XuiElementGetParent( root, &parent );
			if (parent != NULL)
			{
				XuiElementGetId( parent, &pszId );
				if( wstrcmp(pszId, L"RootScene") == 0 )
				{
					parent = NULL;
				}
				else
				{
					root = parent;
				}
			}
		} while( parent != NULL );

		if( SignIn.IsSignedIn( controller_index ) )
		{
			XuiDialogInputStruct input;
			input.m_callback = Functor1<MapEditorAgreementButton,XuiDialogReturnStruct&>(this, &MapEditorAgreementButton::MapEditorAgreement);
			Xui.DisplayDialog( kMapEditorEulaDialogResourceName, PlayerId::Invalid, &input, root, controller_index );
		}
		else
		{
			XuiDialogInputStruct input;
			input.m_callback = Functor1<MapEditorAgreementButton,XuiDialogReturnStruct&>(this, &MapEditorAgreementButton::MapEditorAgreement);
			Xui.DisplayDialog( kSignInDialogResourceName, PlayerId::Invalid, &input, root, controller_index );
		}
		return S_OK;
	}

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_PRESS(OnPress)
	XUI_END_MSG_MAP()
};

//-----------------------------------------------------------------------------

#define OPTION_SLIDER(className, setting, ids_description) \
	class className : public SliderOption \
	{ \
	public: \
		XUI_IMPLEMENT_CLASS(className, L#className, XUI_CLASS_SLIDER); \
		className() : SliderOption( &setting, ids_description) {} \
	};

OPTION_SLIDER( TimeLimitOption, Game.Settings.TimeLimit, IDS_MenuItemDescriptionTimeLimitSlider );

class BackgroundSkyOption : public SliderOption
{
public:
	XUI_IMPLEMENT_CLASS(BackgroundSkyOption, L"BackgroundSkyOption", XUI_CLASS_SLIDER);
	BackgroundSkyOption() : SliderOption( &Game.Settings.SkyIndex, IDS_MenuItemDescriptionBackgroundSkySlider ) {}

	HRESULT OnRender(XUIMessageRender* data, BOOL& handled)
	{
		int value = Game.Settings.SkyIndex;
		HRESULT hr = XuiSliderGetValue(m_hObj, &value);
		ASSERT( hr == S_OK );
		Game.Settings.SkyIndex = value;
		handled = FALSE;
		return S_OK;
	}

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_RENDER(OnRender)
	XUI_END_MSG_MAP()
};

class XuiBackgroundSkyOptionThumbnails : public CXuiTabSceneImpl
{
public:

	XUI_IMPLEMENT_CLASS( XuiBackgroundSkyOptionThumbnails, L"BackgroundSkyOptionThumbnails", XUI_CLASS_TABSCENE );

public:
	HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled)
	{
		// SkyIndex is 0 based, but tab is 1 based
		HRESULT hr = XuiTabSceneGoto(m_hObj, Game.Settings.SkyIndex, false);
		ASSERT(hr == 0);
		bHandled = FALSE;
		return S_OK;
	}

	HRESULT OnRender(XUIMessageRender* data, BOOL& handled)
	{
		HXUIOBJ tab;
		int index = XuiTabSceneGetCurrentTab(m_hObj, &tab);
		// SkyIndex is 0 based, but tab is 1 based
		if (index != Game.Settings.SkyIndex)
		{
			HRESULT hr = XuiTabSceneGoto(m_hObj, Game.Settings.SkyIndex, false);
			ASSERT(hr == 0);
		}
		handled = FALSE;
		return S_OK;
	}

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_RENDER(OnRender)
	XUI_END_MSG_MAP()
};

class TownPointsOption : public SliderOption
{
public:
	XUI_IMPLEMENT_CLASS(TownPointsOption, L"TownPointsOption", XUI_CLASS_SLIDER);
	TownPointsOption() : SliderOption( &Game.Settings.TownPoints, IDS_MenuItemDescriptionTownsToWinSlider ) {}
	virtual void LoadValue()
	{
		unsigned maxTown = 1;
		if( Game.EditorMode )
		{
			//in map editor mode us the map editor's town count.
			maxTown = Math::Max<unsigned>(MapEditorMode::Instance->GetNumTowns(), maxTown);
		}
		else
		{
			//other wise use the currently loaded map Id to get the number of towns
			MapId mapId = World.Map.GetMapId();
			const MapInfo *mapInfo = MapManager.Find(mapId);	
			if( mapInfo )
			{
				const MapFile &mapFile = mapInfo->GetMapFile();
				maxTown = Math::Max<unsigned>(mapFile.m_townList.size(), maxTown );
			}
		}
	
		// call XuiElementSyncVisual to make the position and size of the element
		// match the position and size of the visual
		// this is necessary so that mouse press events are interpreted correctly
		// for the element
		// e.g. the user can grab the slider and drag the slider to change the value
		XuiElementSyncVisual( m_hObj );	
		XuiSliderSetRange( m_hObj, 0, maxTown );
		HRESULT ok = XuiSliderSetValue( m_hObj, *(int*)m_settingPtr );
		ASSERT(ok == 0);
	}
};


OPTION_SLIDER( SpeedUpgradeOption, Game.Settings.InitialSpeed, IDS_MenuItemDescriptionSpeedSlider );
OPTION_SLIDER( ArmorUpgradeOption, Game.Settings.InitialArmor, IDS_MenuItemDescriptionArmorSlider );
OPTION_SLIDER( CannonUpgradeOption, Game.Settings.InitialCannons, IDS_MenuItemDescriptionCannonSlider );

OPTION_SLIDER( InitialGoldOption, Game.Settings.Gold, IDS_MenuItemDescriptionGoldSlider );
OPTION_SLIDER( InitialRumOption, Game.Settings.Rum, IDS_MenuItemDescriptionRumSlider );
OPTION_SLIDER( InitialWoodOption, Game.Settings.Wood, IDS_MenuItemDescriptionWoodSlider );

OPTION_SLIDER( ShipUpgradeOption, Game.Settings.MaxShipUpgrades, IDS_MenuItemDescriptionShipUpgradeSlider );
OPTION_SLIDER( TownUpgradeOption, Game.Settings.MaxTownUpgrades, IDS_MenuItemDescriptionTownUpgradeSlider );

OPTION_SLIDER( SpawnCrateOption, Game.Settings.SpawnCrates, IDS_MenuItemDescriptionCrateSlider );
OPTION_SLIDER( SpawnVillageOption, Game.Settings.SpawnVillages, IDS_MenuItemDescriptionVillageSlider );
OPTION_SLIDER( SpawnMerchantOption, Game.Settings.SpawnFrigates, IDS_MenuItemDescriptionMerchantSlider );

#define OPTION_CHECK(className, setting, ids_description) \
	class className : public CheckerOption \
	{ \
	public: \
		XUI_IMPLEMENT_CLASS(className, L#className, XUI_CLASS_CHECKBOX); \
		className() : CheckerOption( &setting, ids_description) {} \
	};

OPTION_CHECK( GhostOption, Game.Settings.GhostShip, IDS_MenuItemDescriptionGhostShipCheckbox );
OPTION_CHECK( BombOption, Game.Settings.PowderKeg, IDS_MenuItemDescriptionPowderKegCheckbox );
OPTION_CHECK( WhirlpoolOption, Game.Settings.Whirlpool, IDS_MenuItemDescriptionWhirlpoolCheckbox );
OPTION_CHECK( TheftOption, Game.Settings.Pilfery, IDS_MenuItemDescriptionPilferyCheckbox );

//-----------------------------------------------------------------------------
// Static function
//-----------------------------------------------------------------------------

void XuiGameOptions::RegisterControls()
{
	TimeLimitOption::Register();
	BackgroundSkyOption::Register();
	XuiBackgroundSkyOptionThumbnails::Register();
	TownPointsOption::Register();
	SpeedUpgradeOption::Register();
	ArmorUpgradeOption::Register();
	CannonUpgradeOption::Register();
	InitialGoldOption::Register();
	InitialRumOption::Register();
	InitialWoodOption::Register();
	ShipUpgradeOption::Register();
	TownUpgradeOption::Register();
	SpawnCrateOption::Register();
	SpawnVillageOption::Register();
	SpawnMerchantOption::Register();

	GhostOption::Register();
	BombOption::Register();
	WhirlpoolOption::Register();
	TheftOption::Register();

	QuickGuideNavButton::Register();
	GameControlsNavButton::Register();
	ManualNavButton::Register();

	NavButtonLesson1::Register();
	NavButtonLesson2::Register();
	NavButtonLesson3::Register();
	NavButtonLesson4::Register();

	MapEditorControlsNavButton::Register();
	MapEditorGuideNavButton::Register();
	MapEditorAgreementButton::Register();

	XuiDescriptionScene::Register();
}

//-----------------------------------------------------------------------------
// DescriptionPage
//-----------------------------------------------------------------------------

static const long kMaximumInterfaceTextBufferSize = 384;

DescriptionPage::DescriptionPage(LPCWSTR className, LPCWSTR baseClass) : CustomXuiClass(className, baseClass)
{
	m_descriptionText = NULL;
}

bool DescriptionPage::HandleInit(HXUIOBJ hObj)
{
	XuiClass::ItemRef itemList[] =
	{
		{ &m_descriptionText, "DescriptionText", INVALID_STRING_ID },
	};
	Xui.FindChildren(hObj, itemList, countof(itemList), NULL);

	return false; // keep passing Init event
}

bool DescriptionPage::HandleSetFocus(HXUIOBJ hObj)
{
	bool bHandled = false;
	DWORD description_id = INVALID_STRING_ID;

	// option menu has local desciptions list for buttons
	// slider/checkbox options use global description list
	XuiObjectDescriptionMap* list[] = { &s_Descriptions, &m_descriptions };

	for (unsigned i=0; i<countof(list); ++i)
	{
		XuiObjectDescriptionMap* descList = list[i];

		XuiObjectDescriptionMap::iterator it = descList->find( hObj );
		if( it != descList->end() )
		{
			description_id = it->second;
			if ( description_id != INVALID_STRING_ID )
			{
				WCHAR textBuffer[kMaximumInterfaceTextBufferSize];
				InterfaceStringBuildFromId(textBuffer, countof(textBuffer), description_id);
				m_descriptionText.SetText(textBuffer);
				break;
			}
		}
	}

	return bHandled;
}

//-----------------------------------------------------------------------------
// XuiGameOptionPage
//-----------------------------------------------------------------------------

XuiGameOptionPage::XuiGameOptionPage() : DescriptionPage(L"GameOptionPage", XUI_CLASS_SCENE)
{
}

XuiGameOptionPage::~XuiGameOptionPage(void)
{
}

//-----------------------------------------------------------------------------
// XuiGameOptions
//-----------------------------------------------------------------------------

XuiGameOptions::XuiGameOptions() : DescriptionPage(L"GameOptions", XUI_CLASS_SCENE)
{
	InitializeMembers();
}

XuiGameOptions::~XuiGameOptions()
{
	// d'tor doesn't have anything to do
}

HRESULT XuiGameOptions::CreateInstance( HXUIOBJ hObj )
{
	// It's expected that there's only one instance
	// of this class in existence at any given time
	ASSERT( m_root == NULL );

	if (!Network.IsServer())
	{
		return E_ACCESSDENIED;
	}

	InitializeMembers();

	if( Game.EditorMode )
	{
		MapEditorMode::Instance->ActivateMenu();
	}

	return S_OK;
}

//-----------------------------------------------------------------------------

bool XuiGameOptions::HandleInit( HXUIOBJ hObj )
{
	m_root = hObj;
	XuiClass::ItemRef itemList[] =
	{
		// DescriptionPage::FindChildren()
		{ &m_descriptionText,		"DescriptionText",			INVALID_STRING_ID },

		{ &m_GameRules,				"GameRules",				IDS_MenuItemDescriptionGameRules },
		{ &m_Upgrades,				"Upgrades",					IDS_MenuItemDescriptionUpgrades },
		{ &m_Resources,				"Resources",				IDS_MenuItemDescriptionResources },
		{ &m_Curses,				"Curses",					IDS_MenuItemDescriptionCurses },
		{ &m_LobbyPrivacy,			"LobbyPrivacy",				IDS_MenuItemDescriptionLobbyPrivacy },

		{ &m_defaultSettings,		"DefaultSettings",			INVALID_STRING_ID },
		{ &m_doneButton,			"BDone",					INVALID_STRING_ID },
	};
	Xui.FindChildren(m_root, itemList, countof(itemList), &m_descriptions);
	
	// if we are not in a Live-enabled session, hide the Access Controls button
	if (!Network.GetSession()->IsLive())
	{
		m_LobbyPrivacy.SetVisible(false);
	}

	m_curMap = World.Map.GetMapId();
	m_defaultSettings.SetVisible( m_curMap != MapId::Invalid );
	
	m_gameSettingsAtCreation = Game.Settings;

	return false;	// keep passing Init event to anyone else who cares
}

//-----------------------------------------------------------------------------

bool XuiGameOptions::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	if( hObj == m_defaultSettings && m_curMap != MapId::Invalid )
	{
		XuiDialogInputStruct input;
		input.m_callback = HandleDialogFunctor();
		DisplayAlertDialog( 
			controller_index, 
			m_root, 
			AlertDialogStyle::OKCancel, 
			IDS_ALERT_GAMEOPTIONS_RESET_MESSAGE,
			IDS_ALERT_GAMEOPTIONS_RESET_TITLE,
			&input );
	}
	else if ( hObj == m_doneButton )
	{
		NavBackOneScene( m_root, 0 );
	}

	return false;
}

//-----------------------------------------------------------------------------

XuiDialogCallback XuiGameOptions::HandleDialogFunctor()
{
	return Functor1<XuiGameOptions, XuiDialogReturnStruct&>(this, &XuiGameOptions::HandleDialog);
}

void XuiGameOptions::HandleDialog( XuiDialogReturnStruct &retVal )
{
	//Any result other than OK will not reset the defaults.
	switch( retVal.m_resultEnum )
	{
	case XuiDialogReturnStruct::DIALOG_RESULT_OK:
		{
			if( m_curMap != MapId::Invalid )
			{
				const MapInfo *info = MapManager.Find( m_curMap );
				if( info )
				{
					const MapFile &mapFile = info->GetMapFile();
					Game.Settings.Initialize( m_curMap, mapFile );
				}
				else
				{
					ERROR("Resetting options with Invalid map info.\n");
				}
			}
			else
			{
				ERROR("Resetting options on an invalid map Id.\n");
			}
			break;
		}
	default:
		{
			//do nothing
			break;
		}
	}
}

//-----------------------------------------------------------------------------

void XuiGameOptions::HandleDestroy( HXUIOBJ hObj )
{
	InitializeMembers();
	Game.UpdateProfile();
	Router.UpdateSettings();
	if( Game.EditorMode )
	{
		if (m_gameSettingsAtCreation != Game.Settings)
		{
			MapEditorMode::Instance->SetModified();
		}
		MapEditorMode::Instance->DeactivateMenu();
	}
}

void XuiGameOptions::InitializeMembers()
{
	m_root = NULL;
}

//-----------------------------------------------------------------------------
// This function is here so it can reference the static description map in this
// file.  The rest of the xui description scene implementation is in
// XuiDescriptionScene.cpp
void XuiDescriptionScene::UpdateDescription( HXUIOBJ focusedObject )
{
	if (s_descriptionObjectStack.empty() == false && s_descriptionObjectStack.top() != NULL)
	{
		XuiObjectDescriptionMap::iterator it = s_Descriptions.find( focusedObject );
		if( it != s_Descriptions.end() )
		{
			DWORD description_id = it->second;
			if ( description_id != INVALID_STRING_ID )
			{
				WCHAR textBuffer[kMaximumInterfaceTextBufferSize];
				InterfaceStringBuildFromId(textBuffer, countof(textBuffer), description_id);
				XuiStateObject description = s_descriptionObjectStack.top();
				description.SetText(textBuffer);
			}
		}
	}
}
