#pragma once

//-----------------------------------------------------------------------------

struct SessionStatusEnum
{
	enum Enum
	{
		NotCreated,
		Searching,
		Creating,
		Created,
		CreatedAndBusy,
		Starting,
		Started,
		StartedAndBusy,
		Ending,
		Deleting,
	};
};
typedef SessionStatusEnum::Enum SessionStatus;

//-----------------------------------------------------------------------------

typedef BaseFunctor1<HRESULT> SessionOpCallback;

//-----------------------------------------------------------------------------
// Interface into SessionWrapper's search functions.  Used to expose
// searching functions but keep everything else hidden
class SessionSearcher
{
public:
	// Wrapper for query call to XSessionSearchEx to get required buffer size
	virtual DWORD GetRequiredSearchBufferSize(
		DWORD dwProcedureIndex,
		DWORD dwUserIndex,
		DWORD dwNumResults,
		DWORD dwNumUsers ) = 0;

	// Wrapper for XSessionSearchEx
	// Should call GetRequiredSearchBufferSize first to get buffer size
	virtual HRESULT SearchEx(
		DWORD dwProcedureIndex,
		DWORD dwUserIndex,
		DWORD dwNumResults,
		DWORD dwNumUsers,
		WORD wNumProperties,
		WORD wNumContexts,
		PXUSER_PROPERTY pSearchProperties,
		PXUSER_CONTEXT pSearchContexts,
		DWORD *pcbResultsBuffer,
		PXSESSION_SEARCHRESULT_HEADER pSearchResults,
		SessionOpCallback callback = SessionOpCallback() ) = 0;
};

//-----------------------------------------------------------------------------

class SessionWrapper : public SessionSearcher
{
public:
	SessionWrapper();
	~SessionWrapper();

	// Hacky symptom of us having two session classes.
	HRESULT Create( class Session *newSession );

	// Wrapper for XSessionCreate
	// Used by host and creates session info
	HRESULT Create(
		DWORD dwFlags,
		DWORD dwUserIndex,
		DWORD dwMaxPublicSlots,
		DWORD dwMaxPrivateSlots,
		SessionOpCallback callback = SessionOpCallback() );

	// Wrapper for XSessionCreate
	// Used by client who already knows session info
	HRESULT Create(
		DWORD dwFlags,
		DWORD dwUserIndex,
		DWORD dwMaxPublicSlots,
		DWORD dwMaxPrivateSlots,
		XSESSION_INFO sessionInfo,
		SessionOpCallback callback = SessionOpCallback() );

	// Wrapper for XSessionModify
	HRESULT Modify(
		DWORD dwFlags,
		DWORD dwMaxPublicSlots,
		DWORD dwMaxPrivateSlots,
		SessionOpCallback callback = SessionOpCallback() );

	// Wrapper for XSessionStart
	HRESULT Start(
		SessionOpCallback callback = SessionOpCallback() );

	// Wrapper for XSessionJoinLocal
	HRESULT JoinLocal(
		DWORD dwUserCount,
		const DWORD *pdwUserIndexes,
		const BOOL *pfPrivateSlots,
		SessionOpCallback callback = SessionOpCallback() );

	// Wrapper for XSessionJoinRemote
	HRESULT JoinRemote(
		DWORD dwXuidCount,
		const XUID *pXuids,
		const BOOL *pfPrivateSlots,
		SessionOpCallback callback = SessionOpCallback() );

	// Wrapper for XSessionLeaveLocal
	HRESULT LeaveLocal(
		DWORD dwUserCount,
		const DWORD *pdwUserIndexes,
		SessionOpCallback callback = SessionOpCallback() );

	// Wrapper for XSessionLeaveRemote
	HRESULT LeaveRemote(
		DWORD dwXuidCount,
		const XUID *pXuids,
		SessionOpCallback callback = SessionOpCallback() );

	// Wrapper for XSessionWriteStats
	HRESULT WriteStats(
		XUID xuid,
		DWORD dwNumViews,
		CONST XSESSION_VIEW_PROPERTIES *pViews,
		SessionOpCallback callback = SessionOpCallback() );

	// Wrapper for XSessionEnd
	HRESULT End(
		SessionOpCallback callback = SessionOpCallback() );

	// Wrapper for XSessionDelete
	HRESULT Delete(
		SessionOpCallback callback = SessionOpCallback() );

	// Wrapper for query call to XSessionSearchEx to get required buffer size
	DWORD GetRequiredSearchBufferSize(
		DWORD dwProcedureIndex,
		DWORD dwUserIndex,
		DWORD dwNumResults,
		DWORD dwNumUsers );

	// Wrapper for XSessionSearchEx
	// Should call GetRequiredSearchBufferSize first to get buffer size
	HRESULT SearchEx(
		DWORD dwProcedureIndex,
		DWORD dwUserIndex,
		DWORD dwNumResults,
		DWORD dwNumUsers,
		WORD wNumProperties,
		WORD wNumContexts,
		PXUSER_PROPERTY pSearchProperties,
		PXUSER_CONTEXT pSearchContexts,
		DWORD *pcbResultsBuffer,
		PXSESSION_SEARCHRESULT_HEADER pSearchResults,
		SessionOpCallback callback = SessionOpCallback() );

	// Wrapper for XSessionGetDetails
	XSESSION_LOCAL_DETAILS* GetDetails();

	XUID GetCreatorXuid();
	ULONGLONG GetNonce();

	SessionStatus GetStatus();
	bool IsValid();
	bool IsWaitingOnOverlap();
	const XSESSION_INFO& GetInfo();

private:
	void ClearSessionVariables();
	BaseFunctor GetUpdateFunctor();
	void StartUpdates();
	void __fastcall Update();

	// Debug function for easy display of current status
	const char* GetStatusString();

private:
	// state management
	bool m_gettingUpdates;
	SessionStatus m_status;					// current state
	SessionStatus m_statusBeforeSearching;	// what state to return to when search completes
	SessionOpCallback m_callback;

	// TODO: Does this value belong here?
	ULONGLONG m_offlineNonce;

	// session variables
	HANDLE m_sessionHandle;
	XUID m_userXuid;
	ULONGLONG m_sessionNonce;
	XSESSION_INFO m_info;
	XOVERLAPPED m_overlap;

	// cache of which local users have been joined to the session
	bool m_localJoinedUser[XUSER_MAX_COUNT];

	char m_sessionDetailsBuffer[sizeof(XSESSION_LOCAL_DETAILS) +  PlayerManager.MaxPlayers * sizeof(XSESSION_MEMBER)];
};

//-----------------------------------------------------------------------------
