///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#ifndef __AD_H__
#define __AD_H__


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#include "../common/gsCommon.h"
#include "../ghttp/ghttp.h"

#if defined (__cplusplus)
extern "C" {
#endif


// optional to explicitly use __stdcall, __cdecl, __fastcall
#define AD_CALL


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// Set this to define memory settings for the SDK
#define GSI_AD_STATIC_MEM
	
// AdiQueryMgr
#define GSI_AD_DEFAULT_FILE_NAME  _T("_gsiad.dat") // offline stats filename

// AdiTransferMgr
#define GSI_AD_MAX_TRANSFER_COUNT            1    // max simultaneous downloads
#define GSI_AD_MAX_FILENAME_LENGTH         255    // for cache files

// AdiUnitMgr
	// Positions
#define GSI_AD_POSITION_COUNT                5    // number of ad positions
#define GSI_AD_MAX_POSITION_NAME_LENGTH     32    // (safe to increase up to 255)
	// Ads in positions
#define GSI_AD_UNIT_ARRAY_INITIAL_CAPACITY  10    // must be at least position count
#define GSI_AD_UNIT_ARRAY_MAX_CAPACITY      15    // room for growth
#define GSI_AD_UNIT_ARRAY_GROWBY             0    // growth increment (0 when static)
                                                  
// AdUnitInfo
#define GSI_AD_MAX_EXTRA_DATA_LENGTH        64    // user data length
#define GSI_AD_MAX_URL_LENGTH              255    // download url length

// (Do not change these)
#define GSI_AD_INVALID_UNIT_ID               0    // identifier for invalid ads
#define GSI_AD_MAX_TARGET_STRING_LENGTH     64    // age=16,sex=m,


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// Result codes
typedef enum
{
	AdResult_NO_ERROR,                     // success
	AdResult_NO_DATA,                      // failed for lack of data
	AdResult_UNEXPECTED_ERROR,             // for "never should get here" errors
	AdResult_SERVICE_NOT_AVAILABLE,        // available services check not performed
	AdResult_DATA_SAVED_TO_DISK,           // usage data was saved to disk
	
	AdResult_INVALID_PARAMETERS,           // function parameters are incorrect
	AdResult_INVALID_MEMORY_SETTINGS,      // the defines at the top of ad.h are conflicting
	
	AdResult_QUERY_PENDING,                // Already retrieving the list of active units
	AdResult_DOWNLOAD_REQUIRED,            // The unit must be downloaded
	AdResult_DOWNLOAD_PENDING,             // Already downloading unit updates
	AdResult_DOWNLOAD_COMPLETED,           // Downloads finished / Nothing to download
	AdResult_FILE_NOT_FOUND,
	AdResult_FILE_CREATION_FAILED,         // Failed to create file
	AdResult_NOFILE_DEFINED,               // File access has been disabled
	AdResult_INVALID_CRC,                  // The CRC value for the file does not match

	AdResult_POSITION_ALREADY_REGISTERED,  // Ad Position already registered, did you forget to reset?
	AdResult_POSITION_NOT_FOUND,           // Lookup for position that wasn't registered
	AdResult_UNIT_ALREADY_REGISTERED,      // Registering a default unit id that already exists, did you forget to reset?
	AdResult_UNIT_NOT_FOUND,               // Lookup for unit ID that didn't exist.
	AdResult_RESOURCE_NOT_FOUND,           // Local resource not found

	AdResult_HTTP_ERROR,                   // Generic ghttp error

	// Data size and memory errors
	AdResult_ARRAY_FULL,                   // An array is full and growth is not permitted
	AdResult_ARRAY_OUT_OF_BOUNDS,          // Usually an invalid index or array iterator
	AdResult_OUT_OF_MEMORY,                // You're screwed.  (probably best to reset ad sdk and run with default ads at this point)

	// gSOAP
	AdResult_SOAP_ERROR,		           // error occured within gsoap transport
	AdResult_SERVER_ERROR,		           // ad server reported error, see callback for details
	AdResult_CANCELLED,			           // network request was cancelled by developer
	AdResult_TIMED_OUT,			           // network request timed out
	AdResult_RESPONSE_INVALID              // could not parse server response
	
} AdResult;


typedef enum
{
	UC_VIEWS,
	UC_INTERACTIONS,

	// insert new ones here (must be setup on server)

	UC_COUNT,

	UC_RESERVED_DOWNLOADS=255 // Reserved, do not use
} AdUsageCategory;


typedef enum //0=None, 1=M, 2=F
{
	AdGender_NONE,
	AdGender_MALE,
	AdGender_FEMALE
} AdGender;

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// Data types
typedef void*          AdInterfacePtr;
typedef gsi_u32	       AdUnitID;         // ID of the ad on the backend
typedef GHTTPByteCount AdByteCount;      // buffer sizes can be larger than an int


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// Structures

	// Settings and Options
typedef struct
{
	gsi_u32     mGameId;
	const char* mQueryHostOverrideURL;   // Override this for testing

	// For offline usage stats
	gsi_bool        mOfflineOnly;            // don't report usage (e.g. single player)
	const gsi_char* mOfflineFilePathAndName; // relative to working directory

	// For ad download caching
	const gsi_char* mCachePath;              // downloads will be cached in this directory

	// Set this to gsi_true if you want the SDK to allocate a buffer for streamed downloads.  
	// Set this to gsi_false if you will copy the data out of the static buffer.
	gsi_bool    mTransferAllocStreamBuffer; 

	// user data passed to the callbacks
	void*		mUserData;

} AdInitParams;

	// Status information about a download in progress
typedef struct
{
	AdUnitID mUnitId;

	const gsi_char* mFileName;      // may be NULL if downloading into memory
	gsi_bool mDownloadComplete;
	AdResult mDownloadResult;   // only valid if the download is complete

	const char* mBuffer;
	AdByteCount mBufferLen;
	AdByteCount mBytesReceived;
	AdByteCount mTotalSize;
} AdDownloadProgressInfo;

// Information about an Ad
typedef struct
{
	AdUnitID mUnitID;
	
	const gsi_char* mLocalResourceName; // file name or developer specified resource name
	const char* mExtraInfo;         // developer specified, received from Ad Server

} AdUnitInfo;


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// Callbacks
typedef void (*AdQueryForActiveUnitsCallback)(AdInterfacePtr theInterface,
											  AdResult aResult,
											  void* userData);
typedef void (*AdDownloadNewCreativesProgressCallback)(AdInterfacePtr theInterface, 
													   AdDownloadProgressInfo* theProgressInfo,
													   void* userData);
typedef void (*AdDownloadNewCreativesCompletedCallback)(AdInterfacePtr theInterface,
														AdResult aResult,
														void* userData);
typedef void (*AdSendUnitUsageDataCallback)  (AdInterfacePtr theInterface,
											  AdResult aResult,
											  void* userData);


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// Main interface functions
    // Create, run and destroy the interface
AdResult AD_CALL adInitialize(const AdInitParams* theInitParams, AdInterfacePtr* theInterfaceOut);
AdResult AD_CALL adReset   (AdInterfacePtr theInterface);
AdResult AD_CALL adThink   (AdInterfacePtr theInterface);
AdResult AD_CALL adShutdown(AdInterfacePtr theInterface);

    // Tell the SDK what positions you need ads for
AdResult AD_CALL adRegisterPosition(const AdInterfacePtr theInterface, 
							const char* thePositionName,
							AdUnitID    theDefaultAdId,        
							const gsi_char* theDefaultAdLocalResourceName,
							const char* theDefaultAdExtraData);

    // Query active ads
AdResult AD_CALL adQueryForActiveUnits(AdInterfacePtr theInterface,
							   gsi_u32		theProfileId,
							   gsi_u32		theSex, // 1=M, 2=F, 0=None
							   gsi_u32		theBirthDay,   // 1 - 31
							   gsi_u32		theBirthMonth, // 1 - 12
							   gsi_u32		theBirthYear,  // e.g. 1978
							   const char*  theCountryCode,
							   AdQueryForActiveUnitsCallback theCallback,
							   gsi_time theTimeoutMs);
AdResult AD_CALL adCancelQueryForActiveUnits(AdInterfacePtr theInterface);

    // Download creatives
AdResult AD_CALL adDownloadNewCreatives(AdInterfacePtr theInterface,
							    gsi_i32        theThrottle,
						        AdDownloadNewCreativesProgressCallback  theProgressCallback,
							    AdDownloadNewCreativesCompletedCallback theCompletedCallback,
							    gsi_time       theTimeoutMs);
AdResult AD_CALL adCancelDownloads(AdInterfacePtr theInterface);

	// Send usage data  
AdResult AD_CALL adSendUnitUsageData  (const AdInterfacePtr theInterface, 
							   AdSendUnitUsageDataCallback theCallback,
							   gsi_time theTimeoutMs);

	// Usage tracking
AdResult AD_CALL adBeginTrackUsageTime(AdInterfacePtr theInterface, 
									   const char*    thePositionName,
									   AdUsageCategory theCat);  
AdResult AD_CALL adEndTrackUsageTime  (AdInterfacePtr theInterface, 
									   const char*    thePositionName,
									   AdUsageCategory theCat);
AdResult AD_CALL adIncrementUsageCount(AdInterfacePtr theInterface, 
									   const char*    thePositionName,
									   AdUsageCategory theCat);

    // Informational - The pointer returned is only valid until the next "think" call
AdResult AD_CALL adGetUnitInfoByPosition(const AdInterfacePtr theInterface, const char* thePositionName, AdUnitInfo** theInfoOut);
AdResult AD_CALL adGetUnitInfoByID      (const AdInterfacePtr theInterface, const AdUnitID theUnitID, AdUnitInfo** theInfoOut);



///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#if defined(__cplusplus)
} // extern "C"
#endif // __cplusplus


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#endif // __AD_H__
