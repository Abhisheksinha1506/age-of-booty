///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#include "adUnit.h"


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiUnitBeginTrackUsageTime(AdiUnit* theUnit, AdUsageCategory theCat)
{
	if (theUnit == NULL)
		return AdResult_INVALID_PARAMETERS;
	if (theCat >= UC_COUNT)
		return AdResult_INVALID_PARAMETERS;

	theUnit->mUseRefCount[theCat]++;

	// If this is the first use, mark the start time
	if (theUnit->mUseRefCount[theCat] == 1)
	{
		theUnit->mUseStartTime[theCat] = current_time();
		adiUnitIncrementUsageCount(theUnit, theCat); // ? do this now or when finished tracking
	}
	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiUnitEndTrackUsageTime(AdiUnit* theUnit, AdUsageCategory theCat)
{
	gsi_time aEndTime = 0;
	gsi_i32  aElapsedSec = 0;

	if (theUnit == NULL)
		return AdResult_INVALID_PARAMETERS;
	if (theCat >= UC_COUNT)
		return AdResult_INVALID_PARAMETERS;

	// bail if it's not being used
	if (theUnit->mUseRefCount[theCat] == 0)
		return AdResult_NO_ERROR;

	// Subtract one from the use ref count
	theUnit->mUseRefCount[theCat]--;

	// If use ref count drops to zero, mark as unused
	if (theUnit->mUseRefCount[theCat]==0)
	{
		// calculate use time
		aEndTime = current_time();
		aElapsedSec = (gsi_i32)(aEndTime - theUnit->mUseStartTime[theCat])/1000;

		// minimum tracking time is 1 second
		if (aElapsedSec < 1)
			aElapsedSec = 1;

		// Increment seconds and reset start time
		theUnit->mUsageData[theCat].mSecondsUsed += aElapsedSec;
		theUnit->mUseStartTime[theCat] = 0;
	}
	return AdResult_NO_ERROR;
}


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiUnitIncrementUsageCount(AdiUnit* theUnit, AdUsageCategory theCat)
{
	if (theUnit == NULL)
		return AdResult_INVALID_PARAMETERS;
	if (theCat >= UC_COUNT)
		return AdResult_INVALID_PARAMETERS;

	theUnit->mUsageData[theCat].mNumUses++;
	return AdResult_NO_ERROR;
}
