///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#include "adi.h"
#include "adInterface.h"
#include "adUnit.h"


/* PUBLIC INTERFACE FUNCTIONS - ADINTERFACE.C CONTAINS PRIVATE INTERFACE */


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adInitialize(const AdInitParams* theInitParams, 
							  AdInterfacePtr* theInterfaceOut)
{
	// The internal interface
	AdiInterface* anInterface  = NULL;
	AdResult      anInitResult = AdResult_NO_ERROR;

	// Was the availability check performed?
	extern GSIACResult __GSIACResult;
	if (__GSIACResult != GSIACAvailable)
		return AdResult_SERVICE_NOT_AVAILABLE;

	// Check parameters
	if (theInterfaceOut == NULL)
		return AdResult_INVALID_PARAMETERS;

	// Obtain the internal interface
	anInitResult = adiInterfaceCreate(&anInterface);
	if (anInitResult != AdResult_NO_ERROR)
		return anInitResult;

	// Init the internal interface
	anInitResult = adiInterfaceInit(anInterface, theInitParams);
	if (anInitResult != AdResult_NO_ERROR)
	{
		adiInterfaceDestroy(anInterface);
		return anInitResult;
	}
	
	// Set the out paramter and return
	*theInterfaceOut = anInterface;
	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adRegisterPosition(const AdInterfacePtr theInterface, 
									const char* thePositionName,
									AdUnitID    theDefaultAdID,        
									const gsi_char* theDefaultAdLocalResourceName,
									const char* theDefaultAdExtraInfo)
{
	AdiInterface* anInterface = (AdiInterface*)theInterface;
	AdResult aResult = AdResult_NO_ERROR;

	// Check parameters
	if (anInterface == NULL)
		return AdResult_INVALID_PARAMETERS;
	if (thePositionName == NULL)
		return AdResult_INVALID_PARAMETERS;

	// LocalResourceName and ExtraInfo can only be used with a valid default AdID.
	if (theDefaultAdID == 0)
	{
		if (theDefaultAdLocalResourceName != NULL && theDefaultAdLocalResourceName[0] != '\0')
			return AdResult_INVALID_PARAMETERS;
		if (theDefaultAdExtraInfo != NULL && theDefaultAdExtraInfo[0] != '\0')
			return AdResult_INVALID_PARAMETERS;
	}

	// Register the unit (if the ID is valid)
	if (theDefaultAdID != 0)
	{
		AdUnitInfo aNewUnitInfo;
		aNewUnitInfo.mUnitID            = theDefaultAdID;
		aNewUnitInfo.mLocalResourceName = theDefaultAdLocalResourceName;
		aNewUnitInfo.mExtraInfo         = theDefaultAdExtraInfo;

		aResult = adiUnitMgrRegisterUnit(&anInterface->mUnitMgr, &aNewUnitInfo);
		if (aResult != AdResult_NO_ERROR)
			return aResult;
	}

	// Create the position
	aResult = adiUnitMgrRegisterPosition(&anInterface->mUnitMgr, thePositionName, theDefaultAdID);
	if (aResult != AdResult_NO_ERROR)
		return aResult;

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adBeginTrackUsageTime(const AdInterfacePtr theInterface, 
									   const char *         thePositionName,
									   AdUsageCategory      theCat)
{
	AdResult aResult = AdResult_NO_ERROR;
	AdiUnit* aUnit;

	// Check parameters
	AdiInterface* anInterface = (AdiInterface*)theInterface;
	if (anInterface == NULL)
		return AdResult_INVALID_PARAMETERS;

	// Lookup the unit for this position, then begin tracking
	aResult = adiUnitMgrGetUnitByPosition(&anInterface->mUnitMgr, thePositionName, &aUnit);
	if (aResult == AdResult_NO_ERROR)
		aResult = adiUnitBeginTrackUsageTime(aUnit, theCat);
	
	return aResult;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adEndTrackUsageTime(const AdInterfacePtr theInterface, 
							 const char *         thePositionName,
							 AdUsageCategory      theCat)
{
	AdResult aResult = AdResult_NO_ERROR;
	AdiUnit* aUnit;

	// Check parameters
	AdiInterface* anInterface = (AdiInterface*)theInterface;
	if (anInterface == NULL)
		return AdResult_INVALID_PARAMETERS;

	// Lookup the unit for this position, then end tracking
	aResult = adiUnitMgrGetUnitByPosition(&anInterface->mUnitMgr, thePositionName, &aUnit);
	if (aResult == AdResult_NO_ERROR)
		aResult = adiUnitEndTrackUsageTime(aUnit, theCat);
	
	return aResult;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adIncrementUsageCount(const AdInterfacePtr theInterface, 
							   const char *         thePositionName,
							   AdUsageCategory      theCat)
{
	AdResult aResult = AdResult_NO_ERROR;
	AdiUnit* aUnit;

	// Check parameters
	AdiInterface* anInterface = (AdiInterface*)theInterface;
	if (anInterface == NULL)
		return AdResult_INVALID_PARAMETERS;

	// Lookup the unit for this position, then increment usage
	aResult = adiUnitMgrGetUnitByPosition(&anInterface->mUnitMgr, thePositionName, &aUnit);
	if (aResult == AdResult_NO_ERROR)
		aResult = adiUnitIncrementUsageCount(aUnit, theCat);

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adSendUnitUsageData  (AdInterfacePtr theInterface, 
							   AdSendUnitUsageDataCallback theCallback,
							   gsi_time theTimeoutMs)
{
	AdResult aResult = AdResult_NO_ERROR;
	
	// Check parameters
	AdiInterface* anInterface = (AdiInterface*)theInterface;
	if (anInterface == NULL)
		return AdResult_INVALID_PARAMETERS;

	// Try to report usage
	aResult = adiQueryMgrSendUsageReport(&anInterface->mQueryMgr,
		                                 &anInterface->mUnitMgr,
										 theCallback,
										 theTimeoutMs);
	if (aResult != AdResult_NO_ERROR)
		return aResult;

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adQueryForActiveUnits(AdInterfacePtr  theInterface,
							   gsi_u32		theProfileId,
							   gsi_u32		theSex,
							   gsi_u32		theBirthDay,
							   gsi_u32		theBirthMonth,
							   gsi_u32		theBirthYear,
							   const char*	theCountryCode,
							   AdQueryForActiveUnitsCallback theCallback,
							   gsi_time theTimeoutMs)
{
	AdResult aResult = AdResult_NO_ERROR;

	// Check parameters
	AdiInterface* anInterface = (AdiInterface*)theInterface;
	if (anInterface == NULL)
		return AdResult_INVALID_PARAMETERS;

	// Try to send the query
	aResult = adiQueryMgrSendUpdateQuery(&anInterface->mQueryMgr, 
		                                 &anInterface->mUnitMgr,
										 anInterface->mGameId,
										 theProfileId,
										 theSex,
										 theBirthDay,
										 theBirthMonth,
										 theBirthYear,
										 theCountryCode,
										 theCallback,
										 theTimeoutMs);
	if (aResult != AdResult_NO_ERROR)
		return aResult;

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adCancelQueryForActiveUnits(AdInterfacePtr theInterface)
{
	// TODO: implement this function
	GSI_UNUSED(theInterface);
	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adDownloadNewCreatives(AdInterfacePtr theInterface,
							    gsi_i32        theThrottle,
							    AdDownloadNewCreativesProgressCallback  theProgressCallback,
						        AdDownloadNewCreativesCompletedCallback theCompleteCallback,
							    gsi_time       theTimeoutMs)
{
	AdResult aResult = AdResult_NO_ERROR;

	// Check parameters
	AdiInterface* anInterface = (AdiInterface*)theInterface;
	if (anInterface == NULL)
		return AdResult_INVALID_PARAMETERS;

	aResult = adiTransferMgrDownloadNewCreatives(&anInterface->mTransferMgr, theThrottle, 
		              theProgressCallback, theCompleteCallback, theTimeoutMs);
	if (aResult != AdResult_NO_ERROR)
		return aResult;

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adCancelDownloads(AdInterfacePtr theInterface)
{
	AdResult aResult = AdResult_NO_ERROR;

	// Check parameters
	AdiInterface* anInterface = (AdiInterface*)theInterface;
	if (anInterface == NULL)
		return AdResult_INVALID_PARAMETERS;

	aResult = adiTransferMgrCancelDownloads(&anInterface->mTransferMgr);
	if (aResult != AdResult_NO_ERROR)
		return aResult;

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adThink(AdInterfacePtr theInterface)
{
	// Check parameters
	AdiInterface* anInterface = (AdiInterface*)theInterface;
	if (anInterface == NULL)
		return AdResult_INVALID_PARAMETERS;

	adiQueryMgrThink(&anInterface->mQueryMgr);
	adiTransferMgrThink(&anInterface->mTransferMgr);

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adShutdown(AdInterfacePtr theInterface)
{
	// Check parameters
	AdiInterface* anInterface = (AdiInterface*)theInterface;
	if (anInterface == NULL)
		return AdResult_INVALID_PARAMETERS;

	adiInterfaceDestroy(theInterface);

	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adGetUnitInfoByID(AdInterfacePtr theInterface, const AdUnitID theUnitID, 
					       AdUnitInfo** theInfoOut)
{
	AdiUnit* aUnit = NULL;
	AdResult aResult = AdResult_NO_ERROR;

	// Check parameters
	AdiInterface* anInterface = (AdiInterface*)theInterface;
	if (anInterface == NULL)
		return AdResult_INVALID_PARAMETERS;
	if (theInfoOut == NULL)
		return AdResult_INVALID_PARAMETERS;

	// Find the ad units information and return
	aResult = adiUnitMgrGetUnitById(&anInterface->mUnitMgr, theUnitID, &aUnit);
	if (aResult == AdResult_NO_ERROR)
		*theInfoOut = &aUnit->mPublicInfo;
	
	return aResult;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adGetUnitInfoByPosition(AdInterfacePtr theInterface, const char* thePositionName,
							     AdUnitInfo** theInfoOut)
{
	AdiUnit* aUnit = NULL;
	AdResult aResult = AdResult_NO_ERROR;

	// Check parameters
	AdiInterface* anInterface = (AdiInterface*)theInterface;
	if (anInterface == NULL)
		return AdResult_INVALID_PARAMETERS;
	if (theInfoOut == NULL)
		return AdResult_INVALID_PARAMETERS;

	// Find the ad units information and return
	aResult = adiUnitMgrGetUnitByPosition(&anInterface->mUnitMgr, thePositionName, &aUnit);
	if (aResult == AdResult_NO_ERROR)
		*theInfoOut = &aUnit->mPublicInfo;
	
	return aResult;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adReset(AdInterfacePtr theInterface)
{
	// Check parameters
	AdiInterface* anInterface = (AdiInterface*)theInterface;
	if (anInterface == NULL)
		return AdResult_INVALID_PARAMETERS;

	// Reset the managers
	adiTransferMgrReset(&anInterface->mTransferMgr);
	adiQueryMgrReset(&anInterface->mQueryMgr);
	adiUnitMgrReset(&anInterface->mUnitMgr);

	return AdResult_NO_ERROR;
}

