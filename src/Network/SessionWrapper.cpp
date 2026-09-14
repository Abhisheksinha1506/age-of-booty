#include "stdafx.h"
#include "Network\SessionWrapper.h"
#include "Util\Timing.h"
#include "Util\DebugChannel.h"
#include "Network\Session.h"

//-----------------------------------------------------------------------------

SessionWrapper::SessionWrapper()
{
	m_gettingUpdates = false;
	m_status = SessionStatus::NotCreated;
	m_statusBeforeSearching = SessionStatus::NotCreated;

	XNetRandom((BYTE*)&m_offlineNonce, sizeof(m_offlineNonce));

	ClearSessionVariables();
}

SessionWrapper::~SessionWrapper()
{
//	ASSERT_MESSAGE( IsWaitingOnOverlap() == false, "We shouldn't be trying to delete a session while it has an overlap operation in progress" );
}

//-----------------------------------------------------------------------------

// Hacky symptom of us having two session classes.
HRESULT SessionWrapper::Create( class Session *newSession )
{
	HRESULT return_value = ERROR_FUNCTION_FAILED;

	if( GetStatus() == SessionStatus::NotCreated )
	{
		m_sessionHandle = newSession->GetSessionHandle();
		m_userXuid = newSession->GetSessionCreator();
		m_sessionNonce = newSession->GetSessionNonce();
		m_info = *newSession->GetSessionInfo();

		// Assume the session passed in has already been created
		m_status = SessionStatus::Created;

		return_value = ERROR_SUCCESS;
	}

	return return_value;
}

//-----------------------------------------------------------------------------

HRESULT SessionWrapper::Create(DWORD dwFlags,
							   DWORD dwUserIndex,
							   DWORD dwMaxPublicSlots,
							   DWORD dwMaxPrivateSlots,
							   SessionOpCallback callback )
{
	XSESSION_INFO null_info;
	ZeroMemory( &null_info, sizeof(null_info) );

	return Create( dwFlags, dwUserIndex, dwMaxPublicSlots, dwMaxPrivateSlots, null_info, callback );
}

HRESULT SessionWrapper::Create(DWORD dwFlags,
							   DWORD dwUserIndex,
							   DWORD dwMaxPublicSlots,
							   DWORD dwMaxPrivateSlots,
							   XSESSION_INFO sessionInfo,
							   SessionOpCallback callback )
{
	//Debug::Print( "%0.2fs - SessionWrapper::Create - %s", Global.GetTime(), GetStatusString() );
	HRESULT return_value = ERROR_FUNCTION_FAILED;

	if( GetStatus() == SessionStatus::NotCreated )
	{
		if( dwUserIndex < XUSER_MAX_COUNT )
		{
			XUserGetXUID( dwUserIndex, &m_userXuid );

			ASSERT( XHasOverlappedIoCompleted(&m_overlap) );
			ZeroMemory( &m_overlap, sizeof(m_overlap) );

			m_info = sessionInfo;

			return_value = XSessionCreate(
				dwFlags,
				dwUserIndex,
				dwMaxPublicSlots,
				dwMaxPrivateSlots,
				&m_sessionNonce,
				&m_info,
				&m_overlap,
				&m_sessionHandle );

			ASSERT( return_value != ERROR_SUCCESS );
			if( return_value == ERROR_IO_PENDING )
			{
				m_status = SessionStatus::Creating;
				m_callback = callback;
				StartUpdates();
			}
		}
		else
		{
			WARNING( "Bad user index passed in to session create (%d)", dwUserIndex );
		}
	}
	else
	{
		WARNING( "Session create is only valid in 'NotCreated' state" );
	}

	// Process callback immediately if we don't have to wait on an overlap
	if( (return_value != ERROR_IO_PENDING) && callback.IsValid() )
	{
		callback.Call( return_value );
	}

	return return_value;
}

//-----------------------------------------------------------------------------

