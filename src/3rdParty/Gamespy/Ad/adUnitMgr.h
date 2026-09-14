///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#ifndef __ADUNITMGR_H__
#define __ADUNITMGR_H__


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#include "adi.h"
#include "adUnit.h"

#include "../darray.h"


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#if defined(__cplusplus)
extern "C" {
#endif


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
typedef struct 
{
	char     mName[GSI_AD_MAX_POSITION_NAME_LENGTH];
	AdUnitID mUnitID;
	AdUnitID mDefaultUnitID;
} AdiPosition;


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
// Manages available content
typedef struct
{
	AdiPosition mPositions[GSI_AD_POSITION_COUNT];

	// Storage - Similar to DArray, but allows static memory
	AdiUnit* mArrayData;
	gsi_i32  mArrayCount;
	gsi_i32  mArrayCapacity;

	const gsi_char * mCachePath;

} AdiUnitMgr;


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiUnitMgrInit(AdiUnitMgr* theUnitMgr, gsi_u32 aCapacity, gsi_u32 aGrowBy, const gsi_char * theCachePath);
AdResult AD_CALL adiUnitMgrReset(AdiUnitMgr* theUnitMgr);
void     AD_CALL adiUnitMgrDestroy(AdiUnitMgr* theUnitMgr);

//AdResult AD_CALL adiUnitMgrClear             (AdiUnitMgr* theUnitMgr);
AdResult AD_CALL adiUnitMgrRegisterPosition  (AdiUnitMgr* theUnitMgr, const char* thePositionName, const AdUnitID theUnitId);
AdResult AD_CALL adiUnitMgrRegisterUnit      (AdiUnitMgr* theUnitMgr, const AdUnitInfo* theUnitInfo);
AdResult AD_CALL adiUnitMgrClearDownloadsForCRC(AdiUnitMgr* theUnitMgr, gsi_u32 theCRC);
AdResult AD_CALL adiUnitMgrGetUnitById       (AdiUnitMgr* theUnitMgr, AdUnitID theUnitId, AdiUnit** theUnitOut);
AdResult AD_CALL adiUnitMgrGetUnitByPosition (AdiUnitMgr* theUnitMgr, const char* thePositionName, AdiUnit** theUnitOut);
AdResult AD_CALL adiUnitMgrSetUnitForPosition(AdiUnitMgr* theUnitMgr, const char* thePositionName, AdUnitID theUnitId);
AdResult AD_CALL adiUnitMgrResetUnitInAllPositions(AdiUnitMgr* theUnitMgr, AdUnitID theUnitIdToRemove);
AdResult AD_CALL adiUnitMgrParseUnitUpdate   (AdiUnitMgr* theUnitMgr, GSXmlStreamReader theSoapResponse, AdUnitID theUnitId);

AdiUnit* AD_CALL adiUnitMgrIterBegin(AdiUnitMgr* theUnitMgr, gsi_i32* theIter);
AdiUnit* AD_CALL adiUnitMgrIterNext(AdiUnitMgr* theUnitMgr, gsi_i32* theIter);


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#if defined(__cplusplus)
} // extern "C"
#endif


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#endif // __ADUNITMGR_H__
