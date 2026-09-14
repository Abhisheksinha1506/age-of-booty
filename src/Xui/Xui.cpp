#include "stdafx.h"
#include "Xui\Xui.h"
#include "Facets\Signals.h"
#include "Facets\PlayerFacet.h"
#include "Player\Player.h"
#include "UI\Tutorial.h"
#include "Modes\PlayMode.h"
#include "Util\FilePreloader.h"

// Xui Class Overrides
#include "XuiDebugOverlay.h"
#include "XuiDebugAiStats.h"
#include "XuiHud.h"
#if defined(USE_NEW_PREGAME_LOBBY_SCREEN)
#include "Xui\XuiLobbyScreen.h" // new lobby ui
#else //!USE_NEW_PREGAME_LOBBY_SCREEN
#include "XuiLobbyMenu.h" // old lobby ui
#endif //USE_NEW_PREGAME_LOBBY_SCREEN
//#include "Xui\XuiLobbyGameSettingsScreen.h"
#include "Xui\XuiLobbyAccessControlScreen.h"
#include "Xui\XuiPlayerDetailsScreen.h"
#include "Xui\XuiTeamList.h"
#include "XuiSelectComputerPlayer.h"
#include "XuiGameOptions.h"
#include "XuiInGameMenu.h"
#include "XuiTitleSafeArea.h"
#include "XuiPlayerViewport.h"
#include "XuiTitleMenu.h"
#include "XuiHelpAndOptions.h"
#include "XuiSettings.h"
#include "XuiMapList.h"
#include "XuiOfficialMatch.h"
#include "XuiGameList.h"
#include "XuiMiniStats.h"
#include "XuiNotSignedIn.h"
#include "XuiMapEditorEula.h"
#include "XuiFlipBook.h"
#include "XuiQuitDialog.h"
#include "XuiNetworkMenu.h"
#include "XuiSystemLink.h"
#include "XuiXboxLive.h"
#include "XuiMiniMapImage.h"
#include "XuiLeaderboardScene.h"
#include "XuiInMapEditorMenu.h"
#include "XuiMapSize.h"
#include "XuiChooseTownName.h"
#include "XuiCensoredDialog.h"
#include "XuiEditorQuitDialog.h"
#include "XuiEditorSaveDialog.h"
#include "XuiTownSetting.h"
#include "XuiMapEditorHud.h"
#include "XuiChooseAdventure.h"
#include "Util\DebugChannel.h"
#include "XuiMapOptionsMenu.h"
#include "XuiDeleteMapConfirmation.h"
#include "XuiRenameMapDialog.h"
#include "Xui\XuiErrorDialog.h"
#include "XuiGameOver.h"
#include "XuiVolumeControl.h"
#include "XuiTitleSafeAdjust.h"
#include "XuiToast.h"
#include "XuiStartScreen.h"
#include "XuiMapEditorTitleMenu.h"
#include "XuiGameHint.h"
#include "XuiAchievementsDialog.h"
#include "XuiGameTips.h"
#include "XuiLockedInTrial.h"
#include "XuiTrialStatus.h"
#include "XuiTrialUpsellDialog.h"
#include "XuiDescriptionScene.h"
#include "XuiSaveMessage.h"
#include "XuiBuddyList.h"
#include "XuiBuddyMessageDialog.h"
#include "CDKeyDialog.h"

#ifndef RETAIL_BUILD
//#include "xbdm.h"	// for DmIsDebuggerPresent
#endif

// Singleton
XuiClass Xui;

#define MAX_LEN 64

// give the UI time to calm down before presenting an alert dialog
const long kQueuedAlertDelayTicks= 1;

const char *kTitleSafeAreaSceneName= "TitleSafeArea";

// forward declarations
static void Xui_SignalHandler( class SignalHandler *self, BaseSignal &sig );

//-----------------------------------------------------------------------------

bool ShowXui = true;

#ifndef RETAIL_BUILD

VOID ToggleXui( int argc, char* argv[] )
{
	ShowXui = !ShowXui;
	DebugChannel.Printf( ShowXui ? "Xui Shown" : "Xui Hidden" );
}

CONSOLE("ShowXui", ToggleXui, "Toggle XUI display.");

#endif

//-----------------------------------------------------------------------------
// search up the parent chain for Scene that knows the Back scene
HXUIOBJ FindBack(HXUIOBJ ptr)
{
	while (ptr != NULL)
	{
		HXUIOBJ back = XuiSceneGetBackScene(ptr);
		if (back != NULL)
		{
			return ptr;
		}
		HXUIOBJ parent = NULL;
		if (XuiElementGetParent(ptr,&parent) == S_OK)
		{
			if (parent == NULL)
			{
				// we have no information on the back scene
				ptr= NULL;
				break;
			}
			ptr = parent;
		}
		else
		{
			break;
		}
	}
	return ptr;
}

//-----------------------------------------------------------------------------
// the standard XuiBackButton has to live up near the scene
// this button navigates Way back!
class NavBackButton : CustomXuiClass
{
	friend bool NavBackOneScene(HXUIOBJ hObj, BYTE controllerIndex);
	
public:

	NavBackButton() : CustomXuiClass(L"NavBackButton", XUI_CLASS_BACKBUTTON)
	{
	}

protected:

	virtual HRESULT CreateInstance( HXUIOBJ hObj )
	{
		return S_OK;
	}
	virtual HRESULT DestroyInstance()
	{
		return S_OK;
	}
	virtual bool HandleInit( HXUIOBJ hObj )
	{
		return false;	// keep passing Init event to anyone else who cares
	}
	virtual bool HandleRender( HXUIOBJ hObj )
	{
		return false;
	}

	// search up the parent chain for Scene that knows the Back scene
	static HXUIOBJ FindBack(HXUIOBJ ptr)
	{
		while (ptr != NULL)
		{
			HXUIOBJ back = XuiSceneGetBackScene(ptr);
			if (back != NULL)
			{
				return ptr;
			}
			HXUIOBJ parent = NULL;
			if (XuiElementGetParent(ptr,&parent) == S_OK)
			{
				if (parent == NULL)
				{
					// we have no information on the back scene
					ptr= NULL;
					break;
				}
				ptr = parent;
			}
			else
			{
				break;
			}
		}
		return ptr;
	}

/*
	bool IsXuiScene(HXUIOBJ ptr)
	{
		HXUICLASS cls = XuiGetObjectClass( ptr );
		if (cls != NULL)
		{
			XUIClass desc;
			XuiGetClass(cls,&desc);
			if (wcscmp(desc.szBaseClassName,L"XuiScene")==0)
			{
				return true;
			}
		}
		return false;
	}

	HXUIOBJ FindScene(HXUIOBJ ptr)
	{
		while (ptr != NULL)
		{
			if (IsXuiScene(ptr))
			{
				return ptr;
			}
			HXUIOBJ parent = NULL;
			if (XuiElementGetParent(ptr,&parent) == S_OK)
			{
				ptr = parent;
			}
			else
			{
				ptr = NULL;
			}
		}
		return NULL;
	}
*/