HRESULT SessionWrapper::Modify(DWORD dwFlags,
							   DWORD dwMaxPublicSlots,
							   DWORD dwMaxPrivateSlots,
							   SessionOpCallback callback )
{
//	Debug::Print( "%0.2fs - SessionWrapper::Modify - %s", Global.GetTime(), GetStatusString() );
	HRESULT return_value = ERROR_FUNCTION_FAILED;

	if( GetStatus() == SessionStatus::Created )
	{
		ASSERT( XHasOverlappedIoCompleted(&m_overlap) );
		ZeroMemory( &m_overlap, sizeof(m_overlap) );

		return_value = XSessionModify(
			m_sessionHandle,
			dwFlags,
			dwMaxPublicSlots,
			dwMaxPrivateSlots,
			&m_overlap );

		ASSERT( return_value != ERROR_SUCCESS );
		if( return_value == ERROR_IO_PENDING )
		{
			m_status = SessionStatus::CreatedAndBusy;
			m_callback = callback;
			StartUpdates();
		}
	}
	else
	{
		WARNING( "Session modify is only valid in 'Created' state" );
	}

	// Process callback immediately if we don't have to wait on an overlap
	if( (return_value != ERROR_IO_PENDING) && callback.IsValid() )
	{
		callback.Call( return_value );
	}

	return return_value;
}

//-----------------------------------------------------------------------------

HRESULT SessionWrapper::Start( SessionOpCallback callback )
{
//	Debug::Print( "%0.2fs - SessionWrapper::Start - %s", Global.GetTime(), GetStatusString() );
	HRESULT return_value = ERROR_FUNCTION_FAILED;

	if( GetStatus() == SessionStatus::Created )
	{
		ASSERT( XHasOverlappedIoCompleted(&m_overlap) );
		ZeroMemory( &m_overlap, sizeof(m_overlap) );

		return_value = XSessionStart(
			m_sessionHandle,
			0,					// unused argument (always set to zero)
			&m_overlap );

		ASSERT( return_value != ERROR_SUCCESS );
		if( return_value == ERROR_IO_PENDING )
		{
			m_status = SessionStatus::Starting;
			m_callback = callback;
			StartUpdates();
		}
	}
	else
	{
		WARNING( "Session start is only valid in 'Created' state" );
	}

	// Process callback immediately if we don't have to wait on an overlap
	if( (return_value != ERROR_IO_PENDING) && callback.IsValid() )
	{
		callback.Call( return_value );
	}

	return return_value;
}

//-----------------------------------------------------------------------------

HRESULT SessionWrapper::JoinLocal(DWORD dwUserCount,
								  const DWORD *pdwUserIndexes,
								  const BOOL *pfPrivateSlots,
								  SessionOpCallback callback )
{
//	Debug::Print( "%0.2fs - SessionWrapper::JoinLocal - %s\n", Global.GetTime(), GetStatusString() );
	HRESULT return_value = ERROR_FUNCTION_FAILED;

	SessionStatus status = GetStatus();
	if( (status == SessionStatus::Created) || (status == SessionStatus::Started) )
	{
		ASSERT( XHasOverlappedIoCompleted(&m_overlap) );
		ZeroMemory( &m_overlap, sizeof(m_overlap) );

#define USE_HACK_TO_REMOVE_LOCAL_PLAYERS_FROM_SESSION_BEFORE_ADDING
#ifdef USE_HACK_TO_REMOVE_LOCAL_PLAYERS_FROM_SESSION_BEFORE_ADDING
		DWORD count = 0;
		DWORD users[4];
		for( int i = 0; i < countof(m_localJoinedUser); i++ )
		{
			if( m_localJoinedUser[i] )
			{
				users[count++] = i;
			}
		}
		if( count > 0 )
		{
			// Remove all old local players from the session
			XSessionLeaveLocal( m_sessionHandle, count, users, NULL );
		}

		// Add new users to cache
		for( DWORD i = 0; i < dwUserCount; i++ )
		{
			if( pdwUserIndexes[i] < countof(m_localJoinedUser) )
			{
				m_localJoinedUser[ pdwUserIndexes[i] ] = true;
			}
		}

		count = 0;
		for( DWORD i = 0; i < countof(m_localJoinedUser); i++ )
		{
			if( m_localJoinedUser[i] )
			{
				users[count++] = i;
			}
		}

		BOOL priv[4] = { FALSE };
		return_value = XSessionJoinLocal(
			m_sessionHandle,
			count,
			users,
			priv,
			NULL );
#else
		// pcarter - Does this need to use overlap?  If so, we need to keep a
		//           copy of parameters around while overlap is in progress.
		return_value = XSessionJoinLocal(
			m_sessionHandle,
			dwUserCount,
			pdwUserIndexes,
			pfPrivateSlots,
			NULL );
#endif
	}
	else
	{
		WARNING( "Session join local is only valid in 'Created' or 'Started' states" );
	}

	// Process callback immediately if we don't have to wait on an overlap
	if( (return_value != ERROR_IO_PENDING) && callback.IsValid() )
	{
		callback.Call( return_value );
	}

	return return_value;
}

