///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#include "adInterface.h"
#include "adTransferMgr.h"


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// Utility to download a particular unit
static AdResult AD_CALL adiTransferMgrDownloadUnit(AdiTransferMgr* theTransferMgr, 
												   AdiUnit* theUnit, 
												   AdiTransferInfo* theTransferInfoOut);

// Utility to dispatch next round of downloads
static AdResult AD_CALL adiTransferMgrDispatchDownloads(AdiTransferMgr* theTransferMgr);

// Utility to convert GHTTPRequest to internal data struct
static AdiTransferInfo* AD_CALL adiTransferMgrGetTransferByRequest(AdiTransferMgr* theTransferMgr, 
																   GHTTPRequest theRequest);

// Utility to convert AdUnitID to internal data struct
static AdiTransferInfo* AD_CALL adiTransferMgrGetTransferByUnitID(AdiTransferMgr* theTransferMgr, 
																  AdUnitID theUnitID);

// Utility to find a transfer by the file being downloaded
static AdiTransferInfo* AD_CALL adiTransferMgrGetTransferByCRC(AdiTransferMgr* theTransferMgr, 
															   gsi_u32 theCRC);

// Wrapper for HTTP download progress
static void AD_CALL adiTransferMgrDownloadProgressCallback(GHTTPRequest request, GHTTPState state,
									   const char * buffer, GHTTPByteCount bufferLen,
									   GHTTPByteCount bytesReceived, GHTTPByteCount totalSize,
									   void * param);