	virtual bool HandlePress( HXUIOBJ hObj, BYTE userIndex )
	{
		HXUIOBJ hCur = FindBack(hObj);
		HXUIOBJ back = XuiSceneGetBackScene(hCur);
		XuiSceneNavigateBack(hCur, back,  XUSER_INDEX_ANY);
		return true;
	}
};

//-----------------------------------------------------------------------------
// Isolate factory list from main XuiClass
//-----------------------------------------------------------------------------

class XuiFactoryGroup
{
	// Note: factories cannot be static because root XUI object needs to be created.
#ifndef RETAIL_BUILD
	XuiDebugOverlay					m_XuiDebugOverlay;
#endif
	XuiDebugAiStats					m_XuiDebugAiStats;
	XuiToast						m_XuiToast;
#if defined(USE_NEW_PREGAME_LOBBY_SCREEN)
	XuiLobbyTabScene				m_XuiLobbyTabScene;
#endif //USE_NEW_PREGAME_LOBBY_SCREEN
	//XuiLobbyGameSettingsScene		m_XuiLobbyGameSettingsScene;
	XuiLobbyAccessControlScene		m_XuiLobbyAccessControlScene;
	XuiPlayerDetailsScene			m_XuiPlayerDetailsScene;
#if !defined(USE_NEW_PREGAME_LOBBY_SCREEN)
	XuiLobbyMenu					m_XuiLobbyMenu;
#endif //USE_NEW_PREGAME_LOBBY_SCREEN
	XuiGameOptions					m_XuiGameOptions;
	XuiGameOptionPage				m_XuiGameOptionPage;
	XuiTitleSafeArea				m_XuiTitleSafeArea;
	XuiPlayerViewport				m_XuiPlayerViewport;
	XuiTitleMenu					m_XuiTitleMenu;
	XuiHelpAndOptions				m_XuiHelpAndOptions;
	XuiSettings						m_XuiSettings;
	XuiChooseMap					m_XuiChooseMap;
	XuiOfficialMatch				m_XuiOfficialMatch;
	XuiChooseGame					m_XuiChooseGame;
	NavBackButton					m_backButton;
	NotSignedIn						m_notSignedIn;
	CDKeyDialog						m_CDKeyDialog;
	MapEditorEula					m_mapEditorEula;
	XuiNetworkMenu					m_networkMenu;
	XuiSystemLink					m_systemLinkMenu;
	XuiXboxLive						m_xboxLiveMenu;
	XuiLeaderboard					m_XuiLeaderboard;
	XuiInMapEditorMenu				m_XuiMapEditorMenu;
	XuiMapSize						m_XuiMapSize;
	XuiChooseTownName				m_XuiChooseTownName;
	XuiEditorQuitDialog				m_XuiEditorQuitDialog;
	XuiCensoredDialog				m_XuiCensoredDialog;
	XuiTownSetting					m_XuiTownSetting;
	XuiMapEditorHud					m_XuiMapEditorHud;
	XuiChooseAdventure				m_XuiChooseAdventure;
	XuiMapOptionsMenu				m_XuiMapOptionsMenu;
	XuiRenameMapDialog				m_XuiRenameMapDialog;
	XuiDeleteMapConfirmation		m_XuiDeleteMapConfirmation;
	XuiAlertDialog					m_XuiAlertDialog;
	XuiGameOver						m_XuiGameOver;
	XuiVolumeControl				m_XuiVolumeControl;
	XuiTitleSafeAdjust				m_XuiTitleSafeAdjust;
	XuiMapEditorTitleMenu			m_XuiMapEditorTitleMenu;
	//XXX
	//need the following class overrides for pc version
	XuiEditorSaveDialog				m_XuiEditorSaveDialog;
	XuiFlipBook						m_XuiFlipBook;
	XuiBuddyDialog					m_XuiBuddyDialog;
	BuddyMessageDialog				m_BuddyMessageDialog;

public:

	XuiFactoryGroup()
	{
		XuiGameOptions::RegisterControls();
	#if defined(USE_NEW_PREGAME_LOBBY_SCREEN)
		XuiLobbyTabScene::RegisterControls();
	#else //!USE_NEW_PREGAME_LOBBY_SCREEN
		XuiLobbyMenu::RegisterControls();
	#endif //USE_NEW_PREGAME_LOBBY_SCREEN
		XuiChooseGame::RegisterControls();
		XuiTeamList::RegisterControls();
		XuiMiniMapImage::Register();
		XuiLeaderboard::RegisterControls();
		XuiSelectComputerPlayer::Register();
		XuiInGameMenu::RegisterControls();
		XuiGameHint::Register();
		XuiGameTips::Register();
		XuiQuitDialog::Register();
		XuiStartScreen::Register();
		XuiHud::Register();
		XuiLockedInRestrictedTrial::Register();
		XuiLockedInUnrestrictedTrial::Register();
		XuiTrialStatus::Register();
		TrialUpsellDialog::Register();
		XuiDescription::Register();
		XuiTrophyText::Register();
		XuiSaveMessage::Register();
		XuiBuddyDialog::RegisterControls();
	}

	void Signal(BaseSignal &sig)
	{
		// Pass signals down to classes that might care about them
		XuiInGameMenu::Signal( sig );
		XuiGameHint::Signal( sig );
		XuiHud::Signal( sig );
		m_XuiPlayerViewport.Signal( sig );
		m_XuiTitleSafeArea.Signal( sig );

		if( Game.Tutorial != NULL )
		{
			Game.Tutorial->Signal( sig );
		}
	}

	void Update()
	{
		// Todo: have these classes request update events?
#ifndef RETAIL_BUILD
		m_XuiDebugOverlay.Update();
#endif
	#if defined(USE_NEW_PREGAME_LOBBY_SCREEN)
		m_XuiLobbyTabScene.Update();
	#else //!USE_NEW_PREGAME_LOBBY_SCREEN
		m_XuiLobbyMenu.Update();
	#endif //USE_NEW_PREGAME_LOBBY_SCREEN
		m_XuiPlayerDetailsScene.Update();
		m_XuiGameOver.Update();
	}
};

