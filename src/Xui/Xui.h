#pragma once
//XXX
//#if 1

//#include <Xui.h>
#include "CustomXuiClass.h"
#include "Util\BaseSignal.h"
#include "Util\Events.h"
#include "UI\strings.h"

/* ---------- constants */

// define this to use the new lobby UI
#define USE_NEW_PREGAME_LOBBY_SCREEN	1

struct AlertDialogStyleEnum
{
	enum Enum
	{
		OK,
		OKCancel,
		TrialVersionBlocked,
	};
};
typedef AlertDialogStyleEnum::Enum AlertDialogStyle;

#define DEFAULT_BUTTON_LABEL_STRING_ID		((DWORD)-1L)
#define DEFAULT_ALERT_TITLE_STRING_ID		((DWORD)-1L)
#define XUSER_INDEX_DEFAULT					0x000000FC

/* ---------- structures */

struct PlayerId;

// Singleton
extern class XuiClass Xui;

struct XuiDialogReturnStruct;
typedef BaseFunctor1<XuiDialogReturnStruct&> XuiDialogCallback;
struct XuiDialogInputStruct
{
	XuiDialogCallback m_callback;

	// added m_mapname for naming of maps when saving maps from the mapeditor
	// on 360, this is handled by an OS library popup dialog, but on pc,
	// need someway to get the mapname for saving
	std::wstring m_mapname;			
};

// piggy-back some extra data on the dialog input
struct XuiAlertDialogInputStruct : public XuiDialogInputStruct
{
	BYTE controllerIndex; // user to whom this error message applies
	BYTE returnIndex; // user to whom the focus returns to after the dialog closes
	HXUIOBJ hCallingObj; // the invoking UI object
	AlertDialogStyle style;
	DWORD errorMessageId;
	DWORD titleStringId;
	DWORD customOKButtonStringId;
	DWORD customCancelButtonStringId;

	std::wstring errorMessageOverride;

	bool IsValid() const
	{
		return (errorMessageId != IDS_UNKNOWN);
	}

	void Clear()
	{
		controllerIndex = XUSER_INDEX_ANY; // user to whom this error message applies
		returnIndex = XUSER_INDEX_ANY;
		hCallingObj = NULL; // the invoking UI object
		style = AlertDialogStyle::OK;
		errorMessageId = IDS_UNKNOWN;
		titleStringId = IDS_UNKNOWN;
		customOKButtonStringId = DEFAULT_BUTTON_LABEL_STRING_ID;
		customCancelButtonStringId = DEFAULT_BUTTON_LABEL_STRING_ID;
		errorMessageOverride.clear();
	}
};

/* ---------- macros */

// we need to trap XuiSceneNavigateFirst() in order to persist error dialogs
#undef XuiSceneNavigateFirst
#define XuiSceneNavigateFirst Xui.PlunderSceneNavigateFirst

//-----------------------------------------------------------------------------

typedef BaseFunctor1<XINPUT_KEYSTROKE&> XuiInputCallback;

//-----------------------------------------------------------------------------

class XuiClass : public SignalHandler
{
	DEFINE_CLASS_ID(XuiClass)

public: // Public functions ---------------------------------------------------

	XuiClass();
	~XuiClass();
	HRESULT Init( const D3DPRESENT_PARAMETERS * d3dpp );
	HXUIOBJ GetCanvas();
	HXUIOBJ GetLayer( unsigned layer );
	HXUIDC GetContext();
	void ResetCanvas();

	// returns true if any multi-bit is set
	bool IsLocked( BYTE userIndex );
	void LockInput( BYTE userIndex, HXUIOBJ hObj );
	void UnlockInput( BYTE userIndex, HXUIOBJ hObj );
	void ClearInputLocks();

	void SetPackage( const char* xzpFilename );
	void SetDirectory( const char * directory ) {}
	LPCWSTR File( const char* file );
	LPCWSTR File( const WCHAR *file );

	//DialogCreate is for special case XUI classes [CustomXuiDialog] which require
	//a callback as a parameter upon creation.

	HXUIOBJ DisplayDialog(const char* filename, PlayerId playerId, XuiDialogInputStruct *input, HXUIOBJ hCur, BYTE userIndex );