//-----------------------------------------------------------------------------

HRESULT SessionWrapper::JoinRemote(DWORD dwXuidCount,
								   const XUID *pXuids,
								   const BOOL *pfPrivateSlots,
								   SessionOpCallback callback )
{
//	Debug::Print( "%0.2fs - SessionWrapper::JoinRemote - %s", Global.GetTime(), GetStatusString() );
	HRESULT return_value = ERROR_FUNCTION_FAILED;

	SessionStatus status = GetStatus();
	if( (status == SessionStatus::Created) || (status == SessionStatus::Started) )
	{
		ASSERT( XHasOverlappedIoCompleted(&m_overlap) );
		ZeroMemory( &m_overlap, sizeof(m_overlap) );

		// pcarter - Does this need to use overlap?  If so, we need to keep a
		//           copy of parameters around while overlap is in progress.
		return_value = XSessionJoinRemote(
			m_sessionHandle,
			dwXuidCount,
			pXuids,
			pfPrivateSlots,
			NULL );
	}
	else
	{
		WARNING( "Session join remote is only valid in 'Created' or 'Started' states" );
	}

	// Process callback immediately if we don't have to wait on an overlap
	if( (return_value != ERROR_IO_PENDING) && callback.IsValid() )
	{
		callback.Call( return_value );
	}

	return return_value;
}

//-----------------------------------------------------------------------------

HRESULT SessionWrapper::LeaveLocal(DWORD dwUserCount,
								   const DWORD *pdwUserIndexes,
								   SessionOpCallback callback )
{
//	Debug::Print( "%0.2fs - SessionWrapper::LeaveLocal - %s", Global.GetTime(), GetStatusString() );
	HRESULT return_value = ERROR_FUNCTION_FAILED;

	SessionStatus status = GetStatus();
	if( (status == SessionStatus::Created) || (status == SessionStatus::Started) )
	{
		ASSERT( XHasOverlappedIoCompleted(&m_overlap) );
		ZeroMemory( &m_overlap, sizeof(m_overlap) );

		// pcarter - Does this need to use overlap?  If so, we need to keep a
		//           copy of parameters around while overlap is in progress.
		return_value = XSessionLeaveLocal(
			m_sessionHandle,
			dwUserCount,
			pdwUserIndexes,
			NULL );

#ifdef USE_HACK_TO_REMOVE_LOCAL_PLAYERS_FROM_SESSION_BEFORE_ADDING
		// TODO: Figure out better way to avoid crash when controller 2 signs
		//       in as a guest after controller 3 signs in as a guest
		if( return_value == ERROR_SUCCESS )
		{
			for( DWORD i = 0; i < dwUserCount; i++ )
			{
				if( pdwUserIndexes[i] < countof(m_localJoinedUser) )
				{
					m_localJoinedUser[ pdwUserIndexes[i] ] = false;
				}
			}
		}
#endif
	}
	else
	{
		WARNING( "Session leave local is only valid in 'Created' or 'Started' states" );
	}

	// Process callback immediately if we don't have to wait on an overlap
	if( (return_value != ERROR_IO_PENDING) && callback.IsValid() )
	{
		callback.Call( return_value );
	}

	return return_value;
}

//-----------------------------------------------------------------------------

HRESULT SessionWrapper::LeaveRemote(DWORD dwXuidCount,
									const XUID *pXuids,
									SessionOpCallback callback )
{
//	Debug::Print( "%0.2fs - SessionWrapper::LeaveRemote - %s", Global.GetTime(), GetStatusString() );
	HRESULT return_value = ERROR_FUNCTION_FAILED;

	SessionStatus status = GetStatus();
	if( (status == SessionStatus::Created) || (status == SessionStatus::Started) )
	{
		ASSERT( XHasOverlappedIoCompleted(&m_overlap) );
		ZeroMemory( &m_overlap, sizeof(m_overlap) );

		// pcarter - Does this need to use overlap?  If so, we need to keep a
		//           copy of parameters around while overlap is in progress.
		return_value = XSessionLeaveRemote(
			m_sessionHandle,
			dwXuidCount,
			pXuids,
			NULL );
	}
	else
	{
		WARNING( "Session leave remote is only valid in 'Created' or 'Started' states" );
	}

	// Process callback immediately if we don't have to wait on an overlap
	if( (return_value != ERROR_IO_PENDING) && callback.IsValid() )
	{
		callback.Call( return_value );
	}

	return return_value;
}