//-----------------------------------------------------------------------------
// Public functions
//-----------------------------------------------------------------------------
// c'tor - Basic initialization.  The good stuff happens in Init
XuiClass::XuiClass() :
	m_queuedAlert()
{
	m_xzpBuffer = NULL;
	m_xzpBufferSize = 0;
	phCanvas = NULL;
	phdc = NULL;

	m_backBufferWidth = 0;
	m_backBufferHeight = 0;

	m_factories = NULL; // cannot create until root XUI object

	ScreenToXuiScalerX = 1.0f;
	ScreenToXuiScalerY = 1.0f;
	XuiToScreenScalerX = 1.0f;
	XuiToScreenScalerY = 1.0f;

	SetSignalHandler( Xui_SignalHandler );
	m_currentCreator = PlayerId::Invalid;
	
	m_queuedAlert.Clear();
	
	m_queuedAlertDelayTicks= 0;
	
	return;
}


// d'tor
XuiClass::~XuiClass()
{
	XuiDestroyObject( phCanvas );
	XuiRenderDestroyDC( phdc );

	if (m_factories != NULL)
	{
		delete m_factories;
		m_factories = NULL;
	}
}

//-----------------------------------------------------------------------------

HRESULT CustomTextureLoader(class IXuiDevice *pDevice, LPCWSTR szFileName, XUIImageInfo *pImageInfo, IDirect3DTexture9 **ppTex)
{
	char path[256];
	wcstombs( path, szFileName, countof(path) );
	char *file = path;
	while( (*file != 0) && (*file != '#') )
	{
		file++;
	}
	if ((*file) != 0)
	{
		file++;
		(*ppTex) = Global.GetResources().GetTexture(file);
	}

	if ((*ppTex) == NULL)
	{
		ERROR( "Missing Texture - %s", (((*file)==0) ? path : file) );
		(*ppTex) = Global.GetResources().GetTexture( "Null" );
	}

	if ((*ppTex) != NULL)
	{
		(*ppTex)->AddRef();

		D3DSURFACE_DESC desc;
		(*ppTex)->GetLevelDesc(0, &desc);

		(*pImageInfo).Width = desc.Width;
		(*pImageInfo).Height = desc.Height;
		(*pImageInfo).Depth = 16;
		(*pImageInfo).MipLevels = (*ppTex)->GetLevelCount();
		(*pImageInfo).Format = desc.Format;
		(*pImageInfo).ResourceType = desc.Type;

		return S_OK;
	}
	return S_FALSE;
}

HRESULT XuiClass::Init( const D3DPRESENT_PARAMETERS * d3dpp )
{
	IDirect3DDevice9 *pDevice = Global.GetDevice();
	if ( pDevice == NULL )
	{
		ERROR( "Couldn't find D3D device" );
		return S_FALSE;
	}
	if( (phCanvas != NULL) || (phdc != NULL) )
	{
		ERROR( "InitXui called after Xui was already initialized" );
		return S_OK;
	}

    XUIInitParams xip;
    HRESULT hr;

    // Initialize the XUI runtime.
    XUI_INIT_PARAMS( xip );
    hr = XuiInit( &xip );
    if( FAILED(hr) ) {
        return hr;
    }

    // Initialize the render engine with a D3D device.
    hr = XuiRenderInitShared( pDevice, d3dpp, CustomTextureLoader ); 

    if( FAILED(hr) ) {
        return hr;
    }

    // Create a display context.
    hr = XuiRenderCreateDC( &phdc );
    if( FAILED(hr) ) {
        return hr;
    }

	

	CalculateScalers();


	RegisterCustomClasses();

	// Creates the xui canvas
	ResetCanvas();
	
	// relocate the annoying Xbox Guide toasts
//XXX	XNotifyPositionUI(XNOTIFYUI_POS_TOPCENTER);
	
	// register XACT w/ Xui (must come after we register Xui classes)
	hr= XuiSoundXACTRegister();
	ASSERT(SUCCEEDED(hr));
	
	return S_OK;
}

//-----------------------------------------------------------------------------

void XuiClass::ResetCanvas()
{
	if( phCanvas != NULL )
	{
		XuiDestroyObject( phCanvas );
	}

	XuiCreateObject( XUI_CLASS_CANVAS, &phCanvas );
	HRESULT hr = XuiElementSetBounds( phCanvas, (float)m_backBufferWidth, (float)m_backBufferHeight );
	ASSERT( hr == S_OK );

#ifndef RETAIL_BUILD
	// Check to see if the .xzp package file has been fully loaded
	if( (m_xzpBuffer != NULL) && (m_xzpBufferSize > 0) )
	{
		HXUIOBJ debug = SceneCreate( "DebugOverlay.xur", PlayerId::Invalid );
		if( debug != NULL )
		{
			XuiSceneNavigateFirst( Xui.GetLayer(3), debug, XUSER_INDEX_NONE );
		}
		if ( 0 )//DmIsDebuggerPresent() == FALSE )
		{
			XuiDebugOverlay::GetInstance()->SetVisible( false );
		}
	}
#endif
}

//-----------------------------------------------------------------------------

void XuiClass::SetPackage( const char* xzpFilename )
{
	/*
	char xzp_filename[256];
	sprintf( xzp_filename, "UI\\%s", xzpFilename );
	HANDLE file = CreateFile( xzp_filename, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_READONLY, NULL );
	if( file == INVALID_HANDLE_VALUE )
	{
		ERROR( "Problem encountered finding xui package" );
		DWORD error = GetLastError();
		error = error;
	}
	else
	{
		m_xzpBufferSize = GetFileSize( file, NULL );
		if( m_xzpBufferSize != -1 )
		{
			if( m_xzpBuffer != NULL )
			{
				delete m_xzpBuffer;
			}
			m_xzpBuffer = new char[m_xzpBufferSize];
			DWORD num_read;
			BOOL success = ReadFile( file, m_xzpBuffer, m_xzpBufferSize, &num_read, NULL );
			ASSERT( success == TRUE && m_xzpBufferSize == num_read );
		}
		CloseHandle( file );
	}
	*/

    // Load the skin file used for the scene.
	HRESULT hr = XuiLoadVisualFromBinary( L"DefaultSkin.xur", NULL );
}

//-----------------------------------------------------------------------------

LPCWSTR XuiClass::File( const char* file )
{
	WCHAR temp[MAX_PATH];
	
	mbstowcs(temp, file, countof(temp));
	
	return File(temp);
}

LPCWSTR XuiClass::File( const WCHAR *file )
{
	static WCHAR x_filepath_output[MAX_PATH];
	
	wsnzprintf(x_filepath_output, countof(x_filepath_output), L"memory://%x,%x#%s", m_xzpBuffer, m_xzpBufferSize, file);
	
	return x_filepath_output;
}

