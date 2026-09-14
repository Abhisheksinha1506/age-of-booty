///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#include "adInterface.h"


/* PRIVATE INTERFACE FUNCTIONS -- ADMAIN.C CONTAINS PUBLIC INTERFACE */


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult adiInterfaceCreate(AdiInterface** theInterfaceOut)
{
	// Check parameters
	if (theInterfaceOut == NULL)
		return AdResult_INVALID_PARAMETERS;

	#if defined(GSI_AD_STATIC_MEM)
	{
		static AdiInterface gStaticInterface;
		*theInterfaceOut = &gStaticInterface;
		return AdResult_NO_ERROR;
	}
	#else
	{
		// Allocate an interface
		*theInterfaceOut = (AdiInterface*)gsimalloc(sizeof(AdiInterface));
		if (*theInterfaceOut == NULL)
			return AdResult_OUT_OF_MEMORY;

		// Success
		return AdResult_NO_ERROR;
	}
	#endif
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult adiInterfaceInit(AdiInterface* theInterface, const AdInitParams* theInitParams)
{
	AdResult anInitResult = AdResult_NO_ERROR;

	// Check for query server override
	if (theInitParams->mQueryHostOverrideURL != NULL)
		theInterface->mQueryServerHostname = theInitParams->mQueryHostOverrideURL;
	else
		theInterface->mQueryServerHostname = GSI_AD_DEFAULT_HOSTNAME;

	theInterface->mGameId = theInitParams->mGameId;
	theInterface->mUserData = theInitParams->mUserData;

	if (theInitParams->mCachePath != NULL)
	{
		gsi_char lastChar = '\0';

		// Make sure it's formatted correctly
		//     Do not include a trailing '/' or '\'
		//     Do not exceed maximum length
		if (_tcslen(theInitParams->mCachePath) > 0)
			lastChar = theInitParams->mCachePath[_tcslen(theInitParams->mCachePath)-1];
		if (lastChar == '/' || lastChar == '\\')
			return AdResult_INVALID_PARAMETERS;
		if (_tcslen(theInitParams->mCachePath) > GSI_AD_MAX_FILENAME_LENGTH)
			return AdResult_INVALID_PARAMETERS;

		theInterface->mCachePath = theInitParams->mCachePath;
	}
	else
	{
		theInterface->mCachePath = GSI_AD_DEFAULT_CACHE_PATH;
	}

	// Check for transfer server override
	//if (theInitParams->mTransferHostOverride != NULL)
	//	theInterface->mTransferServerHostname = theInitParams->mTransferHostOverride;
	//else
	//	theInterface->mTransferServerHostname = GSI_AD_DEFAULT_TRANSFERSERVER_HOSTNAME;

	// Init the Ad Unit manager
	anInitResult = adiUnitMgrInit(&theInterface->mUnitMgr, GSI_AD_UNIT_ARRAY_INITIAL_CAPACITY, 
		GSI_AD_UNIT_ARRAY_GROWBY, theInterface->mCachePath);
	if (anInitResult != AdResult_NO_ERROR)
		return anInitResult;

	// Init the QueryMgr
	anInitResult = adiQueryMgrInit(&theInterface->mQueryMgr, theInterface,
			           theInitParams->mQueryHostOverrideURL, theInitParams->mOfflineFilePathAndName, 
					   theInitParams->mOfflineOnly);
	if (anInitResult != AdResult_NO_ERROR)
		return anInitResult;
	
	// Init the TransferMgr
	anInitResult = adiTransferMgrInit(&theInterface->mTransferMgr, theInterface);
	if (anInitResult != AdResult_NO_ERROR)
		return anInitResult;
	theInterface->mTransferMgr.mAllocStreamBuffer = theInitParams->mTransferAllocStreamBuffer;

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void adiInterfaceDestroy(AdiInterface* theInterface)
{
	// Destroy the Managers
	adiQueryMgrDestroy(&theInterface->mQueryMgr);
	adiTransferMgrDestroy(&theInterface->mTransferMgr);
	adiUnitMgrDestroy(&theInterface->mUnitMgr);

	theInterface->mUserData = NULL;

	#if !defined(GSI_AD_STATIC_MEM)
	{
		gsifree(theInterface);
	}
	#endif
}