//-----------------------------------------------------------------------------

HRESULT SessionWrapper::WriteStats(XUID xuid,
								   DWORD dwNumViews,
								   CONST XSESSION_VIEW_PROPERTIES *pViews,
								   SessionOpCallback callback )
{
//	Debug::Print( "%0.2fs - SessionWrapper::WriteStats - %s", Global.GetTime(), GetStatusString() );
	HRESULT return_value = ERROR_FUNCTION_FAILED;

	if( GetStatus() == SessionStatus::Started )
	{
		ASSERT( XHasOverlappedIoCompleted(&m_overlap) );
		ZeroMemory( &m_overlap, sizeof(m_overlap) );

		// pcarter - Does this need to use overlap?  If so, we need to keep a
		//           copy of pViews around while the overlap is in progress.
		return_value = XSessionWriteStats(
			m_sessionHandle,
			xuid,
			dwNumViews,
			pViews,
			NULL );
	}
	else
	{
		WARNING( "Session write stats is only valid in 'Started' state" );
	}

	// Process callback immediately if we don't have to wait on an overlap
	if( (return_value != ERROR_IO_PENDING) && callback.IsValid() )
	{
		callback.Call( return_value );
	}

	return return_value;
}

//-----------------------------------------------------------------------------

HRESULT SessionWrapper::End( SessionOpCallback callback )
{
//	Debug::Print( "%0.2fs - SessionWrapper::End - %s", Global.GetTime(), GetStatusString() );
	HRESULT return_value = ERROR_FUNCTION_FAILED;

	if( GetStatus() == SessionStatus::Started )
	{
		ASSERT( XHasOverlappedIoCompleted(&m_overlap) );
		ZeroMemory( &m_overlap, sizeof(m_overlap) );

		return_value = XSessionEnd(
			m_sessionHandle,
			&m_overlap );

		ASSERT( return_value != ERROR_SUCCESS );
		if( return_value == ERROR_IO_PENDING )
		{
			m_status = SessionStatus::Ending;
			m_callback = callback;
			StartUpdates();
		}
	}
	else
	{
		WARNING( "Session end is only valid in 'Started' state" );
	}

	// Process callback immediately if we don't have to wait on an overlap
	if( (return_value != ERROR_IO_PENDING) && callback.IsValid() )
	{
		callback.Call( return_value );
	}

	return return_value;
}

//-----------------------------------------------------------------------------

HRESULT SessionWrapper::Delete( SessionOpCallback callback )
{
//	Debug::Print( "%0.2fs - SessionWrapper::Delete - %s", Global.GetTime(), GetStatusString() );
	HRESULT return_value = ERROR_FUNCTION_FAILED;

	SessionStatus status = GetStatus();
	if( (status == SessionStatus::Created) || (status == SessionStatus::Started) )
	{
		ASSERT( XHasOverlappedIoCompleted(&m_overlap) );
		ZeroMemory( &m_overlap, sizeof(m_overlap) );

		return_value = XSessionDelete(
			m_sessionHandle,
			&m_overlap );

		ASSERT( return_value != ERROR_SUCCESS );
		if( return_value == ERROR_IO_PENDING )
		{
			m_status = SessionStatus::Deleting;
			m_callback = callback;
			StartUpdates();
		}
	}
	else
	{
		WARNING( "Session delete called while the session was in an invalid state" );
	}

	// Process callback immediately if we don't have to wait on an overlap
	if( (return_value != ERROR_IO_PENDING) && callback.IsValid() )
	{
		callback.Call( return_value );
	}

	return return_value;
}

//-----------------------------------------------------------------------------

// Wrapper for query call to XSessionSearchEx to get required buffer size
DWORD SessionWrapper::GetRequiredSearchBufferSize(DWORD dwProcedureIndex,
												  DWORD dwUserIndex,
												  DWORD dwNumResults,
												  DWORD dwNumUsers )
{
    // Figure out the size of the max search results
    DWORD cbResults = 0;
    HRESULT hr;

    // Pass in 0 for cbResults to have the buffer size 
    //  calculated for us by XTL
    hr = XSessionSearchEx(
        dwProcedureIndex,		// Procedure index
        dwUserIndex,			// User index of session owner
        dwNumResults,			// Maximum results
		dwNumUsers,				// How many open slots do we need
        0,						// Number of properties   (ignored)
        0,						// Number of contexts     (ignored)
        NULL,					// Properties             (ignored)
        NULL,					// Contexts               (ignored)
        &cbResults,				// Size of result buffer
        NULL,					// Pointer to results     (ignored)
        NULL					// This call is always synchronous
        );

    if(( hr != ERROR_INSUFFICIENT_BUFFER ) || ( cbResults == 0 ))
    {
        ERROR( "XOnlineMatchSearch failed to get results buffer size with error %d\n", hr );
    }

	return cbResults;
}