//-----------------------------------------------------------------------------

HXUIOBJ XuiClass::SceneCreate( const char* filename, PlayerId owner, void* init_data )
{
	PERF_TIMING( "XuiSceneCreate" );

	LPWSTR path = const_cast<LPWSTR>(File( filename ));

	WCHAR *base_path = path;
	WCHAR *scene_path = NULL;
	WCHAR *temp = path;
	while( (*temp) != 0 )
	{
		if( *temp == '/' )
		{
			scene_path = temp;
		}
		temp++;
	}
	if( scene_path != NULL )
	{
		scene_path++;
		WCHAR *t = scene_path++;
		WCHAR c1 = 0;
		WCHAR c2 = ' ';
		while( c2 != 0 )
		{
			c2 = *t;
			*t = c1;
			c1 = c2;
			t++;
		}
		*t = 0;
	}
	else
	{
		ERROR( "Problem finding xui scene file \"%s\"", filename );
	}

	HXUIOBJ scene = NULL;
	m_currentCreator = owner;	// Hack to give CreateInstance calls access to the creating Player
	HRESULT hr = XuiSceneCreate( NULL, filename, init_data, &scene );
	m_currentCreator = PlayerId::Invalid;
#ifdef _DEBUG
	//Debug::Print("XuiSceneCreate (0x%X) = %S\n", scene, scene_path);
#endif
	if( FAILED(hr) )
	{
		if( hr == E_ACCESSDENIED )
		{
			//access can be denied when someone tries to bring up an in game menu while one is already active.
			WARNING("Attempting to create Xui Scene \"%s\", Access Denied.\n", filename);
		}
		else
		{
			DWORD res = GetLastError();
			ERROR( "Failed to create Xui Scene \"%s\", Error code: %d\n", filename, res );
		}
		return NULL;
	}
	m_uiOwnerMap[scene] = owner;
	return scene;
}

HXUIOBJ XuiClass::DisplayDialog(const char* filename, PlayerId playerId, XuiDialogInputStruct *input, HXUIOBJ hCur, BYTE userIndex )
{
	HXUIOBJ dialog = SceneCreate( filename, playerId, input );
	if( dialog != NULL )
	{
		bool bStayVisible = true;
		if( hCur != NULL )
		{
			XuiSceneNavigateForward( hCur, bStayVisible, dialog, userIndex );
		}
		else
		{
			XuiSceneNavigateFirst( Xui.GetCanvas(), dialog, userIndex );
		}
	}
	return dialog;
}

//-----------------------------------------------------------------------------

PlayerId XuiClass::GetSceneOwner( HXUIOBJ obj )
{
	if( m_uiOwnerMap.find( obj ) != m_uiOwnerMap.end() )
	{
		return m_uiOwnerMap[ obj ];
	}
	return PlayerId::Invalid;
}

//-----------------------------------------------------------------------------

void XuiClass::Cleanup( Player *player )
{
	PlayerId id = player->GetPlayerId();

	std::vector<HXUIOBJ> dead_list;
	std::map<HXUIOBJ, PlayerId>::iterator it;
	for( it = m_uiOwnerMap.begin(); it != m_uiOwnerMap.end(); it++ )
	{
		if( it->second == id )
		{
			dead_list.push_back( it->first );
		}
	}
/* FOR SOME REASON THIS LIST ENDS UP WITH LOTS OF ALREADY-DELETED ELEMENTS IN IT
	for( int i =  0; i < (int)dead_list.size(); i++ )
	{
		XuiDestroyObject( dead_list[i] );
		m_uiOwnerMap.erase( dead_list[i] );
	}
*/
}

//-----------------------------------------------------------------------------

XuiStateObject XuiClass::FindChild( HXUIOBJ node, const WCHAR* elementName )
{
	HRESULT hr;
	HXUIOBJ child = NULL;
	XuiElementGetFirstChild( node, &child );
	while( child != NULL )
	{
		LPCWSTR l_name;
		hr = XuiElementGetId( child, &l_name );
		if( SUCCEEDED(hr) )
		{
			if( wstricmp( l_name, elementName ) == 0 )
			{
				return child;
			}
		}

		// Recursively look at all objects under the passed in node
		XuiStateObject obj = FindChild( child, elementName );
		if( HXUIOBJ(obj) != NULL )
		{
			return obj;
		}

		XuiElementGetNext( child, &child );
	}
	return NULL;
}

#undef XuiSceneNavigateFirst
extern HRESULT APIENTRY XuiSceneNavigateFirst(HXUIOBJ hParent, HXUIOBJ hFirst, BYTE UserIndex);
HRESULT XuiClass::PlunderSceneNavigateFirst(
	HXUIOBJ hParent,
	HXUIOBJ hFirst,
	BYTE userIndex)
{
	HRESULT hr;
	
	PersistAlertsForScreenTransition( hFirst );
	hr= ::XuiSceneNavigateFirst(hParent, hFirst, userIndex);
	
	return hr;
}

//-----------------------------------------------------------------------------

void XuiClass::FindChildren(HXUIOBJ root, ItemRef* itemList, int numItems, XuiObjectDescriptionMap* descriptions, bool errorOnMissingElements, bool recurse)
{
	if( descriptions != NULL )
	{
		descriptions->clear();
	}
	SubFind(root,itemList,numItems,descriptions,recurse);

#ifndef RETAIL_BUILD
	if (errorOnMissingElements)
	{
		// Make sure all UI elements were found.
		for (int i=0; i<numItems; ++i)
		{
			HXUIOBJ hObj = *(itemList[i].Object);
			if (hObj == NULL)
			{
				ERROR("Xui - unable to find element %s\n", itemList[i].Name);
			}
		}
	}
#endif
}

void XuiClass::SubFind(HXUIOBJ sub, ItemRef* itemList, int numItems, XuiObjectDescriptionMap *descriptions, bool recurse)
{
	HRESULT hr;
	HXUIOBJ child = NULL;
	XuiElementGetFirstChild( sub, &child );
	while( child != NULL )
	{
		LPCWSTR l_name;
		hr = XuiElementGetId( child, &l_name );
		if( l_name != NULL )
		{
			char name[256];
			wcstombs( name, l_name, countof(name) );
			if( SUCCEEDED(hr) )
			{
				for (int i=0; i<numItems; ++i)
				{
					ItemRef& item = itemList[i];
					//if (strstr(name,item.Name) == name)
					if (stricmp(name,item.Name) == 0)
					{
						*item.Object = child;
						if( descriptions != NULL )
						{
							(*descriptions)[child] = item.StringId;
						}
					}
				}
			}
		}
		else
		{
			ERROR( "Unnamed Xui Element!" );
		}
		if (recurse)
		{
			HXUIOBJ kid = NULL;
			XuiElementGetFirstChild(child, &kid);
			if (kid != NULL)
			{
				SubFind(child,itemList,numItems,descriptions,recurse);
			}
		}
		XuiElementGetNext( child, &child );
	}
}