	HXUIOBJ SceneCreate( const char* filename, PlayerId ownerId, void* initData=NULL );
	PlayerId GetSceneOwner( HXUIOBJ obj );
	PlayerId GetCreator() { return m_currentCreator; }
	void Cleanup( Player *player );
	XuiStateObject FindChild( HXUIOBJ obj, const WCHAR* elementName );
	
	HRESULT PlunderSceneNavigateFirst(HXUIOBJ hParent, HXUIOBJ hFirst, BYTE userIndex= XUSER_INDEX_FOCUS);

	struct ItemRef
	{
		XuiStateObject* Object;
		const char* Name;
		DWORD StringId;
	};

	// find a list of child objects
	void FindDirectChildren(HXUIOBJ root, ItemRef* itemList, int numItems, XuiObjectDescriptionMap* descriptions = NULL, bool errorOnMissingElements=true)
	{
		bool recurse = false;
		FindChildren(root,itemList,numItems,descriptions,errorOnMissingElements,recurse);
	}
	void FindChildren(HXUIOBJ root, ItemRef* itemList, int numItems, XuiObjectDescriptionMap* descriptions = NULL, bool errorOnMissingElements=true, bool recurse=true);
	void SubFind(HXUIOBJ sub, ItemRef* itemList, int numItems, XuiObjectDescriptionMap* descriptions, bool recurse);
	
	// find the top-most parent scene, optionally prefering the TitleSafe scene if found
	HXUIOBJ GetTopParentScene(HXUIOBJ hObj, bool bPreferTitleSafeScene);
	
	void Update();
	void Render();
	
	void QueueAlertDialogInternal(XuiAlertDialogInputStruct &dialogInput);

	///<summary>
	///If play is true UpdateAnimation will play the animation if and only if the obj is not already animating.
	///if play is false UpdateAnimation will stop the animation if and only if the obj is currently animating.
	///Returns true if the animation started playing, otherwise returns false.
	///</summary>
	bool UpdateAnimation( HXUIOBJ obj, LPCWSTR namedFrame, bool play );
	//returns true of the given named frame is playing returns true, otherwise returns false
	bool IsAnimationPlaying( HXUIOBJ obj, LPCWSTR namedFrame );
	bool IsAnimating( HXUIOBJ obj );
	void PlayAnimation( HXUIOBJ obj, LPCWSTR namedFrame, float startTime = 0.0f );
	bool StopAnimation( HXUIOBJ obj );

	void	CalculateScalers( void );
	Vector2 ScreenToXui( Vector2 pos );
	Vector2 XuiToScreen( Vector2 pos );
	int GetLogicalWidth();
	int GetLogicalHeight();
	int GetPhysicalWidth() { return m_backBufferWidth; }
	int GetPhysicalHeight() { return m_backBufferHeight; }
	float GetXuiToScreenScalerX() const;
	float GetXuiToScreenScalerY() const;

	float GetScreenScale() { return ScreenToXuiScalerX; }
	
	void RegisterCustomFonts(void);

	void SetCustomInputHandler(XuiInputCallback& func);
	void ClearCustomInputHandler();

	// Todo: Make private?
	std::map<HXUIOBJ, PlayerId> m_uiOwnerMap;

	EventSource UpdateSource;

	bool IsAlertQueued() const
	{
		return m_queuedAlert.IsValid();
	}

public: // Static public functions --------------------------------------------
	static void StaticHandleSignal( BaseSignal &sig );

private: // Private functions -------------------------------------------------
	void HandleSignal( BaseSignal &sig );
	void RegisterCustomClasses();
	void HandleXuiInput();
	void HandleQueuedAlerts(void);
	
	bool XuiInputIsInhibited(void) const;
	void PersistAlertsForScreenTransition( HXUIOBJ saveScene );

private: // Private variables -------------------------------------------------
	void *m_xzpBuffer;
	DWORD m_xzpBufferSize;

	HXUIOBJ phCanvas;
	HXUIDC phdc;

	//we should no longer nav from the canvas, instead we should do so from a layer
	//this way we have at least some modicum of control over the z placement of scenes.
	HXUIOBJ m_layer0; //(Giant Squid layer) -> Most stuff goes here, MiniStats, Title Menu screens, etc
	HXUIOBJ m_layer1; //(Antelope Layer) -> For HUD (goes ontop of mini stats)
	HXUIOBJ m_layer2; //(Eagle Layer) -> For dialogs, pop-ups, etc
	HXUIOBJ m_layer3; //(Pterodactyl Layer) -> For high priority dialogs, loading notifications, etc

