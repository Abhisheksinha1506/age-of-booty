// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#pragma once


#include <math.h>

#include <map>
#include <list>
#include <vector>
#include <string>

#define _NO_INTRINSICS_

#include <winsock2.h>	// gotta do this to avoid conflicts with winsock.h

#include <d3d9.h>
#include <d3dx9.h>
#include <XInput.h>
//#include <math.h>
//#include <assert.h>
#include <string.h>

#include "ATG\AtgApp.h"

/* ---------- build configuration */

/*
	You must define one of the following for a given game project configuration:
	DEBUG_BUILD - for debugging; unoptimized build; dev warnings, errors, assertions and debug spew enabled
	PROFILE_BUILD - for profiling; optimized build; dev warnings, errors, and debug spew enabled (no assertions)
	RELEASE_BUILD - close to the shipping game; optimized build; dev warnings, errors, assertions and debug spew still enabled
	RETAIL_BUILD - the shipping game; optimized build; no dev warnings, errors, assertions or debug spew
*/

#undef DEBUG_OUTPUT_ENABLED
#undef STD_ASSERTS_ENABLED // assert()
#undef ATG_ASSERTS_ENABLED // ASSERT()
#undef WARNINGS_ENABLED
#undef ERRORS_ENABLED
#undef _DEBUG
#undef NDEBUG

#if defined(DEBUG_BUILD)
	#define DEBUG_OUTPUT_ENABLED	1 // debug spew enabled
	#define STD_ASSERTS_ENABLED		1 // std asserts enabled (NOTE: requires linking w/ libcmtd.lib on xbox)
	#define ATG_ASSERTS_ENABLED		1 // ATG ASSERTs enabled
	#define WARNINGS_ENABLED		1 // warnings enabled
	#define ERRORS_ENABLED			1 // errors enabled
#elif defined (PROFILE_BUILD)
	#define DEBUG_OUTPUT_ENABLED	1 // debug spew enabled
	//#define STD_ASSERTS_ENABLED	1 // std asserts disabled (NOTE: requires linking w/ libcmtd.lib on xbox)
	//#define ATG_ASSERTS_ENABLED	1 // ATG ASSERTs enabled
	#define WARNINGS_ENABLED		1 // warnings enabled
	#define ERRORS_ENABLED			1 // errors enabled
#elif defined(RELEASE_BUILD)
	#define DEBUG_OUTPUT_ENABLED	1 // debug spew enabled
	//#define STD_ASSERTS_ENABLED	1 // std asserts enabled (NOTE: requires linking w/ libcmtd.lib on xbox)
	#define ATG_ASSERTS_ENABLED		1 // ATG ASSERTs enabled
	#define WARNINGS_ENABLED		1 // warnings enabled
	#define ERRORS_ENABLED			1 // errors enabled
#elif defined(RETAIL_BUILD)
	// everything disabled
	//#define DEBUG_OUTPUT_ENABLED	1 // debug spew disabled
	//#define STD_ASSERTS_ENABLED	1 // std asserts disabled (NOTE: requires linking w/ libcmtd.lib on xbox)
	//#define ATG_ASSERTS_ENABLED	1 // ATG ASSERTs enabled
	//#define WARNINGS_ENABLED		1 // warnings disabled
	//#define ERRORS_ENABLED		1 // errors disabled
#else // unknown build configuration
	#error unknown build configuration; must be one of: DEBUG_BUILD, PROFILE_BUILD, RELEASE_BUILD, RETAIL_BUILD
#endif // build configuration

#if defined(STD_ASSERTS_ENABLED)
	#define _DEBUG					1
#else //!STD_ASSERTS_ENABLED
	#define NDEBUG					1
#endif //STD_ASSERTS_ENABLED

/* ---------- common system headers */



//#if defined(ATG_ASSERTS_ENABLED)
//#include "ATG\AtgUtil.h"
//#endif //ATG_ASSERTS_ENABLED

/* ---------- compiler settings */

// Ignore warning about fully qualified enums
#pragma warning( disable: 4482 )

/* ---------- constants */

const int MAX_INT = 0x7FFFFFFF;		//  2,147,483,647
const int MIN_INT = 0x80000000;		// -2,147,483,648

/* ---------- macros */

#undef ERROR

#if defined(DEBUG_OUTPUT_ENABLED)
extern void PreAssert( const char* file, int line );
extern void DebugShowError( const char* strFormat, ... );
#endif //DEBUG_OUTPUT_ENABLED

#if defined(WARNINGS_ENABLED)
	#define WARNING		ATG::DebugSpew( "%s(%d): warning: ", __FILE__, __LINE__ ), ATG::DebugSpewEOL
#else //!WARNINGS_ENABLED
	#define WARNING(format, ...)	do{}while(0)
#endif //WARNINGS_ENABLED

#if defined(ERRORS_ENABLED)
	#define ERROR		PreAssert(__FILE__,__LINE__), DebugShowError
	#define FATAL		PreAssert(__FILE__,__LINE__), DebugShowError
