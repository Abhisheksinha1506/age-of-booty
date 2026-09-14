///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#ifndef __ADTRANSFERMGR_H__
#define __ADTRANSFERMGR_H__


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#include "adi.h"
#include "adUnitMgr.h"


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#if defined(__cplusplus)
extern "C" {
#endif

	
///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
typedef struct
{
	AdUnitID     mUnitID;           // ID of the unit being downloaded
	GHTTPRequest mRequest; 
	gsi_time     mConnectStartTime;
	const gsi_char*  mFileName;

	AdByteCount  mBytesReceived;
	AdByteCount  mBytesTotal;
} AdiTransferInfo;

typedef struct
{
	AdInterfacePtr mInterface;
	gsi_i32  mUseStaticMemory;
	gsi_bool mAllocStreamBuffer;
	gsi_time mConnectTimeoutMs;

	gsi_i32  mTransferCount; // how many are in progress
	AdiTransferInfo mTransfers[GSI_AD_MAX_TRANSFER_COUNT];

	gsi_i32 mThrottle;
	AdDownloadNewCreativesProgressCallback  mDownloadProgressCallback;
	AdDownloadNewCreativesCompletedCallback mDownloadCompletedCallback;
} AdiTransferMgr;


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
AdResult AD_CALL adiTransferMgrInit(AdiTransferMgr* theTransferMgr, AdInterfacePtr mInterface);
void     AD_CALL adiTransferMgrThink(AdiTransferMgr* theTransferMgr);
AdResult AD_CALL adiTransferMgrReset(AdiTransferMgr* theTransferMgr);
void     AD_CALL adiTransferMgrDestroy(AdiTransferMgr* theTransferMgr);

AdResult AD_CALL adiTransferMgrDownloadNewCreatives(AdiTransferMgr* theTransferMgr,
												    gsi_i32 theThrottle,
												    AdDownloadNewCreativesProgressCallback    theProgressCallback,
												    AdDownloadNewCreativesCompletedCallback theCompletedCallback,
												    gsi_time theTimeoutMs);
AdResult AD_CALL adiTransferMgrCancelDownloads(AdiTransferMgr* theTransferMgr);


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#if defined(__cplusplus)
} // extern "C"
#endif


///////////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////
#endif // __ADTRANSFERMGR_H__