// find the top-most parent scene, optionally preferring the TitleSafe scene if found
HXUIOBJ XuiClass::GetTopParentScene(
	HXUIOBJ hObj,
	bool bPreferTitleSafeScene)
{
	HXUICLASS hTitleSafeSceneClassElement= bPreferTitleSafeScene ? XuiFindClass(kTitleSafeSceneClassName) : NULL;
	HXUICLASS hSceneClassElement= XuiFindClass(XUI_CLASS_SCENE);
	HXUIOBJ scene= NULL;
	
	if (hSceneClassElement!=NULL &&
		(!bPreferTitleSafeScene || hTitleSafeSceneClassElement!=NULL))
	{
		HXUIOBJ test= NULL;
		bool done= false;
		
		// can we cast the input object to the desired scene type?
		test= XuiDynamicCast(hObj, hSceneClassElement);
		if (test!=NULL)
		{
			scene= test;
			
			if (bPreferTitleSafeScene)
			{
				test= XuiDynamicCast(hObj, hTitleSafeSceneClassElement);
				if (test!=NULL)
				{
					// stop searching
					scene= test;
					done= true;
				}
			}
		}
		
		while (!done)
		{
			HXUIOBJ parent= NULL;
			HRESULT hr= XuiElementGetParent(hObj, &parent);
			
			if (SUCCEEDED(hr))
			{
				// can we cast the parent object to this type?
				test= XuiDynamicCast(hObj, hSceneClassElement);
				if (test!=NULL)
				{
					scene= test;
					
					if (bPreferTitleSafeScene)
					{
						test= XuiDynamicCast(hObj, hTitleSafeSceneClassElement);
						if (test!=NULL)
						{
							// stop searching
							scene= test;
							done= true;
						}
					}
				}
				
				hObj= parent;
			}
			else
			{
				done= true;
			}
		}
	}
	
	return scene;
}

//-----------------------------------------------------------------------------

void XuiClass::Update()
{
	PERF_TIMING( "XuiUpdate" );

	if (m_factories != NULL)
	{
		m_factories->Update();
	}

	// send Update event to any receivers
	UpdateSource.Send();

	HandleXuiInput();

	// Update Xui animations
	XuiAnimRun( Global.GetDT() * 1000.0f );			// XuiAnimRun wants value in milliseconds

	XuiTimersRun();
	HandleQueuedAlerts();
	
	// TODO: Don't update TitleSafeArea every frame
	// Make title safe adjustments after all other xui updates so they'll
	// be applied to newly created scenes before they are rendered
	Xui.Signal( Signal::TitleSafeAreaChanged() );

	return;
}

//-----------------------------------------------------------------------------

void XuiClass::Render()
{
	if (!ShowXui)
	{
		return;
	}

	PERF_TIMING( "XuiRender" );

	XUIMessageRender msgRender;
    XUIMessage msg;
    HRESULT hr;
	HXUIDC hdc = GetContext();
	HXUIOBJ hCanvas = GetCanvas();
        
    hr = XuiRenderBegin( hdc, D3DCOLOR_ARGB(255, 32, 32, 64) );
    if( FAILED(hr) ) {
        return;
    }

    // scale depending on the size of the render target
    D3DXMATRIX matOrigView;
    XuiRenderGetViewTransform( hdc, &matOrigView );
    D3DXMATRIX matView;
    D3DXMATRIX translate;
    D3DXMATRIX scale;

	D3DVIEWPORT9 viewport;
	Global.GetDevice()->GetViewport( &viewport );
	D3DXMatrixTranslation( &translate, viewport.X, viewport.Y, 0.0f );
	D3DXMatrixScaling( &scale, XuiToScreenScalerX, XuiToScreenScalerY, 1 );
	D3DXMatrixMultiply( &matView, &scale, &translate );

    XuiRenderSetViewTransform( hdc, &matView );

	XuiMessageRender( &msg, &msgRender, hdc, 0xffffffff, XUI_BLEND_NORMAL );
    XuiSendMessage( hCanvas, &msg );

    XuiRenderSetViewTransform( hdc, &matOrigView );

	XuiRenderEnd( hdc );
    XuiRenderPresent( hdc, NULL, NULL, NULL );

#ifndef RETAIL_BUILD
	//extern const WCHAR* Version;
	ATG::Font* font = Global.GetFont();
	WCHAR* fps = Global.GetTimer().GetFrameRate();
    font->Begin();
    font->SetScaleFactors( 1.0f, 1.0f );
    //font->DrawText( 0, 0, 0xffffffff,  Version );
    font->SetScaleFactors( 1.0f, 1.0f );
    font->DrawText( 0, 0, 0xffffff00, fps, ATGFONT_RIGHT );

	int x = ATG::g_BackBufferWidth >> 1;

// CHANGE THIS PER BUILD
	const int buildNum = 122;
// END

	wchar_t buildVersion[32];
	swprintf( buildVersion, L"Build %d", buildNum );

#ifdef GAMESPY_BETA_BUILD
	wcscat_s( buildVersion, 32, L"g" );
#endif

	font->DrawTextA( x, 20, 0xffffff00, buildVersion, ATGFONT_CENTER_X );
    font->End();
#endif

    return;
}

void XuiClass::QueueAlertDialogInternal(
	XuiAlertDialogInputStruct &dialogInput)
{
	m_queuedAlert= dialogInput;
	m_queuedAlertDelayTicks= kQueuedAlertDelayTicks;
	
	return;
}

bool XuiClass::UpdateAnimation(HXUIOBJ obj, LPCWSTR namedFrame, bool play)
{
	bool played = false;
	if( play )
	{
		if( !IsAnimating(obj) )
		{
			PlayAnimation( obj, namedFrame );
			played = true;
		}
	}
	else
	{
		if( IsAnimating(obj) )
		{
			StopAnimation( obj );
		}
	}
	
	return played;
}