#else //!ERRORS_ENABLED
	#define ERROR(format, ...)		do{}while(0)
	#define FATAL(format, ...)		do{}while(0)
#endif //ERRORS_ENABLED

#if defined(ATG_ASSERTS_ENABLED)
	#define ASSERT( cond ) \
		{ if((cond)==false) {PreAssert(__FILE__,__LINE__); DebugShowError(#cond); } }
	#define ASSERT_MESSAGE( cond, message ) \
		{ if((cond)==false) { PreAssert(__FILE__,__LINE__); DebugShowError("%s\n%s",#cond,message); } }
	#define assert ASSERT
#else //!ATG_ASSERTS_ENABLED
	#define ASSERT( cond ) do{}while(0)
	#define ASSERT_MESSAGE( cond, message )	do{}while(0)
	#define assert ASSERT
#endif //ATG_ASSERTS_ENABLED

#define countof(x) (sizeof(x)/sizeof((x)[0]))

#define FOREACH(ListType,_list,it) \
	for (ListType::iterator it=_list.begin(); it!=_list.end(); ++it)

#define FOREACH_const(ListType,_list,it) \
	for (ListType::const_iterator it=_list.begin(); it!=_list.end(); ++it)

#define wstricmp lstrcmpiW
#define wstrcpy lstrcpyW
#define wstrncpy lstrcpynW

inline float frand() // 0..1
{
	int r = rand() & RAND_MAX;
	return float(r) / RAND_MAX;
}

/* ---------- structures */


#define XMASSERT assert

// TODO: reference additional headers your program requires here

//
// Gamespy stuff
//
#include <Gamespy/common/gsPlatform.h>

// quick hack typedefs for Win32 to get things compiling...

template <typename T> class D3DWrapper
{
protected:
	T * mPtr;

public:
	D3DWrapper<T>() : mPtr(NULL) {}
	D3DWrapper<T>( T * ptr ) : mPtr(ptr) {}
	~D3DWrapper<T>() { mPtr = NULL; }

	T * operator ->()
	{
		return mPtr;
	}

	operator T * () 
	{
		return mPtr;
	}
	
};

typedef IDirect3DDevice9				D3DDevice;
typedef IDirect3DResource9*				D3DResource;
typedef IDirect3DBaseTexture9			D3DBaseTexture;
typedef IDirect3DTexture9				D3DTexture;
typedef IDirect3DSurface9				D3DSurface;
typedef IDirect3DCubeTexture9*			D3DCubeTexture;
typedef IDirect3DVolumeTexture9*		D3DVolumeTexture;
typedef IDirect3DVertexBuffer9*			D3DVertexBuffer;
typedef IDirect3DIndexBuffer9*			D3DIndexBuffer;
typedef IDirect3DVertexDeclaration9		D3DVertexDeclaration;
typedef IDirect3DVertexShader9			D3DVertexShader;
typedef IDirect3DPixelShader9			D3DPixelShader;
typedef ID3DXEffect						FXLEffect;
typedef ID3DXEffectPool					FXLEffectPool;
typedef D3DXHANDLE						FXLHANDLE;
typedef D3DXVECTOR4						FXLVECTOR;

typedef D3DXTECHNIQUE_DESC	FXLTECHNIQUE_DESC;
typedef D3DXEFFECT_DESC		FXLEFFECT_DESC;
typedef D3DXPARAMETER_DESC	FXLPARAMETER_DESC;

#define D3DCOLOR_GETRED(c) (((c)>>16)&0xff)
#define D3DCOLOR_GETGREEN(c) (((c)>>8)&0xff)
#define D3DCOLOR_GETBLUE(c) ((c)&0xff)
#define D3DCOLOR_GETALPHA(c) (((c)>>24)&0xff)

#undef ZeroMemory

inline void ZeroMemory( void * dst, size_t size )
{
	memset( dst, 0, size );
}

inline void XMemCpy( void * dst, const void * src, size_t size )
{
	memcpy( dst, src, size );
}



typedef ULONGLONG XUID;
const XUID INVALID_XUID = 0;

inline bool IsEqualXUID( XUID x1, XUID x2 )
{
	return x1 == x2;
}

class XOVERLAPPED
{
public:
	HANDLE hEvent;
	DWORD InternalHigh;
};
typedef XOVERLAPPED * PXOVERLAPPED;

#define XUSER_INDEX_FOCUS (0)
#define XUSER_NAME_SIZE	(16)
#define XUSER_INFO_FLAG_GUEST	(5)


typedef struct _XUSER_DATA
{
    BYTE                                type;

    union
    {
        LONG                            nData;     // XUSER_DATA_TYPE_INT32
        LONGLONG                        i64Data;   // XUSER_DATA_TYPE_INT64
        double                          dblData;   // XUSER_DATA_TYPE_DOUBLE
        struct                                     // XUSER_DATA_TYPE_UNICODE
        {
            DWORD                       cbData;    // Includes null-terminator
            LPWSTR                      pwszData;
        } string;
        FLOAT                           fData;     // XUSER_DATA_TYPE_FLOAT
        struct                                     // XUSER_DATA_TYPE_BINARY
        {
            DWORD                       cbData;
            PBYTE                       pbData;
        } binary;
        FILETIME                        ftData;    // XUSER_DATA_TYPE_DATETIME
    };
} XUSER_DATA, *PXUSER_DATA;

typedef DWORD* PXUSER_PROPERTY;
typedef DWORD* PXUSER_CONTEXT;

typedef enum _XUSER_PROFILE_SOURCE
{
    XSOURCE_NO_VALUE = 0,
    XSOURCE_DEFAULT,
    XSOURCE_TITLE,
    XSOURCE_PERMISSION_DENIED,
} XUSER_PROFILE_SOURCE;


typedef struct _XUSER_PROFILE_SETTING
{
    XUSER_PROFILE_SOURCE    source;

    union                                   // Used only on read, ignored for write
    {
        DWORD               dwUserIndex;    // Valid only after local read
        XUID                xuid;           // Valid only after online read
    } user;

    DWORD                   dwSettingId;

    XUSER_DATA              data;
} XUSER_PROFILE_SETTING, *PXUSER_PROFILE_SETTING;


typedef DWORD XUSER_READ_PROFILE_SETTING_RESULT;

inline bool XHasOverlappedIoCompleted( XOVERLAPPED * h ) { return true; }

#define XCONTENT_MAX_DISPLAYNAME_LENGTH 128
#define XCONTENT_MAX_FILENAME_LENGTH    256	
#define XCONTENTDEVICE_MAX_NAME_LENGTH  27


typedef DWORD XCONTENTDEVICEID;

struct XCONTENT_DATA
{
    XCONTENTDEVICEID                    DeviceID;
	char	szFileName[XCONTENT_MAX_FILENAME_LENGTH];
	wchar_t szDisplayName[XCONTENT_MAX_DISPLAYNAME_LENGTH];
	DWORD	dwContentType;
};

#define XCONTENTFLAG_OPENALWAYS 1

const XCONTENTDEVICEID XCONTENTDEVICE_ANY = 0;

const int XCONTENTTYPE_SAVEDGAME = 1;

typedef WORD  XNKID;
typedef DWORD XNKEY;
typedef struct 
{
	int	ipAddress;
	int port;
} XNADDR;

typedef DWORD XNQOS;

typedef DWORD XUSER_CONTEXT;

typedef struct _XSESSION_INFO
{
    XNKID sessionID;                // 8 bytes
    XNADDR hostAddress;             // 36 bytes
    XNKEY keyExchangeKey;           // 16 bytes
} XSESSION_INFO, *PXSESSION_INFO;


typedef XSESSION_INFO * PXSESSION_INFO;

typedef struct _XSESSION_SEARCHRESULT
{
	DWORD			dwOpenPublicSlots;
	XSESSION_INFO	info;
} XSESSION_SEARCHRESULT;

typedef XSESSION_SEARCHRESULT * PXSESSION_SEARCHRESULT;

const DWORD X_CONTEXT_PRESENCE = 0;
const DWORD STATS_VIEW_GAMES_WON = 0;

const DWORD		XBDM_NOERR	= 1;
const DWORD		XBDM_INVALIDARG = 64;
const DWORD		XBDM_READYFORBIN = 256;
const DWORD		XBDM_BINRESPONSE = 512;
const DWORD		XBDM_ENDOFLIST = 1024;

// stuff in Network
typedef	 DWORD XUSER_SIGNIN_STATE;

const int		XNOTIFY_ALL = 0;
//const int		XUSER_MAX_COUNT = 1;
const int		eXUserSigninState_NotSignedIn = 0;
const int		eXUserSigninState_SignedInLocally = 1;
const int		eXUserSigninState_SignedInToLive = 2;
const int		XONLINE_E_MATCH_PARAM_MISSING = 0xFFFFFFFF;

const int		XN_SYS_SIGNINCHANGED = 0;
const int		XN_SYS_UI = 1;
const int		XN_LIVE_CONNECTIONCHANGED = 2;
const int		XN_SYS_STORAGEDEVICESCHANGED = 3;
const int		XN_FRIENDS_PRESENCE_CHANGED = 4;
const int		XN_LIVE_INVITE_ACCEPTED = 5;
const DWORD		XNET_ETHERNET_LINK_ACTIVE = 0xFFFF;
const DWORD		XNET_GET_XNADDR_PENDING = 0xDDDD;
const DWORD		XNET_GET_XNADDR_NONE = 0xCDCD;

const DWORD		SESSION_MATCH_QUERY_FIND_MATCHES = 0;

const DWORD		X_CONTEXT_GAME_TYPE				= 0;
const DWORD		X_CONTEXT_GAME_MODE				= 1;
const DWORD		CONTEXT_MATCH_TYPE				= 2;
const DWORD		CONTEXT_NAT_TYPE				= 3;

const DWORD		CONTEXT_GAME_MODE_2V2				= 1;
const DWORD		CONTEXT_GAME_MODE_PRIVATE_MATCH		= 2;
const DWORD		X_CONTEXT_GAME_TYPE_RANKED			= 3;
const DWORD		X_CONTEXT_GAME_TYPE_STANDARD		= 4;
const DWORD		CONTEXT_GAME_MODE_OFFICIAL_MATCH	= 5;
const DWORD		CONTEXT_GAME_MODE_SINGLE_PLAYER		= 6;
const DWORD		CONTEXT_GAME_MODE_SYSTEM_LINK		= 7;




const DWORD		XSESSION_CREATE_SINGLEPLAYER_WITH_STATS			= 0x001;
const DWORD		XSESSION_CREATE_SYSTEMLINK						= 0x002;
const DWORD		XSESSION_CREATE_HOST							= 0x004;
const DWORD		XSESSION_CREATE_JOIN_IN_PROGRESS_DISABLED		= 0x008;
const DWORD		XSESSION_CREATE_USES_ARBITRATION				= 0x010;
const DWORD		XSESSION_CREATE_JOIN_VIA_PRESENCE_FRIENDS_ONLY	= 0x020;
const DWORD		XSESSION_CREATE_JOIN_VIA_PRESENCE_DISABLED		= 0x040;
const DWORD		XSESSION_CREATE_INVITES_DISABLED				= 0x080;
const DWORD		XSESSION_CREATE_LIVE_MULTIPLAYER_STANDARD		= 0x100;

const DWORD		XSHOWMARKETPLACEUI_ENTRYPOINT_CONTENTLIST = 0;

// made up struct to make XUSER_PROPERTY WORK
struct XUSER_VALUE
{
	INT64	i64Data;
	DWORD	type;
};

struct XUSER_PROPERTY
{
	DWORD		dwPropertyId;
	XUSER_VALUE	value;
};

struct XUSER_ACHIEVEMENT
{
	DWORD	dwUserIndex;
	DWORD	dwAchievementId;
};

struct XSESSION_VIEW_PROPERTIES
{
	DWORD				dwViewId;
	DWORD				dwNumProperties;
	XUSER_PROPERTY*		pProperties;
};

// stub out functions from some XLib
inline HANDLE				XNotifyCreateListener( int val ){ return NULL; }
XUSER_SIGNIN_STATE	XUserGetSigninState( int user );
HRESULT				XUserGetName( DWORD index, LPWSTR array, int arraySize );
HRESULT				XUserSetName( DWORD index, LPCWSTR name, DWORD signInState );


inline bool					XNotifyGetNext( HANDLE handle, int val, DWORD* msg, ULONG_PTR* param ){ return false; }
inline DWORD				XNetGetEthernetLinkStatus(){ return 1; }
inline HRESULT				XNetRegisterKey(const XNKID* kid, const XNKEY* key){ return 0; }
inline HRESULT				XNetCreateKey(const XNKID* kid, XNKEY* key){ return 0; }
inline HRESULT				XNetUnregisterKey( const XNKID* kid ){ return 0; }
HRESULT						XNetXnAddrToInAddr( const XNADDR* host, const XNKID* sid, IN_ADDR* hostAddr);
HRESULT						XNetInAddrToXnAddr( IN_ADDR hostAddr, XNADDR* host, const XNKID* sid);
inline HRESULT				XNetGetTitleXnAddr( XNADDR* addr ){ return 0; }
inline void					XNetRandom( BYTE* byte, size_t size ){}
DWORD						XUserSetContext( BYTE user, DWORD context, DWORD value );
inline DWORD				XUserSetContextEx( BYTE user, DWORD gameTypeA, DWORD gameTypeB, void *ptr ){ return S_OK; }
DWORD				XSessionCreate( DWORD sessionType, BYTE user,  DWORD a, DWORD b, ULONGLONG* ss, XSESSION_INFO* si, XOVERLAPPED* h1, HANDLE* nshandle );
DWORD				XSessionJoinLocal( HANDLE nshandle, int listsSize, const DWORD* userList, const BOOL* privList, void* a );
DWORD				XSessionLeaveLocal( HANDLE hSession, DWORD dwUserCount, const DWORD* pdwUserIndexes, PXOVERLAPPED pXOverlapped = NULL );
DWORD				XSessionLeaveRemote( HANDLE hSession, DWORD dwXuidCount,const XUID* pXuids, PXOVERLAPPED pXOverlapped = NULL );
DWORD				XSessionJoinRemote( HANDLE nshandle, int listsSize, const XUID* userList, const BOOL* privList, void* a );
DWORD				XSessionStart( HANDLE nshandle, int unused, void* xoverlapped );
DWORD				XSessionWriteStats( HANDLE nshandle, const XUID xuid, DWORD numViews, const XSESSION_VIEW_PROPERTIES* pViews, XOVERLAPPED* pXOverlapped );
DWORD				XSessionFlushStats( HANDLE nshandle, XOVERLAPPED* pXOverlapped );
DWORD				XSessionEnd( HANDLE nshandle, void* a );
DWORD				XSessionDelete( HANDLE nshandle, void* a );
DWORD				XSessionModify ( HANDLE hSession, DWORD dwFlags, DWORD dwMaxPublicSlots, DWORD dwMaxPrivateSlots, PXOVERLAPPED pXOverlapped = NULL );

HRESULT XUserMuteListQuery( DWORD local_user, XUID remote_xuid, BOOL * muted );

struct XSESSION_SEARCHRESULT_HEADER
{
	int		dwSearchResults;
	DWORD * pResults;
	//		pResults[]

};

typedef XSESSION_SEARCHRESULT_HEADER * PXSESSION_SEARCHRESULT_HEADER;

DWORD				XSessionSearchEx( DWORD dwProcedureIndex, DWORD dwUserIndex, DWORD dwNumResults, DWORD dwNumUsers, WORD wNumProperties, WORD wNumContexts, PXUSER_PROPERTY pSearchProperties, PXUSER_CONTEXT pSearchContexts, DWORD* pcbResultsBuffer, PXSESSION_SEARCHRESULT_HEADER pSearchResults, PXOVERLAPPED pXOverlapped = NULL );

typedef DWORD XSESSION_REGISTRATION_RESULTS;
typedef XSESSION_REGISTRATION_RESULTS * PXSESSION_REGISTRATION_RESULTS;

typedef enum _XSESSION_STATE
{
    XSESSION_STATE_LOBBY = 0,              // Session is newly created
    XSESSION_STATE_REGISTRATION,           // Session is registering with arbitration
    XSESSION_STATE_INGAME,                 // Start has been called
    XSESSION_STATE_REPORTING,              // End has been called, uploading stats
    XSESSION_STATE_DELETED                 // Delete has been called, session is invalid
} XSESSION_STATE;


typedef struct _XSESSION_MEMBER
{
    XUID                xuidOnline;
    DWORD               dwUserIndex;
    DWORD               dwFlags;
} XSESSION_MEMBER;


typedef struct _XSESSION_LOCAL_DETAILS
{
    DWORD               dwUserIndexHost;      // Only valid if the host is local to the console
    DWORD               dwGameType;
    DWORD               dwGameMode;
    DWORD               dwFlags;
    DWORD               dwMaxPublicSlots;
    DWORD               dwMaxPrivateSlots;
    DWORD               dwAvailablePublicSlots;
    DWORD               dwAvailablePrivateSlots;
    DWORD               dwActualMemberCount;
    DWORD               dwReturnedMemberCount;
    XSESSION_STATE      eState;
    ULONGLONG           qwNonce;
    XSESSION_INFO       sessionInfo;
    XNKID               xnkidArbitration;

    XSESSION_MEMBER*    pSessionMembers;
} XSESSION_LOCAL_DETAILS;

DWORD				XSessionGetDetails( HANDLE hSession, DWORD* pcbResultsBuffer, XSESSION_LOCAL_DETAILS* pSessionDetails, PXOVERLAPPED pXOverlapped = NULL );

inline HRESULT				DmRegisterCommandProcessor( const char *gc, void *a ){return XBDM_NOERR; }
inline void				DmSendNotificationString( const char* str ){}

struct DM_CMDCONT
{
	BYTE*	Buffer;
	DWORD	BufferSize;
	DWORD	BytesRemaining;
	DWORD	DataSize;
	void*	HandlingFunction;
	void*	CustomData;
};
typedef DM_CMDCONT*		PDM_CMDCONT;


const int	XUSER_INDEX_NONE = 0xFE;

const int	CONTEXT_PRESENCE_MAIN_MENU = 64;
const int	CONTEXT_PRESENCE_MULTIPLAYER_LOBBY = 128;
const int   CONTEXT_PRESENCE_IN_GAME = 512;

const int	ACHIEVEMENT_ACHIEVEMENT_01 = 0;
const int	ACHIEVEMENT_ACHIEVEMENT_02 = 1;
const int	ACHIEVEMENT_ACHIEVEMENT_03 = 2;
const int	ACHIEVEMENT_ACHIEVEMENT_04 = 3;
const int	ACHIEVEMENT_ACHIEVEMENT_05 = 4;
const int	ACHIEVEMENT_ACHIEVEMENT_06 = 5;
const int	ACHIEVEMENT_ACHIEVEMENT_07 = 6;
const int	ACHIEVEMENT_ACHIEVEMENT_08 = 7;
const int	ACHIEVEMENT_ACHIEVEMENT_09 = 8;
const int	ACHIEVEMENT_ACHIEVEMENT_10 = 9;
const int	ACHIEVEMENT_ACHIEVEMENT_11 = 10;
const int	ACHIEVEMENT_ACHIEVEMENT_12 = 11;

const int	PROPERTY_SHOTS_FIRED	= 1024;
const int	PROPERTY_GAMES_WON		= 2048;

const int	XUSER_DATA_TYPE_INT64	= 2;


DWORD XUserWriteAchievements( int nAchievements, XUSER_ACHIEVEMENT* xa, void* a );
HRESULT XUserGetXUID( int index, XUID* xuid );


// this is a made up function
HRESULT XUserReadAchievements( int * achievementBuffer, int achievementBufferLength, int userIndex );

HRESULT XUserReadStats();

//const int	SD_BOTH = 0;

const int	XPROFILE_GAMERCARD_CRED = 0;
const int	XPROFILE_GAMERCARD_MOTTO = 1;
const int	XPROFILE_TITLE_SPECIFIC1 = 2;
const int	XPROFILE_SETTING_MAX_SIZE = 256;
/*
const WORD	XINPUT_GAMEPAD_A = 0;
const WORD  XINPUT_GAMEPAD_X = 1;
const WORD  XINPUT_GAMEPAD_Y = 2;
const WORD  XINPUT_GAMEPAD_B = 3;
const WORD  XINPUT_GAMEPAD_BACK = 4;
const WORD  XINPUT_GAMEPAD_START = 5;
*/
const WORD	XINPUT_FLAG_ANYDEVICE = 64;

// as near as I can tell, basically the same as XUSER_PROPERTY
// except "V"alue instead of "v"alue
struct XUIUSER_PROPERTY
{
	DWORD		dwPropertyId;
	XUSER_VALUE	Value;
};

struct XUSER_STATS_SPEC
{
};

struct XUSER_STATS_ROW
{
	INT64					i64Rating;
	DWORD					dwRank;
	DWORD					dwNumColumns;
	XUIUSER_PROPERTY*		pColumns;
	char*					szGamertag;				
	XUID					xuid;
};
typedef XUSER_STATS_ROW*	PXUSER_STATS_ROW;

struct XUSER_STATS_VIEW
{
	DWORD					dwNumRows;
	PXUSER_STATS_ROW		pRows;
};
typedef XUSER_STATS_VIEW*	PXUSER_STATS_VIEW;


struct XUSER_STATS_READ_RESULTS
{
	DWORD					dwNumViews;
	PXUSER_STATS_VIEW		pViews;
};
typedef XUSER_STATS_READ_RESULTS*	PXUSER_STATS_READ_RESULTS;


inline HRESULT		XShowSigninUI( int a, int b ){ return E_FAIL; }
inline HRESULT		XShowFriendsUI( int controllerIndex ) { return E_FAIL; }
inline HRESULT		XShowFriendRequestUI( BYTE index, XUID ) { return E_FAIL; }
inline HRESULT		XShowAchievementsUI( BYTE index ){ return E_FAIL; }
inline HRESULT		XShowMarketplaceUI( BYTE index, int a, int b, int c ){ return E_FAIL; }
inline HRESULT		XShowGamerCardUI( BYTE index, XUID ) { return E_FAIL; }
inline HRESULT		XShowPlayerReviewUI( BYTE index, XUID ) { return E_FAIL; }

enum
{
	XC_LANGUAGE_ENGLISH,
	XC_LANGUAGE_GERMAN,
	XC_LANGUAGE_FRENCH,
	XC_LANGUAGE_SPANISH,
	XC_LANGUAGE_ITALIAN
};

enum
{
	XC_LOCALE_UNKNOWN = 0,
	XC_LOCALE_AUSTRALIA,
	XC_LOCALE_AUSTRIA,
	XC_LOCALE_BELGIUM,
	XC_LOCALE_BRAZIL,          
	XC_LOCALE_CANADA,          
	XC_LOCALE_CHILE,           
	XC_LOCALE_CHINA,           
	XC_LOCALE_COLOMBIA,        
	XC_LOCALE_CZECH_REPUBLIC,  
	XC_LOCALE_DENMARK,
	XC_LOCALE_FINLAND,         
	XC_LOCALE_FRANCE,          
	XC_LOCALE_GERMANY,         
	XC_LOCALE_GREECE,          
	XC_LOCALE_HONG_KONG,       
	XC_LOCALE_HUNGARY,         
	XC_LOCALE_INDIA,           
	XC_LOCALE_IRELAND,         
	XC_LOCALE_ITALY,           
	XC_LOCALE_JAPAN,           
	XC_LOCALE_KOREA,           
	XC_LOCALE_MEXICO,          
	XC_LOCALE_NETHERLANDS,     
	XC_LOCALE_NEW_ZEALAND,     
	XC_LOCALE_NORWAY,          
	XC_LOCALE_POLAND,          
	XC_LOCALE_PORTUGAL,        
	XC_LOCALE_SINGAPORE,       
	XC_LOCALE_SLOVAK_REPUBLIC, 
	XC_LOCALE_SOUTH_AFRICA,    
	XC_LOCALE_SPAIN,           
	XC_LOCALE_SWEDEN,          
	XC_LOCALE_SWITZERLAND,     
	XC_LOCALE_TAIWAN,          
	XC_LOCALE_GREAT_BRITAIN,   
	XC_LOCALE_UNITED_STATES,   
	XC_LOCALE_RUSSIAN_FEDERATION
};



inline DWORD		XGetLanguage(){ return 0; }
DWORD				XGetLocale();
//

typedef DWORD XINVITE_INFO;

// Ignore warning about fully qualified enums
#pragma warning( disable: 4482 )

const float PI = 3.14159265358979f;
const float PiOver2 = 1.570796326794896f;

const float XM_PI = PI;
const float XM_PIDIV2 = PiOver2;
const float XM_PIDIV4 = PI / 4.0f;
const float XM_2PI = PI * 2.0f;

const float Sqrt3 = sqrt(3.0f);
const float Sqrt2 = sqrt(2.0f);

#define countof(x) (sizeof(x)/sizeof((x)[0]))

typedef D3DVIEWPORT9 D3DViewport;

namespace Math
{
	template <typename Type> Type Abs(Type a)
	{
		return (a < 0) ? -a : +a;
	}
	inline float Sin(float a)
	{
		return sinf(a);
	}
	inline float Cos(float a)
	{
		return cosf(a);
	}
	inline float Tan(float a)
	{
		return ::tanf(a);
	}
	inline float Atan2(float a, float b)
	{
		return ::atan2f(a,b);
	}
	inline float Sqrt(float n)
	{
		return sqrtf(n);
	}
	inline float Lerp(float a, float b, float t)
	{
		return a + (b-a)*t;
	}
	inline float Floor(float n)
	{
		return ::floorf( n );
	}
	inline float Ceiling(float n)
	{
		return ::ceilf(n);
	}
	inline int Round(float n)
	{
		return (int)(n + ((n >= 0) ? 0.5f : -0.5f));
	}

	template <typename Type> Type Sign(Type a)
	{
		if (a != 0)
		{
			return (a > 0) ? Type(+1) : Type(-1);
		}
		return 0;
	}

	template <typename Type> Type Min(Type a, Type b)
	{
		return min(a,b);
	}
	template <typename Type> Type Max(Type a, Type b)
	{
		return max(a,b);
	}

	inline float IEEERemainder(float num, float divisor)
	{
		return fmod(num,divisor);
	}

	template <typename Type> Type Clamp (Type value, Type lo, Type hi)
	{
		if (value <= lo)
		{
			return lo;
		}
		return (value >= hi) ? hi : value;
	}

	inline float ToRadians(float degrees)
	{
		return degrees * PI / 180;
	}

	inline bool IsNaN(float num)
	{
		// Todo?
		return _isnan(num);
	/*
		XMVECTOR vec = XMVectorSplatQNaN();
		return num == vec.x;
	*/
	}
	inline bool IsInfinity(float num)
	{
		// Todo?
		return !_finite(num);
	/*
		XMVECTOR vec = XMVectorSplatInfinity();
		return num == vec.x;
	*/
	}
}

#ifndef NDEBUG

//#define WARNING						ATG::DebugSpew( "%s(%d): warning: ",   __FILE__, __LINE__ ), ATG::DebugSpew
//#define ERROR						ATG::DebugSpew( "%s(%d): error: ",   __FILE__, __LINE__ ), ATG::Error
//#define FATAL						ATG::DebugSpew( "%s(%d): fatal: ",   __FILE__, __LINE__ ), ATG::FatalError
//#define ASSERT_MESSAGE(cond, msg)	Debug::Assert( cond, msg )
//#define ASSERT(cond)				Debug::Assert( cond, "" )

#else

//#define WARNING(...)
//#define ERROR(...)
//#define FATAL(...)
//#define ASSERT_MESSAGE(...)
//#define ASSERT(...)


#endif

class Debug
{
public:
	static void Assert(bool cond, const char* msg="ERROR")
	{
#ifndef NDEBUG
		if (!cond)
		{
			OutputDebugStringA(msg);
			assert(cond);
		}
#endif
	}
	static void Print(const char* strFormat, ...);
};

// Similar to C# classes
template <typename Type> class SharpVector : public std::vector<Type>
{
public:

	typedef std::vector<Type> List;

	bool Contains(Type item)
	{
		List::iterator it;
		for (it=begin(); it!=end(); ++it)
		{
			if (*it == item)
			{
				return true;
			}
		}
		return false;
	}
	void Add(Type item)
	{
		this->push_back(item);
	}
	bool Remove(Type item)
	{
		List::iterator it;
		for (it=begin(); it!=end(); ++it)
		{
			if (*it == item)
			{
				erase(it);
				return true;
			}
		}
		return false;
	}
	void RemoveAt(unsigned index)
	{
		assert(index < this->size());
		std::vector<Type>::iterator pos = this->begin() + index;
		this->erase( pos );
	}
	void Clear()
	{
		this->clear();
	}
};

// Similar to C# class Dictionary
template <typename KeyType, typename ValType> class SharpMap : public std::map<KeyType,ValType>
{
public:
	bool ContainsKey(KeyType key)
	{
		std::map<KeyType,ValType>::iterator it;
		it = this->find(key);
		return (it != end());
	}
	void Add(KeyType key, ValType val)
	{
		(*this)[key] = val;
	}
	bool Remove(KeyType key)
	{
		std::map<KeyType,ValType>::iterator it;
		it = this->find(key);
		if (it != end())
		{
			this->erase(it);
			return true;
		}
		return false;
	}
};


#define XMemAllocDefault( size, attributes ) \
	malloc( size );

#define XMemFreeDefault( pMemory, dwAllocAttributes ) \
	free( pMemory );

#define XMemSizeDefault( pAddress, dwAllocAttributes ) \
	(SIZE_T)_msize( pAddress );


inline D3DXMATRIX XMMatrixRotationAxis( D3DXVECTOR4 v, float angle )
{
	D3DXMATRIX mat;
	D3DXVECTOR3 v3( v.x, v.y, v.z );
	return *(D3DXMatrixRotationAxis( &mat, &v3, angle ));
}

#define FOREACH(ListType,_list,it) \
	for (ListType::iterator it=_list.begin(); it!=_list.end(); ++it)

#define FOREACH_const(ListType,_list,it) \
	for (ListType::const_iterator it=_list.begin(); it!=_list.end(); ++it)

#define wstricmp lstrcmpiW
#define wstrcpy lstrcpyW
#define wstrncpy lstrcpynW

const int XONLINE_NAT_OPEN = 0;
const int XONLINE_NAT_MODERATE = 1;
const int XONLINE_NAT_STRICT = 2;

const DWORD VKBD_DEFAULT = 0;

extern HINSTANCE g_hInstance;
extern HWND g_hWnd;

void EnableFPUExceptions(void);
void DisableFPUExceptions(void);

struct XUserStruct
{
	std::wstring mUserName;
	DWORD	mSignInState;
};

#define MAX_USER_INDEX 4
extern XUserStruct g_XUserData[MAX_USER_INDEX];


extern int g_prevMouseX;
extern int g_prevMouseY;
extern int g_curMouseX;
extern int g_curMouseY;

void ProcessMouseEvent(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam );

extern short g_KeyLX;
extern short g_KeyLY;
extern short g_KeyRX;
extern short g_KeyRY;

extern short g_MouseLX;
extern short g_MouseLY;

extern WORD g_wPressedButtons;
 
extern bool	g_bPressedLeftTrigger;
extern bool g_bPressedRightTrigger;

extern ATG::Application * gApp;

void ProcessKeyDownEvent( WPARAM wParam, LPARAM lParam );
void ProcessKeyUpEvent( WPARAM wParam, LPARAM lParam );

void ProcessCharEvent( WPARAM wParam, LPARAM lParam );

#define IPPROTO_VDP 18

typedef DWORD PIXHVENGINE;
typedef DWORD XHV_PROCESSING_MODE;
const int XHV_VOICECHAT_MODE_PACKET_SIZE = 1;
const int XHV_VOICECHAT_MODE = 0;
const int XHV_MAX_VOICECHAT_PACKETS = 1;

struct XSTORAGE_DOWNLOAD_TO_MEMORY_RESULTS
{
	DWORD dwBytesTotal;
};

typedef DWORD XSTORAGE_ENUMERATE_RESULTS;

struct XSTORAGE_FILE_INFO
{
	DWORD dwInstalledSize;
};

#define XSIGNIN_MAX_COUNT 4

//

inline void PIXBeginNamedEvent( DWORD, const char *) {}
inline void PIXEndNamedEvent( void ) {}

struct Lockable
{
public:
	Lockable()
	{
		m_lockCount = 0;
	}
	~Lockable()
	{
		ASSERT( m_lockCount == 0 );
	}
	void Lock()
	{
		m_lockCount += 1;
	}
	void Unlock()
	{
		ASSERT(m_lockCount > 0);
		m_lockCount -= 1;
	}
	bool IsLocked()
	{
		return m_lockCount > 0;
	}
private:
	int m_lockCount;
};

#include "XuiStuff.h"

#include "Util\PerfTiming.h"
#include "Util\Matrix.h"
#include "Util\Point.h"

#include "Global.h"
#include "Config.h"
#include "Game.h"

#include "Network\Network.h"
#include "Network\Router.h"

inline void PIXAddNamedCounter( float, const char *) {}

typedef struct _MESSAGEBOX_RESULT
{
    union
    {
        DWORD                           dwButtonPressed;
        WORD                            rgwPasscode[4];
    };
} MESSAGEBOX_RESULT, *PMESSAGEBOX_RESULT;

#define XALLOC_PHYSICAL_ALIGNMENT_4K 0

extern int gGameTCPPort;

//////////////////////////////////////////////