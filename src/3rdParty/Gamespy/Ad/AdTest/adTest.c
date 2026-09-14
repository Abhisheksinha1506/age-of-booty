///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#include "../../common/gsCommon.h"
#include "../../common/gsAvailable.h"
#include "../../common/gsMemory.h"
#include "../ad.h"
#include "../../common/gsCore.h"

#ifdef UNDER_CE
	void RetailOutputA(CHAR *tszErr, ...);
	#define printf RetailOutputA
#elif defined(_NITRO)
	#include "../../common/nitro/screen.h"
	#define printf Printf
	#define vprintf VPrintf
#endif

///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// Game settings -- assigned by GameSpy
#define GAME_NAME   _T("gmtest")
#define GAME_ID     0


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#define QUERY_TIMEOUT_MS     1000000  // timeout for completing Ad Server query
#define DOWNLOAD_TIMEOUT_MS  1000000  // timeout for starting http download

// Ad positions are places where ads will appear in game
//    * These locations are defined by the development team and are
//      often the "physical" location of the advertisement within the game/level.
//    * The locations may vary for each level/map.
//    * Because of this, the positions are often stored in a resource file.
#define POSITION_COUNT 5
const char* gPositionNames[POSITION_COUNT] =
{
	// The sample defines five positions 
	"BillBoard", "BlimpLogo", "DrinkCan", "FlagImage" , "GunModel"
};

// One default ad must be set for each position 
//     * The default ad is used if no other ad is available or if the client 
//       is unable to reach the server.
//     * UserData is optional.
//     * An unit id can be used to track usage statistics
const AdUnitInfo gDefaultAdUnitInfo[POSITION_COUNT] =
{
	                // AdUnitId, Local Resource,						 UserData
	/* BillBoard */ {        20, _T("./defaults/generic_billboard.bmp"), "http://bdewey/ads/clicked.asp?adid=1" }, 
	/* BlimpLogo */ {        21, _T("./defaults/generic_logo.bmp"),      "http://bdewey/ads/clicked.asp?adid=2" },
	/* DrinkCan  */ {        22, _T("./defaults/generic_drinkcan.bmp"),  "http://bdewey/ads/clicked.asp?adid=3" },
	/* FlagImage */ {        23, _T("./defaults/generic_flagimage.bmp"), "http://bdewey/ads/clicked.asp?adid=4" },
	/* GunModel  */ {        24, _T("./defaults/generic_gunmodel.bin"),  "http://bdewey/ads/clicked.asp?adid=5" }
};


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// Some state variable, used here for simplicity
gsi_bool gQueryForActiveUnitsComplete;
gsi_bool gDownloadNewCreativesComplete;
gsi_bool gSendUnitUsageDataComplete;