void XuiClass::PlayAnimation( HXUIOBJ obj, LPCWSTR namedFrame, float initialTime )
{
	if( obj == NULL )
		return;

	XUITimeline *timeline;
	HRESULT hr = XuiElementGetTimeline( obj, &timeline );
	if( FAILED(hr) || (timeline == NULL) )
	{
#ifndef RETAIL_BUILD
		//Trying to figure out what's causing the Invalid timeline error.
		WCHAR wtext[256];
		LPCWSTR name = L"?";
		if (XuiElementGetId(obj, &name ) != S_OK)
		{
			name = L"INVALID_XUIOBJ?";
		}
		swprintf_s(wtext, L"Object=%s Animation=%s", name, namedFrame);
		char text[256];
		wcstombs(text, wtext, countof(text));
		ERROR( "Xui: Invalid timeline. %s", text );
#endif
		return;
	}

	WCHAR end_named_frame[256];
	wsprintfW( end_named_frame, L"End%s", namedFrame );
	XUINamedFrame *start_frame = timeline->FindNamedFrame( namedFrame );
	XUINamedFrame *end_frame = timeline->FindNamedFrame( end_named_frame );

	if (start_frame == NULL)
	{
#ifndef RETAIL_BUILD
		char text[256];
		wcstombs(text, namedFrame, countof(text));
		ERROR("Xui: missing Start frame for animation = %s", text);
#endif
		return;
	}

	int start = start_frame->m_dwFrame;
	int end = (end_frame != NULL) ? end_frame->m_dwFrame : start;
	// Add initialTime value to starting animation frame
	int initial = Math::Clamp(Math::Round(start + initialTime * 60.0f), start, end);
	bool loop = false;
	bool notify = false;

	XuiElementPlayTimeline( obj, start, initial, end, loop, notify );
}

bool XuiClass::IsAnimating( HXUIOBJ hObj )
{
	if( hObj == NULL )
	{
		WARNING("IsAnimating checking a NULL object.\n");
		return false;
	}

	XUITimeline *timeline;
	HRESULT hr = XuiElementGetTimeline( hObj, &timeline );
	ASSERT( SUCCEEDED(hr) && (timeline != NULL) );
	if( FAILED(hr) || (timeline == NULL) )
	{
		ERROR( "IsAnimating checking an Invalid timeline\n" );
		return false;
	}

	return !timeline->IsStopped();
}

bool XuiClass::IsAnimationPlaying( HXUIOBJ hObj, LPCWSTR namedFrame )
{

	if( hObj == NULL )
	{
		WARNING("Checking animation on a NULL object.\n");
		return false;
	}

	XUITimeline *timeline = NULL;
	HRESULT hr = XuiElementGetTimeline( hObj , &timeline );
	ASSERT( SUCCEEDED(hr) && (timeline != NULL) );
	if( FAILED(hr) || (timeline == NULL) )
	{
		ERROR( "Checking animation on an object with an invalid timeline.\n" );
		return false;
	}

	int namedFrameNum = timeline->m_nCurrNamedFrame;
	if( namedFrameNum >= 0 && namedFrameNum < timeline->m_nNumNamedFrames )
	{
		XUINamedFrame &frame = timeline->m_pNamedFrames[namedFrameNum];
		return ( wstricmp( namedFrame, frame.m_szName ) == 0 );
	}

	return false;
}

bool XuiClass::StopAnimation( HXUIOBJ hObj )
{
	if( hObj == NULL )
	{
		WARNING("IsAnimating checking a NULL object.\n");
		return false;
	}

	XUITimeline *timeline;
	HRESULT hr = XuiElementGetTimeline( hObj, &timeline );
	ASSERT( SUCCEEDED(hr) && (timeline != NULL) );
	if( FAILED(hr) || (timeline == NULL) )
	{
		ERROR( "IsAnimating checking an Invalid timeline\n" );
		return false;
	}

	timeline->Stop();
	timeline->GotoFrame(0);

	return true;
}

void	XuiClass::CalculateScalers( void )
{
	XuiRenderGetBackBufferSize( phdc, &m_backBufferWidth, &m_backBufferHeight );

	ScreenToXuiScalerY = GetLogicalHeight() / (float)GetPhysicalHeight();
	ScreenToXuiScalerX = (Global.IsWideScreen() ? 1280.0f : 960.0f) / (float)GetPhysicalWidth();
	XuiToScreenScalerY = 1.0f / ScreenToXuiScalerY;
	XuiToScreenScalerX = 1.0f / ScreenToXuiScalerX;

	Debug::Print( "PhysicalWidth  %f  PhysicalHeight  %f\n", (float)GetPhysicalWidth(), (float)GetPhysicalHeight() );
	Debug::Print( "ScreenToXuiScalerX  %f  ScreenToXuiScalerY  %f\n", ScreenToXuiScalerX, ScreenToXuiScalerY );
	Debug::Print( "XuiToScreenScalerX  %f  XuiToScreenScalerY  %f\n", XuiToScreenScalerX, XuiToScreenScalerY );
	
}

Vector2 XuiClass::ScreenToXui( Vector2 pos )
{
	return Vector2( pos.x * ScreenToXuiScalerX, pos.y * ScreenToXuiScalerY );
}

Vector2 XuiClass::XuiToScreen( Vector2 pos )
{
	return Vector2( pos.x * XuiToScreenScalerX, pos.y * XuiToScreenScalerY );
}

int XuiClass::GetLogicalWidth()
{
	return 1280;
}

int XuiClass::GetLogicalHeight()
{
	return 720;
}

//-----------------------------------------------------------------------------
// Private functions
//-----------------------------------------------------------------------------
void XuiClass::HandleSignal( BaseSignal &sig )
{
	if (m_factories != NULL)
	{
		// Pass signals down to classes that might care about them
		m_factories->Signal( sig );
	}
}


void XuiClass::RegisterCustomClasses()
{
	m_factories = new XuiFactoryGroup();
}


void XuiClass::SetCustomInputHandler(XuiInputCallback& func)
{
	if (func.IsValid())
	{
		ASSERT_MESSAGE( m_customInputHandler.IsValid() == false, "Custom Xui input handler being overwritten before being cleared" );
		m_customInputHandler = func;
	}
	else
	{
		ClearCustomInputHandler();
	}
}

void XuiClass::ClearCustomInputHandler()
{
	m_customInputHandler.Clear();
}

void XuiClass::HandleXuiInput()
{
/*
	if (!XuiInputIsInhibited())
	{
		XINPUT_KEYSTROKE keyStroke;
		DWORD error = XInputGetKeystroke(XUSER_INDEX_ANY, XINPUT_FLAG_ANYDEVICE, &keyStroke);
		if (error == ERROR_SUCCESS)
		{
			if (m_customInputHandler.IsValid())
			{
				m_customInputHandler.Call(keyStroke);
			}
			else
			{
				XuiProcessInput(&keyStroke);
			}
		}
	}
	
	return;
*/
}

