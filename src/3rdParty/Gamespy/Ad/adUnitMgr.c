///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#include "adUnitMgr.h"


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// This controls the rate at which data is read from a file for crc checks
// May be increased or reduced
#define GSI_AD_READ_BUFFER_SIZE   1024


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static AdResult AD_CALL adiUnitMgrGrowArray(AdiUnitMgr* theUnitMgr);
static AdResult AD_CALL adiUnitMgrFindCacheFile(AdiUnitMgr* theUnitMgr, gsi_i32 theFileCRC, gsi_char theFileNameOut[GSI_AD_MAX_FILENAME_LENGTH]);
static AdResult AD_CALL adiUnitMgrVerifyCRC(AdiUnitMgr* theUnitMgr, const gsi_char* theFileName, gsi_i32 theCRC);


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiUnitMgrInit(AdiUnitMgr* theUnitMgr, gsi_u32 aCapacity, 
								gsi_u32 aGrowBy, const gsi_char * theCachePath)
{
	// Use default value when set to zero
	//gsi_u32 aCapacity = GSI_AD_UNIT_ARRAY_INITIAL_CAPACITY;
	//gsi_u32 aGrowBy   = GSI_AD_UNIT_ARRAY_GROWBY;
		
	// Sanity check memory settings
	if (aGrowBy == 0 && aCapacity < GSI_AD_POSITION_COUNT)
		return AdResult_INVALID_MEMORY_SETTINGS;
	if ((aCapacity + aGrowBy) > GSI_AD_UNIT_ARRAY_MAX_CAPACITY)
		return AdResult_INVALID_MEMORY_SETTINGS;
	#if defined(GSI_AD_STATIC_MEM) && (GSI_AD_UNIT_ARRAY_GROWBY > 0)
		return AdResult_INVALID_MEMORY_SETTINGS;
	#endif

	#if defined(GSI_AD_STATIC_MEM)
	{
		static AdiUnit gStaticUnitArray[GSI_AD_UNIT_ARRAY_INITIAL_CAPACITY];
		theUnitMgr->mArrayData = gStaticUnitArray;

		theUnitMgr->mArrayCapacity = GSI_AD_UNIT_ARRAY_INITIAL_CAPACITY;

		GSI_UNUSED(aCapacity);
		GSI_UNUSED(aGrowBy);
	}
	#else
	{
		// Allocate memory
		theUnitMgr->mArrayData = (AdiUnit*)gsimalloc(sizeof(AdiUnit)*aCapacity);
		if (theUnitMgr->mArrayData == NULL)
			return AdResult_OUT_OF_MEMORY;

		theUnitMgr->mArrayCapacity = aCapacity;
	}
	#endif

	theUnitMgr->mCachePath = theCachePath;

	// Init the array
	adiUnitMgrReset(theUnitMgr);

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void AD_CALL adiUnitMgrDestroy(AdiUnitMgr* theUnitMgr)
{
	if (theUnitMgr->mArrayCount > 0)
		adiUnitMgrReset(theUnitMgr);

	#if !defined(GSI_AD_STATIC_MEM)
		gsifree(theUnitMgr->mArrayData);
	#endif

	theUnitMgr->mArrayData     = NULL;
	theUnitMgr->mArrayCount    = 0;
	theUnitMgr->mArrayCapacity = 0;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiUnitMgrRegisterPosition(AdiUnitMgr* theUnitMgr, const char * thePositionName,
										    const AdUnitID theDefaultUnitId)
{
	int i=0;
	gsi_i32 anIndex = -1;
	AdiPosition* aPosition = NULL;

	// Check parameters
	if (theUnitMgr == NULL)
		return AdResult_INVALID_PARAMETERS;
	if (thePositionName == NULL)
		return AdResult_INVALID_PARAMETERS;
	
	// Dual purpose loop
	for(i=0; i < GSI_AD_POSITION_COUNT; i++)
	{
		// find first unused index
		if (anIndex == -1 && theUnitMgr->mPositions[i].mName[0] == '\0')
			anIndex = i;
		// check if thePositionName already exists
		else if (strcmp(theUnitMgr->mPositions[i].mName, thePositionName)==0)
		{
			anIndex = i;
			break;
		}
	}

	// Index -1 means the array is at capacity
	if (anIndex == -1)
		return AdResult_ARRAY_FULL;

	// Insert/Overwrite at the index
	aPosition = &theUnitMgr->mPositions[anIndex];
	strcpy(aPosition->mName, thePositionName);
	aPosition->mUnitID = theDefaultUnitId;
	aPosition->mDefaultUnitID = theDefaultUnitId;
	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiUnitMgrRegisterUnit(AdiUnitMgr* theUnitMgr, const AdUnitInfo* theUnitInfo)
{
	// Does the unit already exist within the array?
	AdiUnit* aUnit   = NULL;
	AdResult aResult = AdResult_NO_ERROR;
	int      anIndex = 0;

	// Is this a valid unit id?
	if ((theUnitInfo == NULL) || (theUnitInfo->mUnitID == GSI_AD_INVALID_UNIT_ID))
		return AdResult_INVALID_PARAMETERS;

	// Check if the unit already exists
	aResult = adiUnitMgrGetUnitById(theUnitMgr, theUnitInfo->mUnitID, &aUnit);
	if (aResult == AdResult_NO_ERROR)
		return AdResult_UNIT_ALREADY_REGISTERED;

	// Is there room in the array?
	if (theUnitMgr->mArrayCount == theUnitMgr->mArrayCapacity)
	{
		// No room, can we grow?
		aResult = adiUnitMgrGrowArray(theUnitMgr);
		if (aResult != AdResult_NO_ERROR)
			return aResult;
	}

	// Add the unit to the array
	for (anIndex = 0; anIndex < theUnitMgr->mArrayCapacity; anIndex++)
	{
		AdiUnit* aUnit = &theUnitMgr->mArrayData[anIndex];
		if (aUnit->mPublicInfo.mUnitID == GSI_AD_INVALID_UNIT_ID)
		{
			// Copy theUnitInfo into our internal array

			aUnit->mPublicInfo.mUnitID      = theUnitInfo->mUnitID;
			
			if (theUnitInfo->mLocalResourceName == NULL)
				aUnit->mResourceName[0] = '\0';
			else
				_tcscpy(aUnit->mResourceName, theUnitInfo->mLocalResourceName);

			if (theUnitInfo->mExtraInfo == NULL)
				aUnit->mExtraInfo[0] = '\0';
			else
				strcpy(aUnit->mExtraInfo, theUnitInfo->mExtraInfo);

			// Set the string pointers to our *internal copy*
			aUnit->mPublicInfo.mLocalResourceName = aUnit->mResourceName;
			aUnit->mPublicInfo.mExtraInfo         = aUnit->mExtraInfo;
			theUnitMgr->mArrayCount++;

			aUnit->mDownloadRequired = gsi_false;
			//aUnit->mHasChanged = gsi_false;

			gsDebugFormat(GSIDebugCat_AD, GSIDebugType_Misc, GSIDebugLevel_Comment,
				"Registered Ad %d\r\n", theUnitInfo->mUnitID);
			return AdResult_NO_ERROR;
		}
	}

	// If we got here, we failed to find a spot in the array!
	return AdResult_UNEXPECTED_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// Update a unit from an Active Units query
///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiUnitMgrParseUnitUpdate(AdiUnitMgr * theUnitMgr, GSXmlStreamReader theSoapData, 
										   AdUnitID theUnitID)
{
	AdResult aResult = AdResult_NO_ERROR;
	AdiUnit* aUnitToUpdate = NULL;

	const char * strValue = NULL;
	int intValue = 0;

	gsi_bool changed = gsi_false;

	// Check parameters
	GS_ASSERT(theUnitMgr != NULL);
	GS_ASSERT(theSoapData != NULL);
	GS_ASSERT(theUnitID != GSI_AD_INVALID_UNIT_ID);
	if (theUnitMgr == NULL)
		return AdResult_INVALID_PARAMETERS;
	if (theSoapData == NULL)
		return AdResult_INVALID_PARAMETERS;
	if (theUnitID == GSI_AD_INVALID_UNIT_ID)
		return AdResult_INVALID_PARAMETERS;

	// find (or create) the advertisement
	aResult = adiUnitMgrGetUnitById(theUnitMgr, theUnitID, &aUnitToUpdate);
	if (aResult == AdResult_UNIT_NOT_FOUND)
	{
		// Create a placeholder unit using only the id
		AdUnitInfo aNewUnitInfo;
		memset(&aNewUnitInfo, 0, sizeof(aNewUnitInfo));
		aNewUnitInfo.mUnitID = theUnitID;

		// Insert the new unit
		aResult = adiUnitMgrRegisterUnit(theUnitMgr, &aNewUnitInfo);
		if (aResult != AdResult_NO_ERROR)
			return aResult;

		// This should never fail now
		aResult = adiUnitMgrGetUnitById(theUnitMgr, theUnitID, &aUnitToUpdate);
		GS_ASSERT(aResult == AdResult_NO_ERROR);
	}
	else if (aResult != AdResult_NO_ERROR)
		return aResult;

	// skip the autoStop value
	gsXmlReadChildAsInt(theSoapData, "autoStop", &intValue);

	// Copy download url
	strValue = NULL;
	intValue = 0;
	if (gsi_is_false(gsXmlReadChildAsString(theSoapData, "url", &strValue, &intValue)))
	{
		gsDebugFormat(GSIDebugCat_AD, GSIDebugType_Misc, GSIDebugLevel_WarmError,
			"url element not found in GetTargettedAdResult\r\n");
		// fall through
	}
	if (strValue == NULL)
	{
		if (aUnitToUpdate->mDownloadURL[0] != '\0')
			changed = gsi_true;
		aUnitToUpdate->mDownloadURL[0] = '\0';
	}
	else if (strncmp(aUnitToUpdate->mDownloadURL, strValue, (unsigned long)intValue) != 0)
	{
		changed = gsi_true;
		aUnitToUpdate->mDownloadRequired = gsi_true;
		strncpy(aUnitToUpdate->mDownloadURL, strValue, (unsigned long)min(intValue, GSI_AD_MAX_URL_LENGTH-1));
		aUnitToUpdate->mDownloadURL[GSI_AD_MAX_URL_LENGTH-1] = '\0';
	}

	// Copy the crc
	if (gsi_is_false(gsXmlReadChildAsInt(theSoapData, "crc", &intValue)))
	{
		gsDebugFormat(GSIDebugCat_AD, GSIDebugType_Misc, GSIDebugLevel_WarmError,
			"crc element not found in GetTargettedAdResult\r\n");
		// fall through
	}
	if (intValue != (int)aUnitToUpdate->mDownloadCRC)
	{
		aUnitToUpdate->mDownloadCRC = (unsigned int)intValue;
		changed = gsi_true;
	}

	// Copy extra data
	strValue = NULL;
	intValue = 0;
	if (gsi_is_false(gsXmlReadChildAsString(theSoapData, "userData", &strValue, &intValue)))
	{
		gsDebugFormat(GSIDebugCat_AD, GSIDebugType_Misc, GSIDebugLevel_WarmError,
			"userData element not found in GetTargettedAdResult\r\n");
		// fall through
	}
	if (strValue == NULL)
	{
		if (aUnitToUpdate->mExtraInfo[0] != '\0')
			changed = gsi_true;
	}
	else if (strncmp(aUnitToUpdate->mExtraInfo, strValue, (unsigned long)intValue) != 0)
	{
		changed = gsi_true;
		strncpy(aUnitToUpdate->mExtraInfo, strValue, (unsigned long)min(intValue, GSI_AD_MAX_EXTRA_DATA_LENGTH-1));
		aUnitToUpdate->mExtraInfo[GSI_AD_MAX_EXTRA_DATA_LENGTH-1] = '\0';
	}

	// If it's changed, we may need to download a new creative
	if (changed)
	{
		// Check if the new creative exists in the cache
		gsi_char aCacheFileName[GSI_AD_MAX_FILENAME_LENGTH];
		aResult = adiUnitMgrFindCacheFile(theUnitMgr, (int)aUnitToUpdate->mDownloadCRC, aCacheFileName);
		if (aResult == AdResult_NO_ERROR)
		{
			// use the cached file
			aUnitToUpdate->mDownloadRequired = gsi_false;
			_tcscpy(aUnitToUpdate->mResourceName, aCacheFileName);
			gsDebugFormat(GSIDebugCat_AD, GSIDebugType_Misc, GSIDebugLevel_Notice,
				"No download required for unit %d \r\n", aUnitToUpdate->mPublicInfo.mUnitID);
		}
		else // couldn't find the file, try to download
		{
			// If the download url isn't valid, assume the developer will know what to do with it
			if (strncmp(aUnitToUpdate->mDownloadURL, "http://", 7) !=0 && strncmp(aUnitToUpdate->mDownloadURL, "https://", 8) !=0)
			{
				aUnitToUpdate->mDownloadRequired = gsi_false;

				#if defined (GSI_UNICODE)
				UCS2ToAsciiString(aUnitToUpdate->mResourceName, aUnitToUpdate->mDownloadURL);
				#else
				strcpy(aUnitToUpdate->mResourceName, aUnitToUpdate->mDownloadURL);
				#endif

				gsDebugFormat(GSIDebugCat_AD, GSIDebugType_Misc, GSIDebugLevel_Notice,
					"Using local resource string for unit %d \r\n", aUnitToUpdate->mPublicInfo.mUnitID);
			}
			else
			{
				aUnitToUpdate->mDownloadRequired = gsi_true;
				_tcscpy(aUnitToUpdate->mResourceName, aCacheFileName);
				gsDebugFormat(GSIDebugCat_AD, GSIDebugType_Misc, GSIDebugLevel_Notice,
					"Download required for unit %d\r\n", aUnitToUpdate->mPublicInfo.mUnitID);
			}
		}
	}		

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiUnitMgrGetUnitByPosition(AdiUnitMgr* theUnitMgr, 
											 const char * thePositionName, 
											 AdiUnit** theUnitOut)
{
	AdiUnit* aCurrentUnit = NULL;
	AdUnitID aCurrentID = GSI_AD_INVALID_UNIT_ID;
	AdUnitID aDefaultID = GSI_AD_INVALID_UNIT_ID;
	AdResult aResult = AdResult_NO_ERROR;
	int i=0;

	// Find the position
	if (thePositionName == NULL)
		return AdResult_POSITION_NOT_FOUND;
	
	for (i=0; i < GSI_AD_POSITION_COUNT; i++)
	{
		if (theUnitMgr->mPositions[i].mName != NULL &&
			strcmp(theUnitMgr->mPositions[i].mName, thePositionName)==0)
		{
			aCurrentID = theUnitMgr->mPositions[i].mUnitID;
			aDefaultID = theUnitMgr->mPositions[i].mDefaultUnitID;
			break;
		}
	}
	if (i == GSI_AD_POSITION_COUNT)
		return AdResult_POSITION_NOT_FOUND;

	// Return the default unit if the current one still has to been downloaded
	aResult = adiUnitMgrGetUnitById(theUnitMgr, aCurrentID, &aCurrentUnit);
	if (aResult != AdResult_NO_ERROR)
		return aResult;

	if (aCurrentUnit->mDownloadRequired == gsi_false)
	{
		*theUnitOut = aCurrentUnit;
		return AdResult_NO_ERROR;
	}

	// Return the default unit for this position
	return adiUnitMgrGetUnitById(theUnitMgr, aDefaultID, theUnitOut);
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiUnitMgrSetUnitForPosition(AdiUnitMgr* theUnitMgr,
											  const char * thePositionName,
											  AdUnitID theUnitId)
{
	// Find the position
	int i=0;
	for (i=0; i < GSI_AD_POSITION_COUNT; i++)
	{
		if (strcmp(theUnitMgr->mPositions[i].mName, thePositionName)==0)
		{
			#if defined(NOFILE) || defined(AD_NO_FILE)
			// Force re-downloading when disk caching is disabled.  
			//    Todo: Implement memory caching, or make it easier for developers that don't disk cache.
			if (theUnitMgr->mPositions[i].mUnitID != theUnitId)
			{
				AdiUnit * aUnitInfo;
				if (AdResult_NO_ERROR == adiUnitMgrGetUnitById(theUnitMgr, theUnitId, &aUnitInfo))
					aUnitInfo->mDownloadRequired = gsi_true;
			}
			#endif
			theUnitMgr->mPositions[i].mUnitID = theUnitId;
			return AdResult_NO_ERROR;
		}
	}
	return AdResult_POSITION_NOT_FOUND;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// If a file download fails, all positions that were expecting that file
// must go back to the default values
AdResult AD_CALL adiUnitMgrResetUnitInAllPositions(AdiUnitMgr* theUnitMgr, 
												   AdUnitID theUnitIdToRemove)

{
	// Loop through each position
	int i=0;
	for (i=0; i < GSI_AD_POSITION_COUNT; i++)
	{
		if (theUnitMgr->mPositions[i].mUnitID == theUnitIdToRemove)
			theUnitMgr->mPositions[i].mUnitID = theUnitMgr->mPositions[i].mDefaultUnitID;
	}
	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiUnitMgrGetUnitById(AdiUnitMgr* theUnitMgr, 
									   AdUnitID    theUnitID, 
									   AdiUnit**   theUnitOut)
{
	int anIndex = 0;
	for (; anIndex < theUnitMgr->mArrayCapacity; anIndex++)
	{
		AdiUnit* aUnit = &theUnitMgr->mArrayData[anIndex];
		if (aUnit->mPublicInfo.mUnitID == theUnitID)
		{
			*theUnitOut = aUnit;
			return AdResult_NO_ERROR;
		}
	}
	return AdResult_UNIT_NOT_FOUND;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// May invalidate current pointers
AdResult AD_CALL adiUnitMgrGrowArray(AdiUnitMgr* theUnitMgr)
{
	// Growth is not permitted in static memory mode
	#if (GSI_AD_UNIT_ARRAY_GROWBY == 0)
	{
		GSI_UNUSED(theUnitMgr);
		return AdResult_ARRAY_FULL;
	}
	#else
	{
		void* aNewDataPtr    = NULL;
		gsi_i32 aCurDataSize = theUnitMgr->mArrayCapacity * sizeof(AdiUnit);
		gsi_i32 aNewCapacity = 0; // calculated below
		gsi_i32 aNewDataSize = 0; // calculated below

		// Return if we're already at capacity
		if (theUnitMgr->mArrayCapacity >= GSI_AD_UNIT_ARRAY_MAX_CAPACITY)
			return AdResult_ARRAY_FULL;

		// Increase capacity (limit to maximum)
		aNewCapacity = theUnitMgr->mArrayCapacity + GSI_AD_UNIT_ARRAY_GROWBY;
		if (aNewCapacity > GSI_AD_UNIT_ARRAY_MAX_CAPACITY)
			aNewCapacity = GSI_AD_UNIT_ARRAY_MAX_CAPACITY;
		aNewDataSize = aNewCapacity * sizeof(AdiUnit);

		// Check if we're at capacity
		if (aCurDataSize == aNewDataSize)
			return AdResult_ARRAY_FULL;

		// Resize the memory buffer
		aNewDataPtr = gsirealloc(theUnitMgr->mArrayData, aNewDataSize);
		if (aNewDataPtr == NULL)
			return AdResult_OUT_OF_MEMORY;

		// Init the new records to 0
		memset(((char*)aNewDataPtr)+aCurDataSize, 0, aNewDataSize-aCurDataSize);

		theUnitMgr->mArrayData     = aNewDataPtr;
		theUnitMgr->mArrayCapacity = aNewCapacity;
		return AdResult_NO_ERROR;
	}
	#endif
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdiUnit* AD_CALL adiUnitMgrIterBegin(AdiUnitMgr* theUnitMgr, gsi_i32* theIter)
{
	*theIter = 0;
	return adiUnitMgrIterNext(theUnitMgr, theIter);
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdiUnit* AD_CALL adiUnitMgrIterNext(AdiUnitMgr* theUnitMgr, gsi_i32* theIter)
{
	// Find next used index, checking for end of array
	while(*theIter < theUnitMgr->mArrayCapacity)
	{
		AdiUnit* aUnit = &theUnitMgr->mArrayData[(*theIter)++];
		if (aUnit->mPublicInfo.mUnitID != GSI_AD_INVALID_UNIT_ID)
			return aUnit;
	}
	// end of array was reached
	return NULL;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static AdResult AD_CALL adiUnitMgrFindCacheFile(AdiUnitMgr* theUnitMgr, gsi_i32 theFileCRC, 
												gsi_char theFileNameOut[GSI_AD_MAX_FILENAME_LENGTH])
{
	// Check parameters
	if (theUnitMgr == NULL)
		return AdResult_INVALID_PARAMETERS;
	if (theFileCRC == 0)
		return AdResult_INVALID_PARAMETERS;

	// set the expected filename from the crc
	_tsnprintf(theFileNameOut, GSI_AD_MAX_FILENAME_LENGTH, _T("%s/%4.8x.bin"), theUnitMgr->mCachePath, theFileCRC);
	theFileNameOut[GSI_AD_MAX_FILENAME_LENGTH-1] = '\0';

	// Verify the CRC (if we have the file)
	return adiUnitMgrVerifyCRC(theUnitMgr, theFileNameOut, theFileCRC);
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static AdResult AD_CALL adiUnitMgrVerifyCRC(AdiUnitMgr* theUnitMgr, 
											const gsi_char* theFileName, 
											gsi_i32 theCRC)
{
#if defined(NOFILE) || defined(AD_NO_FILE)
	GSI_UNUSED(theUnitMgr);
	GSI_UNUSED(theFileName);
	GSI_UNUSED(theCRC);
	return AdResult_NOFILE_DEFINED;
#else

	FILE*       aFile = NULL;
	unsigned char aReadBuf[GSI_AD_READ_BUFFER_SIZE]; // how many bytes to read in at a time
	gsi_i32     aHashCode = 0;
	AdByteCount aBytesRead = 0;

	// check parameters
	if (theUnitMgr == NULL)
		return AdResult_INVALID_PARAMETERS;
	if (theFileName == NULL)
		return AdResult_INVALID_PARAMETERS;
	if (theCRC == 0)
		return AdResult_INVALID_PARAMETERS;

	// Open the file
	aFile = _tfopen(theFileName, _T("rb"));
	if (aFile == NULL)
		return AdResult_FILE_NOT_FOUND;
	
	// CRC code taken from gstats.c
	#define MULTIPLIER -1664117991
	aBytesRead = fread(aReadBuf, 1, GSI_AD_READ_BUFFER_SIZE, aFile);
	while(aBytesRead > 0)
	{
		int i=0;
		for (i=0; i<aBytesRead; i++)
			aHashCode = aHashCode * MULTIPLIER + aReadBuf[i];

		aBytesRead = fread(aReadBuf, 1, GSI_AD_READ_BUFFER_SIZE, aFile);		
	} 

	fclose(aFile);

	// Check the result
	if (aHashCode != theCRC)
	{
		// Failure
		gsDebugFormat(GSIDebugCat_AD, GSIDebugType_Misc, GSIDebugLevel_Notice,
			"CRC check failed for cached file %s\r\n", theFileName);
		return AdResult_INVALID_CRC;
	}
	else
	{
		// Success
		gsDebugFormat(GSIDebugCat_AD, GSIDebugType_Misc, GSIDebugLevel_Notice,
			"CRC verified for cached file %s\r\n", theFileName);
		return AdResult_NO_ERROR;
	}
#endif
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiUnitMgrReset(AdiUnitMgr* theUnitMgr)
{
	// Check parameters
	if (theUnitMgr->mArrayData == NULL)
		return AdResult_INVALID_PARAMETERS;

	// Clear units
	theUnitMgr->mArrayCount = 0;
	if (theUnitMgr->mArrayCapacity > 0)
	{
		gsi_u32 aDataSize = theUnitMgr->mArrayCapacity * sizeof(AdiUnit);
		memset(theUnitMgr->mArrayData, 0, aDataSize);
	}

	// Clear positions (requires developers to re-register defaults
	memset(theUnitMgr->mPositions, 0, sizeof(theUnitMgr->mPositions));

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiUnitMgrClearDownloadsForCRC(AdiUnitMgr* theUnitMgr, gsi_u32 theCRC)
{
	gsi_i32 anIter = 0;
	AdiUnit *aUnit = adiUnitMgrIterBegin(theUnitMgr, &anIter);
	while(aUnit != NULL)
	{
		if (aUnit->mDownloadCRC == theCRC)
			aUnit->mDownloadRequired = gsi_false;
		aUnit = adiUnitMgrIterNext(theUnitMgr, &anIter);
	}
	return AdResult_NO_ERROR;
}