// Utility functions
GSIACResult checkServices();  // perform the available services check (REQUIRED)
void        doGameStuff();    // pretend to be a real game


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// This callback is triggered when the ad list is received
static void queryForActiveUnitsCallback(AdInterfacePtr theInterface, AdResult aResult, void* userData)
{
	int* val = (int*)userData;
	printf("[ActiveCB]: userdata = %d\n", *val);
	(*val)++;	
	
	// check the result
	switch(aResult)
	{
	case AdResult_TIMED_OUT:  printf("Update check callback error: Timed out\r\n");   break;
	case AdResult_NO_ERROR:   printf("Active unit list retrieved.\r\n");	             break;
	default:                  printf("Unhandled error while retrieving ad list: %d\r\n", aResult); break;
	}

	// Allow the sample to continue
	gQueryForActiveUnitsComplete = gsi_true;
	
	GSI_UNUSED(theInterface); // silence unused variable warning
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// This callback is triggered multiple times during an ad download
//    * Warning: The SDK supports simultaneous downloads.
//    * Warning: The file name is NULL when downloading into memory!
//    * The total size may not be available for some web servers.
static void downloadNewCreativesProgressCallback(AdInterfacePtr theInterface, 
										  AdDownloadProgressInfo* theProgressInfo,
										  void* userData)
{
	int* val = (int*)userData;
	printf("[ProgressCB]: userdata = %d\n", *val);
	(*val)++;	
	
	// Check if an individual download is complete
	if (theProgressInfo->mDownloadComplete)
	{
		// A download is finished, check the result
		if (theProgressInfo->mDownloadResult == AdResult_NO_ERROR)
			printf("Download completed successfully for Ad# %d\r\n", theProgressInfo->mUnitId);
		else
			printf("Download failed for Ad# %d\r\n", theProgressInfo->mUnitId);
	}
	else
	{
		// Download in progress, print status info
		printf("Downloading Ad# %d (%d of %d bytes)\r\n", theProgressInfo->mUnitId, 
			(int)theProgressInfo->mBytesReceived, (int)theProgressInfo->mTotalSize);
	}

	GSI_UNUSED(theInterface); // silence unused variable warning
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// This callback is triggered once after ALL downloads have compelted
static void downloadNewCreativesCompletedCallback(AdInterfacePtr theInterface, AdResult aResult, void* userData)
{	
	int* val = (int*)userData;
	printf("[CompletedCB]: userdata = %d\n", *val);
	(*val)++;
	
	if (aResult == AdResult_NO_ERROR)
		printf("All downloads complete\r\n");
	else
		printf("Downloads aborted: %d\r\n", aResult);
	
	// Allow the sample to continue
	gDownloadNewCreativesComplete = gsi_true;

	GSI_UNUSED(theInterface); // silence unused variable warning
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// This callback is triggered once the SDK has finished uploading usage data
static void sendUnitUsageCallback(AdInterfacePtr theInterface, AdResult aResult, void* userData)
{
	int* val = (int*)userData;
	printf("[UsageCB]: userdata = %d\n", *val);
	(*val)++;	
	
	// Check the result
	switch(aResult)
	{
	case AdResult_TIMED_OUT:
		printf("Send usage callback: Timed out\r\n");
		break;
	default:
		printf("Send usage callback: %d\r\n", aResult);
		break;
	};

	// Allow the sample to continue
	gSendUnitUsageDataComplete = gsi_true;

	GSI_UNUSED(theInterface); // silence unused variable warning
}

int test_main(int argc, char *argv[]); //prototype to remove CW warnings
///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
int test_main(int argc, char *argv[])
{
	AdInterfacePtr anInterface  = NULL;
	AdResult       aResult      = AdResult_NO_ERROR;
	unsigned int   aProfileId   = 0xABCD;   // (get profile info from GP)
	unsigned int   aBirthDay    = 1;
	unsigned int   aBirthMonth  = 1;
	unsigned int   aBirthYear   = 1970;
	int i=0;

	int myUserData = 0;

	GSI_UNUSED(argc);
	GSI_UNUSED(argv);

	// Init the GSI debugger (optional - to view internal debug comments)
	//   * First, we set everything to debug (default)
	//   * Then, turn up levels for App (sample output)
	//   * Debug levels are listed in gsiDebug.h
	//gsSetDebugFile(stdout);
	gsSetDebugLevel(GSIDebugCat_All, GSIDebugType_State,    GSIDebugLevel_Normal);
	//gsSetDebugLevel(GSIDebugCat_App, GSIDebugType_All,    GSIDebugLevel_Verbose);


	// REQUIRED: Perform the available services check before using GameSpy services.
	//           For details on how to do this, check out the checkServices() function.
	if (GSIACAvailable != checkServices())
		return 0;

	// Init the GameSpy SDK Core (required by SOAP SDKs)
	gsCoreInitialize();

	// Init the Ad SDK
	{
		// Set run-time parameters
		AdInitParams anInitParams;
		memset(&anInitParams, 0, sizeof(AdInitParams));
		anInitParams.mGameId = GAME_ID;
		anInitParams.mQueryHostOverrideURL = "http://ingameaddemo." GSI_DOMAIN_NAME "/IGNAdServer/Service1.asmx";

		//set user data - it will be incremented in each callback
		anInitParams.mUserData = &myUserData;
		
		printf("Initializing the Ad SDK\r\n");
		aResult = adInitialize(&anInitParams, &anInterface);
		if (aResult != AdResult_NO_ERROR)
		{
			printf("adInitialize failed (%d)\r\n", aResult);
			return 0;
		}
	}

	// Register the current AD positions
	printf("Registering Ad Positions and default ads\r\n");
	for (i=0; i<POSITION_COUNT; i++)
	{
		AdResult aResult = adRegisterPosition(anInterface, 
			                                  gPositionNames[i], 
			                                  gDefaultAdUnitInfo[i].mUnitID, 
											  gDefaultAdUnitInfo[i].mLocalResourceName,
			                                  gDefaultAdUnitInfo[i].mExtraInfo);
		if (aResult != AdResult_NO_ERROR)
			printf("Failed to register %s: %d\r\n", gPositionNames[i], aResult);
	}

	// Query the Ad SDK server for content status
	//     Is there a new ad to download?
	{
		printf("Checking for unit updates\r\n");
		aResult = adQueryForActiveUnits(anInterface, aProfileId, AdGender_MALE, aBirthDay, aBirthMonth, aBirthYear, "US",
										queryForActiveUnitsCallback, QUERY_TIMEOUT_MS);
		if (aResult != AdResult_NO_ERROR)
			printf("Failed on adQueryForActiveUnits (%d)\r\n", aResult);
		else
		{
			while(!gQueryForActiveUnitsComplete)
			{
				adThink(anInterface);
				msleep(10);
			}
		}
	}

	// Retrieve the updated Ad Units (if we don't have them already)
	printf("Downloading unit updates\r\n");
	aResult = adDownloadNewCreatives(anInterface, 0, downloadNewCreativesProgressCallback, 
			          downloadNewCreativesCompletedCallback, DOWNLOAD_TIMEOUT_MS);
	if (aResult != AdResult_NO_ERROR)
	{
		if (aResult == AdResult_DOWNLOAD_COMPLETED)
			printf("No downloads pending\r\n"); // we already have them
		else
			printf("Failed on adDownloadNewCreatives (%d)\r\n", aResult);
	}
	else
	{
		// Wait for the downloads to complete
		while(!gDownloadNewCreativesComplete)
		{
			adThink(anInterface);
			msleep(10);
		}
	}

	// The game may load resources as soon as the downloads have completed
	printf("\r\nLoading game resources...\r\n");
	printf("Position\tAdID\tResourceName\tExtraInfo\r\n");
	for (i=0; i < POSITION_COUNT; i++)
	{
		AdUnitInfo* aUnitInfo = NULL;
		AdResult aResult = adGetUnitInfoByPosition(anInterface, gPositionNames[i], &aUnitInfo);
		if (aResult == AdResult_NO_ERROR)
		{
			printf("%s\t%d\t%s\t%s\r\n", gPositionNames[i], aUnitInfo->mUnitID, 
				aUnitInfo->mLocalResourceName, aUnitInfo->mExtraInfo);
		}
	}

	// After the resources have been loaded, continue on to playing the game
	printf("\r\nPlaying the game (sample will quit after 10 seconds)\r\n");
	{
		gsi_time startTime = current_time();
		while(current_time() - startTime < 10000)
		{
			doGameStuff(anInterface);
			msleep(10);
		}
	}

	// Report Usage
	//   * Memory required to store usage data will not grow over time
	//   * Report as frequently or infrequently as you prefer.
	//   * We recommend once every 5 minutes, but this is not required.
	printf("\r\nSending usage data\r\n");
	adSendUnitUsageData(anInterface, sendUnitUsageCallback, QUERY_TIMEOUT_MS);
	while(!gSendUnitUsageDataComplete)
	{
		adThink(anInterface);
		msleep(10);
	}

	// Cleanup
	printf("Shutting down the ad SDK\r\n");
	adReset(anInterface);

	// Play another map?
	// goto start

	// Shutdown - First the Ad SDK then the GameSpy core. (shared code)
	adShutdown(anInterface);
	gsCoreShutdown();

    // Wait for core shutdown 
    //   (should be instantaneous unless you have multiple cores)
    while(gsCoreIsShutdown() == GSCore_SHUTDOWN_PENDING)
    {
        gsCoreThink(0);
        msleep(5);
    }

	// Finished
	printf("\r\nFinished.\r\n");
	return 0;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// This step is required before using any of the GameSpy online services
GSIACResult checkServices()
{
	GSIACResult aResult = GSIACWaiting;
	GSIStartAvailableCheck(GAME_NAME);

	// Continue processing while the check is in progress
	while(aResult == GSIACWaiting)
	{
		aResult = GSIAvailableCheckThink();
		msleep(10);
	}

	// Check the result
	switch(aResult)
	{
	case GSIACAvailable:
		printf("Online Services are available\r\n");
		break;
	case GSIACUnavailable:
		printf("Online services are unavailable\r\n");
		printf("Please visit www.mygame.com for more information.\r\n");
		break;
	case GSIACTemporarilyUnavailable:
		printf("Online services are temporarily unavailable.\r\n");
		printf("Please visit www.mygame.com for more information.\r\n");
		break;
	default:
		break;
	};
		
	return aResult;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void doGameStuff(AdInterfacePtr theInterface)
{
	// Create some fake usage stats
	static int started = 0;
	int adIsVisible = 1;
	if (!started)
	{
		int i=0;
		started = 1;

		for (i=0; i<5; i++)
			adIncrementUsageCount(theInterface, gPositionNames[i], UC_INTERACTIONS);

		for (i=0; i<5; i++)
			adIncrementUsageCount(theInterface, gPositionNames[i], UC_INTERACTIONS);
	}

	// The game should perform a visibility test with the ads, or support
	// some other method of determining when an ad is "in use".
	if (adIsVisible)
	{
		adBeginTrackUsageTime(theInterface, gPositionNames[1], UC_INTERACTIONS);
		adBeginTrackUsageTime(theInterface, gPositionNames[2], UC_VIEWS);

		msleep(5000); //lets pretend the user stared at the ad for 5 seconds

		adEndTrackUsageTime(theInterface, gPositionNames[1], UC_INTERACTIONS);
		adEndTrackUsageTime(theInterface, gPositionNames[2], UC_VIEWS);
	}
}