void XuiClass::HandleQueuedAlerts(
	void)
{
	if (m_queuedAlert.IsValid())
	{
		if (--m_queuedAlertDelayTicks<=0)
		{
			HXUIOBJ parentScreen= (m_queuedAlert.hCallingObj!=NULL) ? Xui.GetTopParentScene(m_queuedAlert.hCallingObj, true) : NULL;
			HXUIOBJ alertDialog= Xui.DisplayDialog(ALERT_DIALOG_XUI_RESOURCE_NAME, PlayerId::Invalid, &m_queuedAlert, parentScreen, m_queuedAlert.controllerIndex);
			
			if (alertDialog==NULL)
			{
				ERROR("failed to invoke alert dialog!");
			}
			
			m_queuedAlert.Clear();
			m_queuedAlertDelayTicks= 0;
		}
	}
	
	//###stefan $NOTE this bit is important b/c even though alert dialogs forcibly reload themselves
	// if the system blasts them away, they will not always have input focus when restored, and when
	// that happens you get a non-interactive alert screen on top of the UI.
	// Also, Xui.FindChildren() is slow so be very restrictive on how often this is called
	if (Global.GetActiveMode()->GetClassId() != PlayMode::StaticClassId() &&
		Global.GetActiveMode()->GetClassId() != MapEditorMode::StaticClassId())
	{
		// if there is an alert dialog box active, but it does not have focus, navigate to it
		HXUIOBJ hCanvas= Xui.GetCanvas();
		
		if (hCanvas!=NULL)
		{
			XuiStateObject alertScene= NULL;
			XuiClass::ItemRef itemList[]=
			{
				{&alertScene, ALERT_DIALOG_XUI_SCENE_OBJECT_NAME},
			};
			
			Xui.FindChildren(hCanvas, itemList, countof(itemList), NULL, false);
			// is there an alert dialog active?
			if (alertScene.IsValid())
			{
				// does it NOT have input focus?
				if (XuiElementTreeGetFocus(alertScene)==NULL)
				{
					HRESULT hr= XuiElementSetFocus(alertScene);
					ASSERT(SUCCEEDED(hr));
				}
			}
		}
	}
	
	return;
}

bool XuiClass::XuiInputIsInhibited(
	void) const
{
	bool inhibited= (m_queuedAlert.IsValid() && m_queuedAlertDelayTicks!=0);
	
	return inhibited;
}

void XuiClass::PersistAlertsForScreenTransition( HXUIOBJ saveScene )
{
	HXUIOBJ hCanvas= Xui.GetCanvas();
	
	if (hCanvas!=NULL)
	{
		// we need to forcibly close any active alert screens
		// they will reconstruct themselves on the following game tick
		for (;;)
		{
			XuiStateObject alertScene= NULL;
			XuiClass::ItemRef itemList[]=
			{
				{&alertScene, ALERT_DIALOG_XUI_SCENE_OBJECT_NAME},
			};
			
			Xui.FindChildren(hCanvas, itemList, countof(itemList), NULL, false);
			// is there an alert dialog active?
			if ( alertScene.IsValid() && alertScene != saveScene )
			{
				HRESULT hr= XuiDestroyObject(alertScene);
				ASSERT(SUCCEEDED(hr));
			}
			else
			{
				break;
			}
		}
	}
	
	return;
}

void XuiClass::RegisterCustomFonts(
	void)
{
	const long MAXIMUM_CUSTOM_FONTS= 10;
	const DWORD customFontNameStringId[MAXIMUM_CUSTOM_FONTS]=
	{
		IDS_DEFAULT_FONT_NAME, IDS_CUSTOM_FONT1_NAME, IDS_CUSTOM_FONT2_NAME, IDS_CUSTOM_FONT3_NAME, IDS_CUSTOM_FONT4_NAME,
		IDS_CUSTOM_FONT5_NAME, IDS_CUSTOM_FONT6_NAME, IDS_CUSTOM_FONT7_NAME, IDS_CUSTOM_FONT8_NAME, IDS_CUSTOM_FONT9_NAME,
	};
	const DWORD customFontFileStringId[MAXIMUM_CUSTOM_FONTS]=
	{
		IDS_DEFAULT_FONT_FILE, IDS_CUSTOM_FONT1_FILE, IDS_CUSTOM_FONT2_FILE, IDS_CUSTOM_FONT3_FILE, IDS_CUSTOM_FONT4_FILE,
		IDS_CUSTOM_FONT5_FILE, IDS_CUSTOM_FONT6_FILE, IDS_CUSTOM_FONT7_FILE, IDS_CUSTOM_FONT8_FILE, IDS_CUSTOM_FONT9_FILE,
	};
	
	for (long fontIndex= 0; fontIndex<countof(customFontNameStringId); fontIndex++)
	{
		const WCHAR *fontName = NULL;
		const WCHAR *fontFile = NULL;
		
		bool a = StringTable::FindString(customFontNameStringId[fontIndex], fontName);
		bool b = StringTable::FindString(customFontFileStringId[fontIndex], fontFile);

		if (a && b)
		{
			const WCHAR *fontFilePath= File(fontFile);

			// Register the font.
			TypefaceDescriptor typeface;
			typeface.szTypeface = fontName;
			typeface.szLocator = fontFilePath;
			typeface.szReserved1 = NULL;
			typeface.fBaselineAdjust = 0.0;
			typeface.szFallbackTypeface = NULL;

			// First font in list gets set as defualt
			BOOL bMakeDefaultFont= (fontIndex == 0);
			HRESULT hr= XuiRegisterTypeface(&typeface, bMakeDefaultFont);
			
			if (!SUCCEEDED(hr))
			{
				WARNING("failed to register custom font '%S' for Xui!", fontName);
			}
		}
	}
	
	return;
}

//-----------------------------------------------------------------------------
// Static functions
//-----------------------------------------------------------------------------
void XuiClass::StaticHandleSignal( BaseSignal &sig )
{
	Xui.HandleSignal( sig );
}


static void Xui_SignalHandler( class SignalHandler *self, BaseSignal &sig )
{
	assert( self == &Xui );
	XuiClass::StaticHandleSignal( sig );
}

//-----------------------------------------------------------------------------

#ifndef RETAIL_BUILD

void DebugXui( HXUIOBJ node, int tab )
{
	for (int i=0; i<tab; ++i)
		Debug::Print("  ");
	const WCHAR* name = L"";
	XuiElementGetId(node, &name);
	Debug::Print("XUIOBJ = 0x%X = %S\n", node, name ); 
}

