///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#include "adi.h"
#include "adQueryMgr.h"
#include "adInterface.h"

#include "../common/gsXML.h"


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// adQueryMgr specific web service settings
#define GSI_AD_GETTARGETTEDAD   "GetTargettedAd"
#define GSI_AD_REPORTUSAGE      "ReportAdUsage"

#define GSI_AD_SERVICE_REPORTUSAGE_SOAPACTION "SOAPAction: \"http://gamespy.net/ad/ReportAdUsage\""
#define GSI_AD_SERVICE_UPDATEQUERY_SOAPACTION "SOAPAction: \"http://gamespy.net/ad/GetTargettedAd\""

#define GSI_AD_SERVICE_NAMESPACE_COUNT     1
const char * GSI_AD_SERVICE_NAMESPACES[GSI_AD_SERVICE_NAMESPACE_COUNT] =
{
	"ns1=\"http://gamespy.net/ad/\""
};


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// Soap Callbacks
static void adiQueryMgrSendUpdateQueryCallback(GHTTPResult theResult, GSXmlStreamWriter theSoapRequestData, GSXmlStreamReader theSoapResponseData, void* theUserData);
static void adiQueryMgrSendUsageReportCallback(GHTTPResult theResult, GSXmlStreamWriter theSoapRequestData, GSXmlStreamReader theSoapResponseData, void* theUserData);


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiQueryMgrInit(AdiQueryMgr*   theQueryMgr,
								 AdInterfacePtr theInterface,
								 const char*    theServerURL,
								 const gsi_char*    theOfflineFileName,
								 gsi_bool       isOfflineOnly)
{
	const gsi_char* anOfflineFileName = theOfflineFileName;

	// Check parameters
	if (theQueryMgr == NULL)
		return AdResult_INVALID_PARAMETERS;
	if ((theServerURL != NULL) && (strlen(theServerURL) > sizeof(theQueryMgr->mServerURL)))
		return AdResult_INVALID_PARAMETERS;

	memset(theQueryMgr, 0, sizeof(AdiQueryMgr));
	
	// Init offline file
    #if defined(NOFILE) || defined(AD_NO_FILE)
	{
		theQueryMgr->mOfflineFileName[0] = '\0';
		GSI_UNUSED(anOfflineFileName);
	}
	#else
	{
		FILE* aDataFile = NULL;

		// store the offline filename
		if (anOfflineFileName == NULL)
			anOfflineFileName = GSI_AD_DEFAULT_FILE_NAME;
		_tcscpy(theQueryMgr->mOfflineFileName, anOfflineFileName);

		// Check if it already exists
		aDataFile = _tfopen(theQueryMgr->mOfflineFileName, _T("r+"));
		if (aDataFile == NULL)
		{
			// create file ?
			aDataFile = _tfopen(theQueryMgr->mOfflineFileName, _T("w"));
			if (aDataFile == NULL)
				return AdResult_FILE_CREATION_FAILED;
		}
	
		// close it (will reopen when needed)
		if (aDataFile != NULL)
			fclose(aDataFile);
	}
	#endif

	// Setup session instances  (separates network traffic from other instances)
	if (theServerURL == NULL)
		strcpy(theQueryMgr->mServerURL,GSI_AD_DEFAULT_QUERYSERVER_URL);
	else
		strcpy(theQueryMgr->mServerURL,theServerURL);

	theQueryMgr->mInterface = theInterface;
	
	if (isOfflineOnly != gsi_false)
		theQueryMgr->mIsOffline = gsi_true;
	else
		theQueryMgr->mIsOffline = gsi_false;

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiQueryMgrReset(AdiQueryMgr* theQueryMgr)
{
	if (theQueryMgr->mSendingUpdateQuery != gsi_false)
		adiQueryMgrCancelUpdateQuery(theQueryMgr);
	if (theQueryMgr->mSendingUsageReport != gsi_false)
		adiQueryMgrCancelUsageReport(theQueryMgr);

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiQueryMgrCancelUpdateQuery(AdiQueryMgr* theQueryMgr)
{
	GSI_UNUSED(theQueryMgr);

	// Cancel is not currently supported
	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiQueryMgrCancelUsageReport(AdiQueryMgr* theQueryMgr)
{
	GSI_UNUSED(theQueryMgr);

	// Cancel is not currently supported
	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static void adiQueryMgrSendUpdateQueryCallback(GHTTPResult theResult, GSXmlStreamWriter theSoapRequestData, 
											   GSXmlStreamReader theSoapResponseData, void* theUserData)
{
	AdiQueryMgr* aQueryMgr = (AdiQueryMgr*)theUserData;
	AdResult aTranslatedResult = AdResult_NO_ERROR;
	//gsi_bool parseResult = gsi_false;

	aQueryMgr->mSendingUpdateQuery = gsi_false;


	// Check for a soap error
	switch(theResult)
	{
	case GHTTPRequestCancelled:	aTranslatedResult = AdResult_CANCELLED; break;
	case GHTTPSuccess:          aTranslatedResult = AdResult_NO_ERROR;  break;
	default:
		aTranslatedResult = AdResult_SOAP_ERROR;
		break;
	};

	// Soap success, check for server error
	if (aTranslatedResult == AdResult_NO_ERROR)
	{
		int aServerStatus = 0;

		// Check server reported status
		if (gsi_is_false(gsXmlMoveToStart(theSoapResponseData)) ||
			gsi_is_false(gsXmlMoveToNext(theSoapResponseData, "GetTargettedAdResponse")) ||
			gsi_is_false(gsXmlMoveToChild(theSoapResponseData, "GetTargettedAdResult")) ||
			gsi_is_false(gsXmlReadChildAsInt(theSoapResponseData, "statusCode", &aServerStatus)) ||
			aServerStatus != AdResult_NO_ERROR ||
			gsi_is_false(gsXmlMoveToChild(theSoapResponseData, "ads")) 
			)
		{
			//aServerStatus
			//  case -1: invalid parameters (null data)
			//  case -2: invalid parameters (array length mismatch)
			aTranslatedResult = AdResult_RESPONSE_INVALID;
		}
		else
		{
			// Read in the advertisement array (already positioned)
			AdiInterface* anInterface = (AdiInterface*)aQueryMgr->mInterface;
			AdiUnitMgr* aUnitMgr = &anInterface->mUnitMgr;
			int i=0;

			// we require one ad per position
			for (i=0; i < GSI_AD_POSITION_COUNT; i++)
			{
				// read the position name
				char positionCopy[GSI_AD_MAX_POSITION_NAME_LENGTH];
				const char * positionName;
				int positionLen;
				AdUnitID adId;

				if (aUnitMgr->mPositions[i].mName[0] == '\0')
					continue;

				if (gsi_is_false(gsXmlMoveToNext(theSoapResponseData, "IGNAdObject")) ||
					gsi_is_false(gsXmlReadChildAsString(theSoapResponseData, "positionName", &positionName, &positionLen)) ||
					positionLen > GSI_AD_MAX_POSITION_NAME_LENGTH ||
					gsi_is_false(gsXmlReadChildAsInt(theSoapResponseData, "adId", (int*)&adId)) ||
					(adId == (AdUnitID)GSI_AD_INVALID_UNIT_ID) ||
					AdResult_NO_ERROR != adiUnitMgrParseUnitUpdate(aUnitMgr, theSoapResponseData, adId)
					)
				{
					aTranslatedResult = AdResult_RESPONSE_INVALID;
					break;
				}
				strncpy(positionCopy, positionName, (unsigned long)min(positionLen, GSI_AD_MAX_POSITION_NAME_LENGTH-1));
				positionCopy[min(positionLen,GSI_AD_MAX_POSITION_NAME_LENGTH-1)] = '\0';
				if (AdResult_NO_ERROR != adiUnitMgrSetUnitForPosition(aUnitMgr, positionCopy, adId))
				{
					aTranslatedResult = AdResult_RESPONSE_INVALID;
					break;
				}
			}
		}
	}

	// Trigger the callback
	(aQueryMgr->mCheckForUpdatesCallback)(aQueryMgr->mInterface, aTranslatedResult, ((AdiInterface*)aQueryMgr->mInterface)->mUserData);

	GSI_UNUSED(theSoapRequestData);
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// TODO: Use static request data
AdResult AD_CALL adiQueryMgrSendUpdateQuery(AdiQueryMgr * theQueryMgr, 
									AdiUnitMgr *  theUnitMgr,
									gsi_u32       theGameId,
									gsi_u32       theProfileId,
									gsi_u32       theSex,
									gsi_u32       theBirthDay,
									gsi_u32       theBirthMonth,
									gsi_u32       theBirthYear,
									const char*   theCountryCode,
									AdQueryForActiveUnitsCallback theCallback,
									gsi_time      theTimeoutMs)
{
	GSXmlStreamWriter aSoapRequest;
	char aTargetString[GSI_AD_MAX_TARGET_STRING_LENGTH];
	int i=0;
	
	// Check parameters
	if (theQueryMgr == NULL || theUnitMgr == NULL)
		return AdResult_INVALID_PARAMETERS;

	// Is there a query in progress?
	if (theQueryMgr->mSendingUpdateQuery)
		return AdResult_QUERY_PENDING;

	aSoapRequest = gsXmlCreateStreamWriter(GSI_AD_SERVICE_NAMESPACES, GSI_AD_SERVICE_NAMESPACE_COUNT);
	if (aSoapRequest == NULL)
		return AdResult_OUT_OF_MEMORY;

	// Fill in the targetting info
	if (theBirthYear != 0)
		sprintf(aTargetString, "birthday=%d/%d/%d,profileid=%d,sex=%d,locale=%s", theBirthDay, theBirthMonth, theBirthYear, theProfileId, theSex, theCountryCode);
	else
		sprintf(aTargetString, "profileid=%d,sex=%d,locale=%s", theProfileId, theSex, theCountryCode);

	// Construct the soap request
	gsXmlWriteOpenTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, GSI_AD_GETTARGETTEDAD);
		gsXmlWriteIntElement(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "gameid", theGameId);
		gsXmlWriteOpenTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "locationName");
		{
			// add locations
			for (i=0; i < GSI_AD_POSITION_COUNT; i++)
			{
				if (theUnitMgr->mPositions[i].mName[0] != '\0')
					gsXmlWriteStringElement(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "string", theUnitMgr->mPositions[i].mName); 
			}
		}
		gsXmlWriteCloseTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "locationName");
		gsXmlWriteStringElement(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "target", aTargetString); 
		gsXmlWriteIntElement(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "uniqueId", theProfileId); 
	gsXmlWriteCloseTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, GSI_AD_GETTARGETTEDAD);
	gsXmlCloseWriter(aSoapRequest);

	// Execute a soap call
	gsiExecuteSoap(theQueryMgr->mServerURL, GSI_AD_SERVICE_UPDATEQUERY_SOAPACTION, 
		aSoapRequest, adiQueryMgrSendUpdateQueryCallback, theQueryMgr);
	
	// Wait for the response
	theQueryMgr->mSendingUpdateQuery = gsi_true;
	theQueryMgr->mCheckForUpdatesCallback = theCallback;

	GSI_UNUSED(theTimeoutMs);

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
static void adiQueryMgrSendUsageReportCallback(GHTTPResult theResult, GSXmlStreamWriter theSoapRequestData, 
											   GSXmlStreamReader theSoapResponseData, void* theUserData)
{
	AdiQueryMgr* aQueryMgr = (AdiQueryMgr*)theUserData;
	AdResult aTranslatedResult = AdResult_NO_ERROR;
	aQueryMgr->mSendingUsageReport = gsi_false;

	switch(theResult)
	{
	case GHTTPRequestCancelled:	aTranslatedResult = AdResult_CANCELLED; break;
	case GHTTPSuccess:          aTranslatedResult = AdResult_NO_ERROR;  break;
	default:
		aTranslatedResult = AdResult_SOAP_ERROR;  
		break;
	};

	// Save report data to disk when there's an error
	// The data is cleared when the report is constructed so we have
	//   to read the data from the report, not from the unit mgr.
	#if !defined(NOFILE) && !defined(AD_NO_FILE)
	if (aTranslatedResult != AdResult_NO_ERROR)
	{
		FILE* aFile = fopen("_gsiad.dat", "w");
		if (aFile != NULL)
		{
			GSXmlStreamReader aReader = gsXmlCreateStreamReader();
			if (aReader == NULL)
			{
				gsDebugFormat(GSIDebugCat_AD, GSIDebugType_Memory, GSIDebugLevel_WarmError,
					"Out of memory when logging usage data to disk\r\n");
			}
			else
			{
				// Warning: 
				//   Casting away const for interface scemantics
				//   Todo: modify gsXml to support gsXmlParseConstBuffer
				char * nonConstBuffer = (char*)gsXmlWriterGetData(theSoapRequestData); 
				if (gsi_is_true(gsXmlParseBuffer(aReader, nonConstBuffer, gsXmlWriterGetDataLength(theSoapRequestData))))
				{
					// Read the reports back out of the XML stream and save to disk
					gsXmlMoveToStart(aReader);
					while(gsi_is_true(gsXmlMoveToNext(aReader, "IGNAdUsageReport")))
					{
						int adID;
						gsXmlReadChildAsInt(aReader, "adID", &adID);
						if (gsi_is_true(gsXmlMoveToChild(aReader, "usageData")) &&
							gsi_is_true(gsXmlMoveToChild(aReader, "IGNAdUsageData")))
						{
							do 
							{
								int cat = 0;
								int date = 0;
								int counter = 0;
								int timer = 0;

								if (gsi_is_true(gsXmlReadChildAsInt(aReader, "category", &cat)) && 
									gsi_is_true(gsXmlReadChildAsInt(aReader, "date", &date)) && 
									gsi_is_true(gsXmlReadChildAsInt(aReader, "counter", &counter)) && 
									gsi_is_true(gsXmlReadChildAsInt(aReader, "timer", &timer))
									)
								{
									fprintf(aFile, "%d,%d,%d,%d,%d\n", adID, (gsi_time)date, 
										cat, counter, timer);
								}
							} while(gsi_is_true(gsXmlMoveToSibling(aReader, "IGNAdUsageData")));
							gsXmlMoveToParent(aReader); // move out of the usageData struct
						}
					}
				}
			}
			fclose(aFile);
			aTranslatedResult = AdResult_DATA_SAVED_TO_DISK;
		}
		else
		{
			gsDebugFormat(GSIDebugCat_AD, GSIDebugType_File, GSIDebugLevel_WarmError,
				"Failed to open offline usage file, %s\r\n", "_gsiad.dat");
		}
	}
	#else  // NOFILE || AD_NO_FILE
		gsDebugFormat(GSIDebugCat_AD, GSIDebugType_Misc, GSIDebugLevel_WarmError,
			"Discarding data from failed usage report due to NOFILE define\r\n");

		GSI_UNUSED(theSoapRequestData);
	#endif

	// Trigger the developer callback
	(aQueryMgr->mSendUnitUsageCallback)(aQueryMgr->mInterface, aTranslatedResult, ((AdiInterface*)aQueryMgr->mInterface)->mUserData);

	GSI_UNUSED(theSoapResponseData);
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiQueryMgrSendUsageReport(AdiQueryMgr* theQueryMgr, 
											AdiUnitMgr* theUnitMgr, 
											AdSendUnitUsageDataCallback theCallback, 
											gsi_time theTimeoutMs)
{
	GSXmlStreamWriter aSoapRequest;
	AdiUnit * aUnit = NULL;
	gsi_i32 aUnitItr = 0;
	gsi_time today = (gsi_time)time(NULL);
	gsi_bool reportedData = gsi_false;

	// Check parameters
	GS_ASSERT(theQueryMgr != NULL);
	GS_ASSERT(theUnitMgr != NULL);
	if (theQueryMgr == NULL || theUnitMgr == NULL)
		return AdResult_INVALID_PARAMETERS;

	// Is there a query in progress?
	if (theQueryMgr->mSendingUsageReport)
		return AdResult_QUERY_PENDING;

	// allocate the soap request
	aSoapRequest = gsXmlCreateStreamWriter(GSI_AD_SERVICE_NAMESPACES, GSI_AD_SERVICE_NAMESPACE_COUNT);
	if (aSoapRequest == NULL)
		return AdResult_OUT_OF_MEMORY;

	gsXmlWriteOpenTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, GSI_AD_REPORTUSAGE);
	gsXmlWriteOpenTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "usageReports");
	aUnit = adiUnitMgrIterBegin(theUnitMgr, &aUnitItr);
	while(aUnit != NULL)
	{
		int cat=0;
		gsi_bool adReportOpened = gsi_false;

		for (cat = 0; cat < UC_COUNT; cat++)
		{
			if (aUnit->mUsageData[cat].mNumUses > 0 ||
				aUnit->mUsageData[cat].mSecondsUsed > 0)
			{
				// Write an IGNAdUsageReport (one per AD for online data)
				if (gsi_is_false(adReportOpened))
				{
					gsXmlWriteOpenTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "IGNAdUsageReport");
					gsXmlWriteIntElement(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "adID", aUnit->mPublicInfo.mUnitID);
					gsXmlWriteOpenTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "usageData");
					adReportOpened = gsi_true;
				}
				gsXmlWriteOpenTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "IGNAdUsageData");
				gsXmlWriteIntElement(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "category", (unsigned int)cat);
				gsXmlWriteIntElement(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "date", today);
				gsXmlWriteIntElement(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "counter", (unsigned int)aUnit->mUsageData[cat].mNumUses);
				gsXmlWriteIntElement(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "timer", (unsigned int)aUnit->mUsageData[cat].mSecondsUsed);
				gsXmlWriteCloseTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "IGNAdUsageData");

				// clear the data
				aUnit->mUsageData[cat].mNumUses = 0;
				aUnit->mUsageData[cat].mSecondsUsed = 0;
			}
		}
		// close the report if it was opened
		if (gsi_is_true(adReportOpened))
		{
			gsXmlWriteCloseTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "usageData");
			gsXmlWriteCloseTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "IGNAdUsageReport");
			reportedData = gsi_true; // remember that we have something to report
		}
		aUnit = adiUnitMgrIterNext(theUnitMgr, &aUnitItr);
	}

	// Add offline file data (if any)
	#if !defined(NOFILE) && !defined(AD_NO_FILE)
	{
		FILE* aDataFile = NULL;
		char buf[255] = {0};

		aDataFile = _tfopen(theQueryMgr->mOfflineFileName, _T("r+"));
		if (aDataFile != NULL)
		{
			// return to the start of the file
			fseek(aDataFile, 0, SEEK_SET);

			// read in each report line
			while (NULL != fgets(buf, 255, aDataFile))
			{
				int id   = 0;
				int cat  = 0; 
				int uses = 0;
				int time = 0;
				gsi_time date = 0;
				
				int result = sscanf(buf, "%d,%d,%d,%d,%d", &id, &date, &cat, &uses, &time);
				if (result == 5)
				{
					gsXmlWriteOpenTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "IGNAdUsageReport");
						gsXmlWriteIntElement(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "adID", id);
						gsXmlWriteOpenTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "IGNAdUsageData");
							gsXmlWriteIntElement(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "category", cat);
							gsXmlWriteIntElement(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "date", date);
							gsXmlWriteIntElement(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "counter", uses);
							gsXmlWriteIntElement(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "timer", time);
						gsXmlWriteCloseTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "IGNAdUsageData");
					gsXmlWriteCloseTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "IGNAdUsageReport");
					reportedData = gsi_true;
				}
				else
				{
					// file is corrupt -- stop recording
					break;
				}
			}

			// close the file
			fclose(aDataFile);

			// clear the file (by opening it in write mode)
			aDataFile = _tfopen(theQueryMgr->mOfflineFileName, _T("w"));
			if (aDataFile != NULL)
				fclose(aDataFile);
		}
	}
	#endif

	// don't send a report if there was no data
	if (gsi_is_false(reportedData))
	{
		gsXmlFreeWriter(aSoapRequest);
		return AdResult_NO_DATA;
	}

	gsXmlWriteCloseTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, "usageReports");
	gsXmlWriteCloseTag(aSoapRequest, GSI_AD_SERVICE_NAMESPACE, GSI_AD_REPORTUSAGE);
	gsXmlCloseWriter(aSoapRequest);

	gsiExecuteSoap(theQueryMgr->mServerURL, GSI_AD_SERVICE_REPORTUSAGE_SOAPACTION, 
		aSoapRequest, adiQueryMgrSendUsageReportCallback, theQueryMgr);	

	// Wait for the response(s)
	theQueryMgr->mSendingUsageReport    = gsi_true;
	theQueryMgr->mSendUnitUsageCallback = theCallback;

	GSI_UNUSED(theTimeoutMs);
	
	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
void AD_CALL adiQueryMgrThink(AdiQueryMgr* theQueryMgr)
{
	gsCoreThink(0);

	GSI_UNUSED(theQueryMgr);
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiQueryMgrDestroy(AdiQueryMgr* theQueryMgr)
{
	// Check parameters
	if (theQueryMgr == NULL)
		return AdResult_INVALID_PARAMETERS;

	
	return AdResult_NO_ERROR;
}