	unsigned int m_backBufferWidth;
	unsigned int m_backBufferHeight;

	float ScreenToXuiScalerX;
	float ScreenToXuiScalerY;
	float XuiToScreenScalerX;
	float XuiToScreenScalerY;

	class XuiFactoryGroup* m_factories;

	PlayerId m_currentCreator;
	
	XuiAlertDialogInputStruct m_queuedAlert;
	long m_queuedAlertDelayTicks;

	// bit field set when player input is disabled by some panel
	std::vector<HXUIOBJ> m_inputLocks[XUSER_MAX_COUNT];

	XuiInputCallback m_customInputHandler;
};


//-----------------------------------------------------------------------------
// Inline implementations
//-----------------------------------------------------------------------------

inline HXUIOBJ XuiClass::GetCanvas()
{
	return phCanvas;
}

inline HXUIOBJ XuiClass::GetLayer( unsigned layer )
{
	if( !XuiHandleIsValid(m_layer0) || !XuiHandleIsValid(m_layer1) || !XuiHandleIsValid(m_layer2) || !XuiHandleIsValid(m_layer3) )
	{
		XuiDestroyObject(m_layer0);
		XuiDestroyObject(m_layer1);
		XuiDestroyObject(m_layer2);
		XuiDestroyObject(m_layer3);
		m_layer0 = SceneCreate("Layer.xur", PlayerId::Invalid);
		m_layer1 = SceneCreate("Layer.xur", PlayerId::Invalid);
		m_layer2 = SceneCreate("Layer.xur", PlayerId::Invalid);
		m_layer3 = SceneCreate("Layer.xur", PlayerId::Invalid);
		ASSERT(m_layer0 != NULL && m_layer1 != NULL && m_layer2 != NULL && m_layer3 != NULL );

		HRESULT hr = XuiSceneNavigateFirst( phCanvas, m_layer0, XUSER_INDEX_ANY );
		ASSERT(hr == S_OK);
		hr = XuiSceneNavigateFirst( phCanvas, m_layer1, XUSER_INDEX_ANY );
		ASSERT(hr == S_OK);
		hr = XuiSceneNavigateFirst( phCanvas, m_layer2, XUSER_INDEX_ANY );
		ASSERT(hr == S_OK);
		hr = XuiSceneNavigateFirst( phCanvas, m_layer3, XUSER_INDEX_ANY );
		ASSERT(hr == S_OK);
	}
	switch(layer)
	{
	case 0: 
		{
			return m_layer0;
		}
	case 1: 
		{

			return m_layer1;
		}
	case 2: 
		{
			return m_layer2;
		}
	case 3: 
		{
			return m_layer3;
		}
	}

	return NULL;
}

inline HXUIDC XuiClass::GetContext()
{
	return phdc;
}

inline float XuiClass::GetXuiToScreenScalerX() const
{
	return XuiToScreenScalerX;
}

inline float XuiClass::GetXuiToScreenScalerY() const
{
	return XuiToScreenScalerY;
}


/* ---------- public prototypes */

bool NavBackOneScene(HXUIOBJ hObj, BYTE controllerIndex);
bool NavBackNScenes(HXUIOBJ hObj, long numberOfScenes, BYTE controllerIndex);

void DisplayAlertDialog(
	BYTE controllerIndex, // user to whom this error message applies
	HXUIOBJ hCallingObj, // the invoking UI object
	AlertDialogStyle style,
	DWORD errorMessageId, // your error message
	DWORD customTitleId= DEFAULT_ALERT_TITLE_STRING_ID, // custom Title, or -1 to use default Xui content
	XuiDialogInputStruct *input= NULL, // dialog input (callback); NULL for fire & forget
	DWORD customOKButtonStringId= DEFAULT_BUTTON_LABEL_STRING_ID, // custom OK button label, or -1 to use default Xui content
	DWORD customCancelButtonStringId= DEFAULT_BUTTON_LABEL_STRING_ID, // custom Cancel button label, or -1 to use default Xui content
	BYTE returnIndex = XUSER_INDEX_DEFAULT, //user to whom focus returns to after this error message closes, defaults to the user who has control of the dialog
	const wchar_t * errorMessageOverride = NULL
	);