//-----------------------------------------------------------------------------

HRESULT SessionWrapper::SearchEx(DWORD dwProcedureIndex,
								 DWORD dwUserIndex,
								 DWORD dwNumResults,
								 DWORD dwNumUsers,
								 WORD wNumProperties,
								 WORD wNumContexts,
								 PXUSER_PROPERTY pSearchProperties,
								 PXUSER_CONTEXT pSearchContexts,
								 DWORD *pcbResultsBuffer,
								 PXSESSION_SEARCHRESULT_HEADER pSearchResults,
								 SessionOpCallback callback )
{
//	Debug::Print( "%0.2fs - SessionWrapper::SearchEx - %s", Global.GetTime(), GetStatusString() );
	HRESULT return_value = ERROR_FUNCTION_FAILED;

	if( IsWaitingOnOverlap() == false )
	{
		ASSERT( XHasOverlappedIoCompleted(&m_overlap) );
		ZeroMemory( &m_overlap, sizeof(m_overlap) );

		return_value = XSessionSearchEx(
			dwProcedureIndex,
			dwUserIndex,
			dwNumResults,
			dwNumUsers,
			wNumProperties,
			wNumContexts,
			pSearchProperties,
			pSearchContexts,
			pcbResultsBuffer,
			pSearchResults,
			&m_overlap );

		ASSERT( return_value != ERROR_SUCCESS );
		if( return_value == ERROR_IO_PENDING )
		{
			m_statusBeforeSearching = m_status;
			m_status = SessionStatus::Searching;
			m_callback = callback;
			StartUpdates();
		}
	}
	else
	{
		WARNING( "Session search can only be done if no other overlap is in progress" );
	}

	// Process callback immediately if we don't have to wait on an overlap
	if( (return_value != ERROR_IO_PENDING) && callback.IsValid() )
	{
		callback.Call( return_value );
	}

	return return_value;
}

//-----------------------------------------------------------------------------

XSESSION_LOCAL_DETAILS* SessionWrapper::GetDetails()
{
	XSESSION_LOCAL_DETAILS *details = NULL;

	SessionStatus status = GetStatus();
	if( (status == SessionStatus::Created) || (status == SessionStatus::Started) )
	{
		ASSERT( XHasOverlappedIoCompleted(&m_overlap) );
		DWORD size = sizeof(m_sessionDetailsBuffer);
		details = (XSESSION_LOCAL_DETAILS*)m_sessionDetailsBuffer;

		// pcarter - Does this session call need to use overlap?
		// NOTE: if all we want are the local session details (and no member data) this returns immediately
		HRESULT hr = XSessionGetDetails( m_sessionHandle, &size, details, NULL );

		if( hr != ERROR_SUCCESS )
		{
			details = NULL;
		}
	}

	return details;
}

//-----------------------------------------------------------------------------

SessionStatus SessionWrapper::GetStatus()
{
	return m_status;
}

//-----------------------------------------------------------------------------

bool SessionWrapper::IsValid()
{
	SessionStatus status = GetStatus();
	return (status != SessionStatus::NotCreated) && (status != SessionStatus::Deleting);
}

//-----------------------------------------------------------------------------

bool SessionWrapper::IsWaitingOnOverlap()
{
	// If we're getting timer updates, that implies that we're waiting on an
	// overlapped operation to finish
	return m_gettingUpdates;
}

//-----------------------------------------------------------------------------

const XSESSION_INFO& SessionWrapper::GetInfo()
{
	return m_info;
}

//-----------------------------------------------------------------------------

XUID SessionWrapper::GetCreatorXuid()
{
	return m_userXuid;
}

//-----------------------------------------------------------------------------