// Wrapper for HTTP download completed
static GHTTPBool AD_CALL adiTransferMgrDownloadCompletedCallback(GHTTPRequest request, GHTTPResult result, 
										char * buffer, GHTTPByteCount bufferLen, 
										void * param);


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiTransferMgrInit(AdiTransferMgr* theTransferMgr, AdInterfacePtr theInterface)
{
	int i=0;

	if (theTransferMgr == NULL)
		return AdResult_INVALID_PARAMETERS;
	if (theInterface == NULL)
		return AdResult_INVALID_PARAMETERS;
	
	memset(theTransferMgr, 0, sizeof(AdiTransferMgr));

	theTransferMgr->mInterface = theInterface;

	for (i=0; i < GSI_AD_MAX_TRANSFER_COUNT; i++)
		theTransferMgr->mTransfers[i].mRequest = -1;

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiTransferMgrReset(AdiTransferMgr* theTransferMgr)
{
	if (theTransferMgr == NULL)
		return AdResult_INVALID_PARAMETERS;

	// Cancel pending transfers
	if (theTransferMgr->mTransferCount > 0)
		adiTransferMgrCancelDownloads(theTransferMgr);

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiTransferMgrDownloadNewCreatives(AdiTransferMgr* theTransferMgr,
										   gsi_i32 theThrottle,
										   AdDownloadNewCreativesProgressCallback  theProgressCallback,
										   AdDownloadNewCreativesCompletedCallback theCompletedCallback,
										   gsi_time theConnectTimeoutMs)
{
	AdResult aResult = AdResult_NO_ERROR;

	// check parameters
	if (theTransferMgr == NULL)
		return AdResult_INVALID_PARAMETERS;

	// check if an update is already in progress
	if (theTransferMgr->mDownloadCompletedCallback)
		return AdResult_DOWNLOAD_PENDING;
	if (theTransferMgr->mTransferCount != 0)
		return AdResult_DOWNLOAD_PENDING;

	theTransferMgr->mConnectTimeoutMs = theConnectTimeoutMs; // for connecting, not total download
	theTransferMgr->mDownloadProgressCallback = theProgressCallback;
	theTransferMgr->mDownloadCompletedCallback = theCompletedCallback;
	theTransferMgr->mThrottle = theThrottle;
	theTransferMgr->mTransferCount = 0;

	aResult = adiTransferMgrDispatchDownloads(theTransferMgr);
	if (aResult == AdResult_DOWNLOAD_COMPLETED)
	{
		// No more downloads to dispatch
		if (theTransferMgr->mTransferCount == 0)
			theTransferMgr->mDownloadCompletedCallback = NULL;
	}
	return aResult;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// Loop through each ad position, check if a download is required
// Maximum of GSI_AD_MAX_TRANSFER_COUNT simultaneous downloads
static AdResult AD_CALL adiTransferMgrDispatchDownloads(AdiTransferMgr* theTransferMgr)
{
	AdiUnit* aUnit = NULL;
	gsi_i32 aUnitIter = 0;
	gsi_i32 aTransferIndex = 0;

	AdiInterface* anInterface = (AdiInterface*)theTransferMgr->mInterface;
	AdiUnitMgr* aUnitMgr = &anInterface->mUnitMgr;

	// make sure a download is in progress
	if (theTransferMgr->mDownloadCompletedCallback == NULL)
		return AdResult_NO_ERROR;

	// bail if we're at transfer capacity
	if (theTransferMgr->mTransferCount >= GSI_AD_MAX_TRANSFER_COUNT)
		return AdResult_NO_ERROR;

	// Loop through the units
	//     - look for a unit to download
	//     - and an open transfer slot
	aUnit = adiUnitMgrIterBegin(aUnitMgr, &aUnitIter);
	while(aUnit != NULL && aTransferIndex < GSI_AD_MAX_TRANSFER_COUNT && 
		theTransferMgr->mTransferCount < GSI_AD_MAX_TRANSFER_COUNT)
	{
		AdResult         aResult   = AdResult_NO_ERROR;
		AdiTransferInfo* aTransfer = &theTransferMgr->mTransfers[aTransferIndex];

		// If the transfer slot is being used, skip to the next one
		if (aTransfer->mRequest != -1)
		{
			aTransferIndex++;
			continue;
		}

		// Only download if the unit requires downloading...
		if (aUnit->mDownloadRequired == gsi_true)
		{
			// ...and it's not already being downloaded
			AdiTransferInfo* anExistingTransfer = adiTransferMgrGetTransferByUnitID(theTransferMgr, aUnit->mPublicInfo.mUnitID);
			if (anExistingTransfer == NULL)
				anExistingTransfer = adiTransferMgrGetTransferByCRC(theTransferMgr, aUnit->mDownloadCRC);

			if (anExistingTransfer == NULL)
			{
				// begin the transfer
				aResult = adiTransferMgrDownloadUnit(theTransferMgr, aUnit, &theTransferMgr->mTransfers[aTransferIndex]);
				if (aResult == AdResult_NO_ERROR)
				{
					gsDebugFormat(GSIDebugCat_AD,GSIDebugType_Misc,GSIDebugLevel_Notice,
						"Beginning download for unit %d\r\n", aUnit->mPublicInfo.mUnitID);

					theTransferMgr->mTransferCount++;
					aTransferIndex++;
				}
				else
				{
					AdDownloadProgressInfo anInfo;
					anInfo.mUnitId = aUnit->mPublicInfo.mUnitID;
					anInfo.mFileName = aUnit->mResourceName;
					anInfo.mBuffer = NULL;
					anInfo.mBufferLen = 0;
					anInfo.mBytesReceived = 0;
					anInfo.mTotalSize = 0;
					anInfo.mDownloadComplete = gsi_true;
					anInfo.mDownloadResult = aResult;
					
					// Call the progress callback with the error
					(theTransferMgr->mDownloadProgressCallback)(theTransferMgr->mInterface, &anInfo, 
													((AdiInterface*)theTransferMgr->mInterface)->mUserData); 
				}
			}
		}
		aUnit = adiUnitMgrIterNext(aUnitMgr, &aUnitIter);
	}
	if (theTransferMgr->mTransferCount == 0)
		return AdResult_DOWNLOAD_COMPLETED;
	else
		return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiTransferMgrDownloadUnit(AdiTransferMgr* theTransferMgr,
											AdiUnit* theUnit, 
											AdiTransferInfo* theTransferInfoOut)
{
	GHTTPRequest  aRequest    = -1;
	GHTTPBool throttle = (theTransferMgr->mThrottle > 0) ? GHTTPTrue:GHTTPFalse;
	
	// Fill in the transfer info
	theTransferInfoOut->mUnitID = theUnit->mPublicInfo.mUnitID;
	
	#if defined(NOFILE) || defined(AD_NO_FILE)
	{
		if (gsi_is_true(theTransferMgr->mAllocStreamBuffer))
		{
			// Allow ghttp to allocate a buffer for the file content
			aRequest = ghttpGetEx(theUnit->mDownloadURL, NULL, NULL, 0, NULL, throttle, GHTTPFalse, 
				(ghttpProgressCallback)adiTransferMgrDownloadProgressCallback,
				(ghttpCompletedCallback)adiTransferMgrDownloadCompletedCallback,
				(void*)theTransferMgr);
		}
		else
		{
			// Pass the chunks onto the developer, it's up to them to save to file or what
			aRequest = ghttpStreamEx(theUnit->mDownloadURL, NULL, NULL, 
				 throttle, GHTTPFalse,
	             (ghttpProgressCallback)adiTransferMgrDownloadProgressCallback, 
				 (ghttpCompletedCallback)adiTransferMgrDownloadCompletedCallback,
				 (void*)theTransferMgr);
		}
		theUnit->mResourceName[0] = '\0';
	}
	#else
	{
		AdiInterface * anInterface = theTransferMgr->mInterface;

        // set the expected filename from the crc
		gsi_char aURLCopy[GSI_AD_MAX_URL_LENGTH];
		gsi_char aSaveFileName[GSI_AD_MAX_FILENAME_LENGTH];

		// Download URLs are stored as ascii because this is what the backend currently supports
		// This copy adds support for GSI_UNICODE mode (for unicode save file name) 
		#if defined(GSI_UNICODE)
		AsciiToUCS2String(theUnit->mDownloadURL, aURLCopy);
		#else
		strcpy(aURLCopy, theUnit->mDownloadURL);
		#endif

		_tsnprintf(aSaveFileName, GSI_AD_MAX_FILENAME_LENGTH, _T("%s/%4.8x.bin"), anInterface->mCachePath, theUnit->mDownloadCRC);
		aSaveFileName[GSI_AD_MAX_FILENAME_LENGTH-1] = '\0';

		aRequest = ghttpSaveEx(aURLCopy, aSaveFileName,
		                   NULL, NULL, throttle, GHTTPFalse,
		                   adiTransferMgrDownloadProgressCallback, 
						   adiTransferMgrDownloadCompletedCallback,
						   (void*)theTransferMgr);
	}
	#endif

	if (IS_GHTTP_ERROR(aRequest))
	{
		#ifdef GHTTP_EXTENDEDERROR
		{
			switch(aRequest)
			{
			case GHTTPFailedToOpenFile:    return AdResult_FILE_CREATION_FAILED;
			case GHTTPInvalidPost:         return AdResult_HTTP_ERROR;
			case GHTTPInsufficientMemory:  return AdResult_OUT_OF_MEMORY;
			case GHTTPInvalidFileName:     return AdResult_FILE_CREATION_FAILED;
			default:
				return AdResult_UNEXPECTED_ERROR;
			};
		}
		#else
		return AdResult_HTTP_ERROR;
		#endif
	}

	if (throttle == GHTTPTrue)
		ghttpSetThrottle(aRequest, throttle);

	theTransferInfoOut->mRequest = aRequest;
	theTransferInfoOut->mConnectStartTime = current_time();
	theTransferInfoOut->mFileName = theUnit->mResourceName;
	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void AD_CALL adiTransferMgrThink(AdiTransferMgr* theTransferMgr)
{
	int i=0;

	// Bail if there are no downloads pending
	if (theTransferMgr->mTransferCount == 0)
		return;

	for (i=0; i < GSI_AD_MAX_TRANSFER_COUNT; i++)
	{
		if (theTransferMgr->mTransfers[i].mRequest != -1)
			ghttpRequestThink(theTransferMgr->mTransfers[i].mRequest);
	}
		
	GSI_UNUSED(theTransferMgr);
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void AD_CALL adiTransferMgrDestroy(AdiTransferMgr* theTransferMgr)
{
	ghttpCleanup();
	GSI_UNUSED(theTransferMgr);
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// Wrapper for GHTTP download progress
static void AD_CALL adiTransferMgrDownloadProgressCallback(GHTTPRequest request,
														   GHTTPState state,
														   const char * buffer,
														   GHTTPByteCount bufferLen,
														   GHTTPByteCount bytesReceived,
														   GHTTPByteCount totalSize,
														   void * param)
{
	AdiTransferMgr* aTransferMgr = (AdiTransferMgr*)param;
	AdiTransferInfo* aTransfer = adiTransferMgrGetTransferByRequest(aTransferMgr, request);
	AdDownloadProgressInfo anInfo;

	if (aTransfer == NULL)
		return; // a request that we don't know about!?

	// Pre-transfer state handling
	if (state < GHTTPReceivingFile)
	{
		// Check timeout expiration if still connecting
		if (state <= GHTTPConnecting)
		{
			// Timeout unresponsive servers
			if ((current_time() - aTransfer->mConnectStartTime) > aTransferMgr->mConnectTimeoutMs)
			{
				anInfo.mUnitId           = aTransfer->mUnitID;
				anInfo.mDownloadComplete = gsi_true;
				anInfo.mDownloadResult   = AdResult_TIMED_OUT;
				anInfo.mBuffer           = NULL;
				anInfo.mBufferLen        = 0;
				anInfo.mBytesReceived    = 0;
				anInfo.mTotalSize        = 0;
				anInfo.mFileName         = aTransfer->mFileName;
		
				// running too long, kill it
				ghttpCancelRequest(request);

				// Mark as invalid BEFORE notifying developer
				aTransfer->mRequest = -1;

				// call the developer callback
				(aTransferMgr->mDownloadProgressCallback)(aTransferMgr->mInterface, &anInfo,
													((AdiInterface*)aTransferMgr->mInterface)->mUserData);

				// Clear the internal info
				memset(aTransfer, 0, sizeof(AdiTransferInfo));
				aTransfer->mRequest = -1;
				aTransferMgr->mTransferCount--;
			}
		}
		// We only pass file download information to the developer
		return;
	}

	// Pass the data buffer to the developer
	aTransfer = adiTransferMgrGetTransferByRequest(aTransferMgr, request);
	if (aTransfer == NULL)
		return; // a request that we don't know about!?

	// Prepare the progress info
	anInfo.mUnitId           = aTransfer->mUnitID;
	anInfo.mDownloadComplete = gsi_false;
	anInfo.mDownloadResult   = AdResult_NO_ERROR;
	anInfo.mBuffer           = buffer;
	anInfo.mBufferLen        = bufferLen;
	anInfo.mBytesReceived    = bytesReceived;
	anInfo.mTotalSize        = totalSize;
	anInfo.mFileName         = aTransfer->mFileName;
	
	// call the developer callback
	(aTransferMgr->mDownloadProgressCallback)(aTransferMgr->mInterface, &anInfo,
										((AdiInterface*)aTransferMgr->mInterface)->mUserData);
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// Wrapper for GHTTP download completed
// Triggers developers PROGRESS callback since it's a multi-file download
static GHTTPBool AD_CALL adiTransferMgrDownloadCompletedCallback(GHTTPRequest request,
															GHTTPResult result,
															char * buffer,
															GHTTPByteCount bufferLen,
															void * param)
{
	AdiTransferMgr*        aTransferMgr   = (AdiTransferMgr*)param;
	AdiInterface*          anInterface    = (AdiInterface*)aTransferMgr->mInterface;
	AdiUnitMgr*            aUnitMgr       = &anInterface->mUnitMgr;
	AdiTransferInfo*       anInternalInfo = NULL;
	AdiUnit*               aUnit          = NULL;
	AdDownloadProgressInfo aDeveloperInfo; // a subset of the internal info given to the developer
	AdResult aResult = AdResult_NO_ERROR;

	memset(&aDeveloperInfo, 0, sizeof(aDeveloperInfo));

	// Find the internal transfer information
	anInternalInfo = adiTransferMgrGetTransferByRequest(aTransferMgr, request);
	if (anInternalInfo == NULL)
	{
		gsDebugFormat(GSIDebugCat_AD,GSIDebugType_Misc,GSIDebugLevel_HotError,
			"HTTP downloaded completed for unknown request %d\r\n", request);

		// huh? received completed callback for a transfer we don't know about!!
		aDeveloperInfo.mDownloadComplete = gsi_true;
		aDeveloperInfo.mUnitId           = GSI_AD_INVALID_UNIT_ID;
		aDeveloperInfo.mDownloadResult   = AdResult_UNEXPECTED_ERROR;
		assert(0);
		return GHTTPFalse;
	}
	else
	{ 
		gsDebugFormat(GSIDebugCat_AD,GSIDebugType_Misc,GSIDebugLevel_Notice,
			"HTTP downloaded completed for unit %d\r\n", anInternalInfo->mUnitID);

		aDeveloperInfo.mDownloadComplete = gsi_true;
		aDeveloperInfo.mUnitId           = anInternalInfo->mUnitID;

		aDeveloperInfo.mBuffer           = buffer;
		aDeveloperInfo.mBufferLen        = bufferLen;
		aDeveloperInfo.mBytesReceived    = anInternalInfo->mBytesReceived;
		aDeveloperInfo.mTotalSize        = anInternalInfo->mBytesTotal;
		aDeveloperInfo.mFileName         = anInternalInfo->mFileName;

		// Handle the result
		if (result == GHTTPSuccess)
		{
			aDeveloperInfo.mDownloadResult = AdResult_NO_ERROR;			
		}
		else
		{
			// Error while downloading!  
			aDeveloperInfo.mDownloadResult = AdResult_UNEXPECTED_ERROR;

			// Set all positions using this unit back to the defaults
			adiUnitMgrResetUnitInAllPositions(aUnitMgr, anInternalInfo->mUnitID);		
		}
	}

	// Mark this unit as "downloaded"
	//  ....also mark other units that use the same creative
	aResult = adiUnitMgrGetUnitById(aUnitMgr, anInternalInfo->mUnitID, &aUnit);
	if (aResult == AdResult_NO_ERROR)
	{
		// Clear any downloads for the same file
		adiUnitMgrClearDownloadsForCRC(aUnitMgr, aUnit->mDownloadCRC);
	}

	// Need to mark the HTTP request as done before calling this
//	anInternalInfo->mRequest = -1;

	// call the developer callback
	(aTransferMgr->mDownloadProgressCallback)(aTransferMgr->mInterface, &aDeveloperInfo,
										((AdiInterface*)aTransferMgr->mInterface)->mUserData);

	// Clear the transfer info
	memset(anInternalInfo, 0, sizeof(AdiTransferInfo));
	anInternalInfo->mRequest = -1;
	aTransferMgr->mTransferCount--;


	// Begin the next download 
	aResult = adiTransferMgrDispatchDownloads(aTransferMgr);
	if (aResult == AdResult_DOWNLOAD_COMPLETED)
	{
		// No more downloads to dispatch
		if (aTransferMgr->mTransferCount == 0)
		{
			(aTransferMgr->mDownloadCompletedCallback)(aTransferMgr->mInterface, AdResult_NO_ERROR,
												((AdiInterface*)aTransferMgr->mInterface)->mUserData);
			aTransferMgr->mDownloadCompletedCallback = NULL;
		}
	}
	else if (aResult != AdResult_NO_ERROR)
	{
	}

	// Return 1 will make the sdk free memory
	return GHTTPFalse;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiTransferMgrCancelDownloads(AdiTransferMgr* theTransferMgr)
{
	int i=0;

	// Bail out if we aren't downloading
	if (theTransferMgr->mDownloadCompletedCallback == 0)
		return AdResult_NO_ERROR;

	// Cancel any valid transfers
	for (i=0; i < GSI_AD_MAX_TRANSFER_COUNT; i++)
	{
		// For downloads in progress, cancel and dispatch the callback
		if (theTransferMgr->mTransfers[i].mRequest != -1)
		{
			AdDownloadProgressInfo anInfo;

			// Cancel the http request
			ghttpCancelRequest(theTransferMgr->mTransfers[i].mRequest);
			theTransferMgr->mTransfers[i].mRequest = -1;

			// Becase the http SDK won't trigger a callback, we have to do it manually
			anInfo.mUnitId           = theTransferMgr->mTransfers[i].mUnitID;
			anInfo.mDownloadComplete = gsi_true;
			anInfo.mDownloadResult   = AdResult_CANCELLED;
			anInfo.mBuffer           = NULL;
			anInfo.mBufferLen        = 0;
			anInfo.mBytesReceived    = theTransferMgr->mTransfers[i].mBytesReceived;
			anInfo.mTotalSize        = theTransferMgr->mTransfers[i].mBytesTotal;
			anInfo.mFileName         = theTransferMgr->mTransfers[i].mFileName;

			// call the developer callback
			(theTransferMgr->mDownloadProgressCallback)(theTransferMgr->mInterface, &anInfo,
												((AdiInterface*)theTransferMgr->mInterface)->mUserData);

			// Clear the transfer info
			memset(&theTransferMgr->mTransfers[i], 0, sizeof(AdiTransferInfo));
			theTransferMgr->mTransferCount--;
		}
	}

	// Call the completed callback
	(theTransferMgr->mDownloadCompletedCallback)(theTransferMgr->mInterface, AdResult_CANCELLED,
											((AdiInterface*)theTransferMgr->mInterface)->mUserData);
	theTransferMgr->mDownloadCompletedCallback = NULL;
	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static AdiTransferInfo* AD_CALL adiTransferMgrGetTransferByRequest(AdiTransferMgr* theTransferMgr, 
																   GHTTPRequest theRequest)
{
	int i=0;
	for (i=0; i < GSI_AD_MAX_TRANSFER_COUNT; i++)
	{
		if (theTransferMgr->mTransfers[i].mRequest == theRequest)
			return &theTransferMgr->mTransfers[i];
	}
	return NULL;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static AdiTransferInfo* AD_CALL adiTransferMgrGetTransferByUnitID(AdiTransferMgr* theTransferMgr,
															      AdUnitID theUnitID)
{
	int i=0;
	for (i=0; i < GSI_AD_MAX_TRANSFER_COUNT; i++)
	{
		if (theTransferMgr->mTransfers[i].mUnitID == theUnitID)
			return &theTransferMgr->mTransfers[i];
	}
	return NULL;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static AdiTransferInfo* AD_CALL adiTransferMgrGetTransferByCRC(AdiTransferMgr* theTransferMgr, 
															   gsi_u32 theCRC)
{
	AdiInterface* anInterface = (AdiInterface*)theTransferMgr->mInterface;
	AdiUnitMgr*   aUnitMgr    = &anInterface->mUnitMgr;

	int i=0;
	for (i=0; i < GSI_AD_MAX_TRANSFER_COUNT; i++)
	{
		AdUnitID anID = theTransferMgr->mTransfers[i].mUnitID;
		if (anID != GSI_AD_INVALID_UNIT_ID)
		{
			AdiUnit* aUnit = NULL;
			AdResult aResult = adiUnitMgrGetUnitById(aUnitMgr, anID, &aUnit);
			if ( (aResult == AdResult_NO_ERROR) && (aUnit != NULL) && 
				(aUnit->mDownloadCRC == theCRC))
			{
				return &theTransferMgr->mTransfers[i];
			}
		}

	}
	return NULL;
}