void DebugXuiTree( HXUIOBJ node, int tab=0 )
{
	DebugXui( node, tab );

	HXUIOBJ child = NULL;
	XuiElementGetFirstChild( node, &child );
	while( child != NULL )
	{
		// Recursively look at all objects under the passed in node
		DebugXuiTree( child, tab+1 );
		XuiElementGetNext( child, &child );
	}
}

#endif

//-----------------------------------------------------------------------------

HXUIOBJ FindLastFocus( HXUIOBJ node )
{
	HXUIOBJ result = NULL;
	HXUIOBJ child = NULL;
	XuiElementGetFirstChild( node, &child );
	while( child != NULL )
	{
		DWORD propId = -1;
		XUIElementPropVal propValue;
		XuiObjectGetPropertyId( child, L"DefaultFocus", &propId );

		if (XuiObjectGetProperty(child, propId, 0, &propValue) == S_OK)
		{
			size_t size = 0;
			if (propValue.GetStringLen( &size ) == S_OK)
			{
				if (size > 0)
				{
					result = child;
				}
			}
		}

		// Recursively look at all objects under the passed in node
		HXUIOBJ obj = FindLastFocus( child );
		if( obj != NULL )
		{
			result = obj;
		}

		XuiElementGetNext( child, &child );
	}
	return result;
}

//-----------------------------------------------------------------------------
// public prototypes
//-----------------------------------------------------------------------------

bool NavBackOneScene(
	HXUIOBJ hObj,
	BYTE controllerIndex)
{
	HXUIOBJ hBackObj= FindBack(hObj);
	bool success= false;
	HRESULT hr;
	
	if (hBackObj!=NULL)
	{
		HXUIOBJ back= XuiSceneGetBackScene(hBackObj);
		
		if (back!=NULL)
		{
			hr= XuiSceneNavigateBack(hBackObj, back,  controllerIndex);
			success= SUCCEEDED(hr);
		}
	}
	else
	{
		HXUIOBJ hScene= Xui.GetTopParentScene(hObj, false);
		HXUIOBJ hCanvas= Xui.GetCanvas();
		
		hr= XuiDestroyObject(hScene);
		if (SUCCEEDED(hr))
		{
			// fixup input focus as needed
			if (XuiElementTreeGetFocus(hCanvas)==NULL)
			{
				// no one has focus; give it to the last element with a DefaulFocus property
				// our UI convention is that later scenes are associated with higher priority layers
				HXUIOBJ focus = FindLastFocus( hCanvas );

				if (focus != NULL)
				{
					if (controllerIndex < XUSER_MAX_COUNT)
					{
						hr = XuiElementSetUserFocus( focus, controllerIndex );
					}
					else
					{
						ASSERT( controllerIndex == XUSER_INDEX_ANY );
						hr = XuiElementSetFocus( focus );
					}
					success = SUCCEEDED(hr);
				}
			}
			else
			{
				success = true;
			}
		}
	}
	
	return success;
}

bool NavBackNScenes(
	HXUIOBJ hObj,
	long numberOfScenes,
	BYTE controllerIndex)
{
	bool success;
	
	for (success= true; success && numberOfScenes>0; numberOfScenes--)
	{
		success= NavBackOneScene(hObj, controllerIndex);
	}
	
	return success;
}

void DisplayAlertDialog(
	BYTE controllerIndex,
	HXUIOBJ hCallingObj,
	AlertDialogStyle style,
	DWORD errorMessageId,
	DWORD customTitleId,
	XuiDialogInputStruct *input,
	DWORD customOKButtonStringId,
	DWORD customCancelButtonStringId,
	BYTE returnIndex,
	const wchar_t * errorMessageOverride ) //the user who the focus returns to after the dialog closes
{
	XuiAlertDialogInputStruct alertInput;

	if (input!=NULL)
	{
		alertInput.m_callback= input->m_callback;
	}
	alertInput.controllerIndex= controllerIndex;
	alertInput.hCallingObj= hCallingObj;
	alertInput.style= style;
	alertInput.errorMessageId= errorMessageId;
	alertInput.titleStringId= customTitleId;
	alertInput.customOKButtonStringId= customOKButtonStringId;
	alertInput.customCancelButtonStringId= customCancelButtonStringId;
	alertInput.returnIndex = controllerIndex;
	if( returnIndex != XUSER_INDEX_DEFAULT )
	{
		alertInput.returnIndex = returnIndex;
	}
	if ( errorMessageOverride )
	{
		alertInput.errorMessageOverride = errorMessageOverride;
	}
	
	Xui.QueueAlertDialogInternal(alertInput);
	
	return;
}

//-----------------------------------------------------------------------------

typedef std::vector<HXUIOBJ> HXUIOBJ_LIST;

void XuiClass::ClearInputLocks()
{
	for (BYTE u=0; u<XUSER_MAX_COUNT; ++u)
	{
		m_inputLocks[u].clear();
	}
}

bool XuiClass::IsLocked( BYTE userIndex )
{
	if (userIndex < XUSER_MAX_COUNT)
	{
		HXUIOBJ_LIST& list = m_inputLocks[userIndex];
		return !list.empty();
	}
	else if (userIndex == XUSER_INDEX_ANY)
	{
		for (BYTE u=0; u<XUSER_MAX_COUNT; ++u)
		{
			if (IsLocked(u))
			{
				return true;
			}
		}
	}
	return false;
}

void XuiClass::LockInput( BYTE userIndex, HXUIOBJ hObj )
{
	if (hObj == 0)
	{
		WARNING("XUI handle is null.\n");
		return;
	}
	if (userIndex < XUSER_MAX_COUNT)
	{
		m_inputLocks[userIndex].push_back(hObj);
	}
	else if (userIndex == XUSER_INDEX_ANY)
	{
		for (BYTE u=0; u<XUSER_MAX_COUNT; ++u)
		{
			LockInput(u,hObj);
		}
	}
}

void XuiClass::UnlockInput( BYTE userIndex, HXUIOBJ hObj )
{
	if (hObj == 0)
	{
		WARNING("XUI handle is null.\n");
		return;
	}
	if (userIndex < XUSER_MAX_COUNT)
	{
		HXUIOBJ_LIST& list = m_inputLocks[userIndex];
		for (HXUIOBJ_LIST::iterator it= list.begin(); it!=list.end(); ++it)
		{
			if (*it == hObj)
			{
				list.erase( it );
				return;
			}
		}
		WARNING("Already unlocked input?\n");
	}
	else if (userIndex == XUSER_INDEX_ANY)
	{
		for (BYTE u=0; u<XUSER_MAX_COUNT; ++u)
		{
			UnlockInput(u,hObj);
		}
	}
}