ULONGLONG SessionWrapper::GetNonce()
{
	if( GetStatus() == SessionStatus::NotCreated )
	{
		ASSERT_MESSAGE( m_sessionNonce == 0, "If we're using the offline nonce, the session nonce shouldn't be valid" );
		return m_offlineNonce;
	}
	else
	{
		ASSERT_MESSAGE( m_sessionNonce != 0, "If we're using the session nonce, make sure it has a value set" );
		return m_sessionNonce;
	}
}

//=============================================================================
// private functions
//=============================================================================

void SessionWrapper::ClearSessionVariables()
{
	ASSERT( m_status == SessionStatus::NotCreated );
	ASSERT( XHasOverlappedIoCompleted(&m_overlap) );

	m_sessionHandle = INVALID_HANDLE_VALUE;
	m_userXuid = INVALID_XUID;
	m_sessionNonce = 0;
	ZeroMemory( &m_info, sizeof(m_info) );
	ZeroMemory( &m_overlap, sizeof(m_overlap) );

	for( int i = 0; i < countof(m_localJoinedUser); i++ )
	{
		m_localJoinedUser[i] = false;
	}
}

//-----------------------------------------------------------------------------

BaseFunctor SessionWrapper::GetUpdateFunctor()
{
	return Functor<SessionWrapper>(this, &SessionWrapper::Update );
}

//-----------------------------------------------------------------------------

void SessionWrapper::StartUpdates()
{
	ASSERT_MESSAGE( m_gettingUpdates == false, "Possible out of order session calls?" );
	if( m_gettingUpdates == false )
	{
		Timing.PerFrame.Request( GetUpdateFunctor() );
		m_gettingUpdates = true;
	}
}

//-----------------------------------------------------------------------------

void SessionWrapper::Update()
{
	if( XHasOverlappedIoCompleted( &m_overlap ) )
	{
//		Debug::Print( "%0.2fs - SessionWrapper - Overlap Completed - %s", Global.GetTime(), GetStatusString() );

		// Cancel our update timer now that our overlap is complete
		Timing.PerFrame.Cancel( GetUpdateFunctor() );
		m_gettingUpdates = false;

		// Advance status to next state
		switch( GetStatus() )
		{
			case SessionStatus::Creating:
			case SessionStatus::CreatedAndBusy:
				m_status = SessionStatus::Created;
				break;

			case SessionStatus::Starting:
			case SessionStatus::StartedAndBusy:
				m_status = SessionStatus::Started;
				break;

			case SessionStatus::Ending:
				m_status = SessionStatus::Created;
				break;

			case SessionStatus::Deleting:
				m_status = SessionStatus::NotCreated;
				//CloseHandle(m_sessionHandle);
				m_sessionHandle = INVALID_HANDLE_VALUE;
				ClearSessionVariables();
				break;

			case SessionStatus::Searching:
				m_status = m_statusBeforeSearching;
				break;

			case SessionStatus::NotCreated:
			case SessionStatus::Created:
			case SessionStatus::Started:
				ERROR( "Shouldn't be updating a session wrapper in this state" );
				break;
		}

		// Call our callback function
		if( m_callback.IsValid() )
		{
			DWORD result = 0;
			HRESULT hr = ERROR_SUCCESS;//XGetOverlappedResult( &m_overlap, &result, false );
			if( (hr == ERROR_SUCCESS) && (result != ERROR_SUCCESS) )
			{
				// If result is bad, assume the overlap operation failed
				ERROR( "Does this happen?" );
				hr = ERROR_FUNCTION_FAILED;
			}

			// Clear callback member variable before the function call in
			// case the function called wants to set up another callback
			SessionOpCallback callback = m_callback;
			m_callback.Clear();
			callback.Call( hr );
		}
	}
}

//-----------------------------------------------------------------------------

const char* SessionWrapper::GetStatusString()
{
	SessionStatus status = GetStatus();
	switch( status )
	{
	case SessionStatus::NotCreated:		return "NotCreated";
	case SessionStatus::Searching:		return "Searching";
	case SessionStatus::Creating:		return "Creating";
	case SessionStatus::Created:		return "Created";
	case SessionStatus::CreatedAndBusy:	return "CreatedAndBusy";
	case SessionStatus::Starting:		return "Starting";
	case SessionStatus::Started:		return "Started";
	case SessionStatus::StartedAndBusy:	return "StartedAndBusy";
	case SessionStatus::Ending:			return "Ending";
	case SessionStatus::Deleting:		return "Deleting";
	}
	return "<error>";
}

//-----------------------------------------------------------------------------

