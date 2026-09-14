#include "stdafx.h"
#include "Voice.h"
//#include "XAudio.h"
//#include "Xhv.h"
#include "Player\PlayerManager.h"
#include "Network\NetSession.h"
#include "Network\BasePacket.h"
#include "Network\SignIn.h"
#include "Network\Packets.h"
#include "Modes\PlayMode.h"

VoiceClass Voice;

#define MAX_REMOTE_USERS 7

// TODO: Do we want to wait a bit of time and wait for voice buffers to fill up?
//       What are the tradeoffs here?  Waiting means less packet overhead but more lag?
const float VoiceClass::MAX_VOICE_BUFFER_TIME = 0.500f;	// Wait up to 500ms for more voice data

bool VoiceClass::Enable = true;

//-----------------------------------------------------------------------------

void MuteGrid::SetMuted( PlayerId playerA, PlayerId playerB, bool muted )
{
	ASSERT( playerA.Id >= 0 && playerA.Id <= 7 );
	ASSERT( playerB.Id >= 0 && playerB.Id <= 7 );
	unsigned __int64 new_flags = ((unsigned __int64)(1) << (unsigned __int64)(playerA.Id * 8 + playerB.Id));
	new_flags = new_flags | ((unsigned __int64)(1) << (unsigned __int64)(playerB.Id * 8 + playerA.Id));

	if( muted )
	{
		// Set muted bits to 1
		m_muteFlags = m_muteFlags | new_flags;
	}
	else
	{
		// Set muted bits to 0
		m_muteFlags = m_muteFlags & ~new_flags;
	}
}

bool MuteGrid::IsMuted( PlayerId playerA, PlayerId playerB ) const
{
	ASSERT( playerA.Id >= 0 && playerA.Id <= 7 );
	ASSERT( playerB.Id >= 0 && playerB.Id <= 7 );
	unsigned __int64 flag = ((unsigned __int64)(1) << (unsigned __int64)(playerA.Id * 8 + playerB.Id));
	bool muted = ((m_muteFlags & flag) == flag);
	return muted;
}

void MuteGrid::SetMuteFlags( unsigned __int64 flags )
{
	m_muteFlags = flags;
}

unsigned __int64 MuteGrid::GetMuteFlags() const
{
	return m_muteFlags;
}

//-----------------------------------------------------------------------------


#pragma pack( push, 1 )
struct VoiceHeader
{
    BYTE m_talker_id_number;
    WORD m_size;
};
#pragma pack( pop )


VoiceClass::VoiceClass()
:rgMode(XHV_VOICECHAT_MODE)
{
	m_pXHVEngine = NULL;
	m_hWorkerThread = INVALID_HANDLE_VALUE;

	for( int i = 0; i < XUSER_MAX_COUNT; i++ )
	{
		m_wLocalDataSize[i] = 0;
	}
	m_lastVoiceSendTime = 0;

	m_cachedIsChatRestrictedToTeammates = true;
	m_lastCheckOfIfChatIsRestricted = 0.0f;
	m_CaptureDevice = NULL;
	m_PlaybackDevice = NULL;

	m_Initialized = false;
}


VoiceClass::~VoiceClass()
{
	if ( m_CaptureDevice )
	{
		gvStopDevice( m_CaptureDevice, GV_CAPTURE );
		gvFreeDevice( m_CaptureDevice );
		m_CaptureDevice = NULL;
	}

	if ( m_PlaybackDevice )
	{
		gvStopDevice( m_PlaybackDevice, GV_PLAYBACK );
		gvFreeDevice( m_PlaybackDevice );
		m_PlaybackDevice = NULL;
	}

	gvCleanup();

	// Cancel sign-in change events
	FunctorSignal<VoiceClass> functor = FunctorSignal<VoiceClass>(this, &VoiceClass::OnSignInChanged );
	UserManager.UserChanged.Cancel( functor );

	// Cancel player events
	Functor1<VoiceClass,BaseSignal*> player_func(this, &VoiceClass::OnPlayerEvent);
	PlayerEvents.Cancel( player_func );
}


void VoiceClass::Initialize()
{
	if ( !Enable )
	{
		return;
	}
/*XXX
	// TODO: Initialize XAudio somewhere else if we're going to us it for all our audio
	XAUDIOENGINEINIT init = { 0 };
	init.pEffectTable             = &XAudioDefaultEffectTable;
	init.MaxVoiceChannelCount     = XHV_XAUDIO_OUTPUT_CHANNEL_COUNT;  // Minimum value required by XHV
	init.SubmixStageCount         = XHV_XAUDIO_SUBMIX_STAGE_COUNT;    // Minimum value required by XHV
	init.pMasteringVoiceInit      = NULL;
	init.ThreadUsage              = XAUDIOTHREADUSAGE_THREAD2 | XAUDIOTHREADUSAGE_THREAD3;  // Both threads on core 1 (same as loading thread)

	HRESULT hr = XAudioInitialize( &init );




	// Set up parameters for the voice chat engine
	XHV_INIT_PARAMS xhvParams = {0};
	xhvParams.dwMaxRemoteTalkers            = MAX_REMOTE_USERS;
	xhvParams.dwMaxLocalTalkers             = XUSER_MAX_COUNT;
	xhvParams.localTalkerEnabledModes       = &rgMode;
	xhvParams.remoteTalkerEnabledModes      = &rgMode;
	xhvParams.dwNumLocalTalkerEnabledModes  = 1;
	xhvParams.dwNumRemoteTalkerEnabledModes = 1;

	// Create the engine
	hr = XHVCreateEngine( &xhvParams, &m_hWorkerThread, &m_pXHVEngine );
*/
	// Request events when sign-in changes
	FunctorSignal<VoiceClass> functor = FunctorSignal<VoiceClass>(this, &VoiceClass::OnSignInChanged );
	UserManager.UserChanged.Request( functor );

	// Request events when players join or quit
	FunctorSignal<VoiceClass> player_func(this, &VoiceClass::OnPlayerEvent);
	PlayerEvents.Request( player_func );

	gvStartup( g_hWnd );
	gvSetCodec( GVCodecAverage );
	//gvSetCodec( GVCodecSuperHighQuality );

// TODO: let use choose playback & capture devices

	GVDeviceInfo devices[8];
	int nDevices = gvListDevices( devices, 8, GV_CAPTURE_AND_PLAYBACK );
	for ( int i = 0; i < nDevices; i++ )
	{
		GVDeviceInfo * info = devices + i;

		if ( !m_CaptureDevice && ( ( info->m_deviceType & GV_CAPTURE ) != 0 ) )
		{
			m_CaptureDevice = gvNewDevice( info->m_id, GV_CAPTURE );
		}
		if ( !m_PlaybackDevice && ( ( info->m_deviceType & GV_PLAYBACK ) != 0 ) )
		{
			m_PlaybackDevice = gvNewDevice( info->m_id, GV_PLAYBACK );
		}

	}

	gvGetCodecInfo( &m_CaptureSamplesPerFrame, &m_CaptureFrameSize, &m_CaptureBitsPerSecond );

	int bytesPerFrame = m_CaptureSamplesPerFrame * GV_BYTES_PER_SAMPLE;
	m_CapturePacketLen = bytesPerFrame * 2;
	m_CapturePacket = new GVByte[m_CapturePacketLen];
	m_PlaybackPacketLen = bytesPerFrame * 4;				// safe limit here?
	m_PlaybackPacket = new GVByte[m_PlaybackPacketLen];

	if ( m_CaptureDevice )
	{
		gvStartDevice( m_CaptureDevice, GV_CAPTURE );
		gvSetCaptureThreshold( m_CaptureDevice, 0.15f );
	}
	if ( m_PlaybackDevice )
	{
		gvStartDevice( m_PlaybackDevice, GV_PLAYBACK );
	}
	
	m_Initialized = true;
}

//

void VoiceClass::Update()
{
	if ( !Enable )
	{
		return;
	}

	// TODO: Put initialization in a better place
	if( m_Initialized == NULL )
	{
		Initialize();
	}

	ProcessMuteList();
	GVSource localGVSource;
	XUserGetXUID( 0, &localGVSource );

	gvThink();

	if ( m_CaptureDevice && gvIsDeviceStarted( m_CaptureDevice, GV_CAPTURE ) )
	{
		GVSource localGVSource;
		XUserGetXUID( 0, &localGVSource );

		int captureBytes = gvGetAvailableCaptureBytes( m_CaptureDevice );
		if ( captureBytes > 0 )
		{
			GVBool result;
			do
			{
				int packetLen = m_CapturePacketLen - sizeof(GVFrameStamp);
				memset( m_CapturePacket, 0, m_CapturePacketLen );

				GVFrameStamp frameStamp;
				GVScalar volume;
				result = gvCapturePacket( m_CaptureDevice, m_CapturePacket, &packetLen, &frameStamp, &volume);

				if (result)
				{
				// testing - local echo
					//gvPlayPacket( m_PlaybackDevice, m_CapturePacket, packetLen, localGVSource, frameStamp, GVFalse );

					// handle the captured packet
					if ( Global.GetActiveMode() )
					{
						frameStamp = htons(frameStamp);
						memcpy( m_CapturePacket + packetLen, &frameStamp, sizeof(GVFrameStamp) );
						Router.SendVoiceData( m_CapturePacket, packetLen + sizeof(GVFrameStamp), localGVSource );
					}
				}

			} while(result);
		}
	}

	
	// Make sure we're in a game before dealing with voice packets
	NetSession *session = Network.GetSession();
	if (session->IsServer() || session->IsJoined())
	{
		session->ReceiveVDP();

		// update existence of our voice devices
		for (BYTE controllerIndex= 0; controllerIndex<XUSER_MAX_COUNT; controllerIndex++)
		{
			Player *player= PlayerManager.FindPlayerByControllerIndex(controllerIndex);
			if (player!=NULL)
			{
				const bool hadVoiceDevice= player->HasVoiceDevice();
				const bool hasVoiceDevice= (Voice.GetVoiceStatus(player)!=VoiceStatus::NoHeadset);
				
				player->SetHasVoiceDevice(hasVoiceDevice);
				if (hasVoiceDevice!=hadVoiceDevice)
				{
					// send an update to the server
					Router.NotifyVoiceDeviceChange(player->GetPlayerId(), hasVoiceDevice);
				}
			}
		}
	}
	
	return;
}


VoiceStatus VoiceClass::GetVoiceStatus(
	Player *player)
{
	VoiceStatus status= VoiceStatus::NoHeadset;

// TODO: fix this function

/*
	if (player->IsLocal())
	{
		DWORD user_index= player->GetControllerIndex();
		if (m_pXHVEngine->IsHeadsetPresent(user_index))
		{
			if (m_pXHVEngine->IsLocalTalking(user_index))
			{
				status= VoiceStatus::Talking;
			}
			else
			{
				status= VoiceStatus::Silent;
			}
		}
		else
		{
			status= VoiceStatus::NoHeadset;
		}
	}
	else
	{
		XUID remoteXuid= player->GetXuid();
		bool muted= false;
		
		for (long localUserIndex= 0; localUserIndex<XUSER_MAX_COUNT && !muted; localUserIndex++)
		{
			UserData* user= UserManager.GetUser(localUserIndex);
			
			if (user->IsSignedIn())
			{
				BOOL remoteXuidMuted;
				
				if (XUserMuteListQuery(localUserIndex, remoteXuid, &remoteXuidMuted)==ERROR_SUCCESS)
				{
					muted= (remoteXuidMuted==TRUE);
				}
			}
		}
		
		if (muted)
		{
			status= VoiceStatus::Muted;
		}
		else if (m_pXHVEngine->IsRemoteTalking(remoteXuid))
		{
			// Check if this player muted any of our local players
			bool player_muted_anyone_local = false;
			PlayerList local_players = PlayerManager.GetLocalPlayers();
			FOREACH( PlayerList, local_players, it )
			{
				Player *local = *it;
				if( local->IsHuman() )
				{
					player_muted_anyone_local |= m_globalMuteGrid.IsMuted( player->GetPlayerId(), local->GetPlayerId() );
				}
			}

			if( player_muted_anyone_local )
			{
				// If they did mute one of us, display as silent.
				status= VoiceStatus::Silent;
			}
			else
			{
				// If they haven't muted any of us, show as talking, like normal
				status= VoiceStatus::Talking;
			}
		}
		else
		{
			status= player->HasVoiceDevice() ? VoiceStatus::Silent : VoiceStatus::NoHeadset;
		}
	}
*/
	return status;
}


HRESULT VoiceClass::RegisterLocalTalker( DWORD dwUserIndex )
{
/*
	XUID local_xuid = {0};
	XHV_PROCESSING_MODE local_proc_mode = XHV_VOICECHAT_MODE;

	HRESULT hr = S_OK;
	hr = XUserGetXUID(dwUserIndex, &local_xuid);
	if( hr == S_OK )
	{
		// TODO: should we prevent some people from using voice?
		//if( XOnlineIsUserVoiceAllowed( local_xuid.dwUserFlags ) )
		{
			// Check if user was already added to avoid adding local user more than once
			LocalTalkers::iterator it = m_localTalkers.find(dwUserIndex);
			if( it == m_localTalkers.end() )
			{
			hr = m_pXHVEngine->RegisterLocalTalker( dwUserIndex );
			if ( hr == S_OK )
			{
				m_localTalkers[dwUserIndex] = true;
				hr = m_pXHVEngine->StartLocalProcessingModes( dwUserIndex, &local_proc_mode, 1 );
			}
		}
	}

	return hr;
*/
	return S_OK;
}


HRESULT VoiceClass::RegisterRemoteTalker( XUID xuid )
{
return S_OK;
	XHV_PROCESSING_MODE remote_proc_mode = XHV_VOICECHAT_MODE;

	HRESULT hr = E_FAIL;
	// Check if user was already added to avoid adding remote user more than once
	RemoteTalkers::iterator it = m_remoteTalkers.find(xuid);
/*XXX
	if( it == m_remoteTalkers.end() )
	hr = m_pXHVEngine->RegisterRemoteTalker( xuid, NULL, NULL, NULL );
	if( hr == S_OK )
	{
		m_remoteTalkers[xuid] = true;
		hr = m_pXHVEngine->StartRemoteProcessingModes( xuid, &remote_proc_mode, 1 );
	}
*/
	return hr;
}


HRESULT VoiceClass::UnregisterLocalTalker( DWORD dwUserIndex )
{
	return S_OK;

	HRESULT hr = S_OK;

	LocalTalkers::iterator it = m_localTalkers.find( dwUserIndex );
	if( it != m_localTalkers.end() )
	{
#ifdef _DEBUG
		__asm int 3;
#endif
	/*
		hr = m_pXHVEngine->UnregisterLocalTalker( dwUserIndex );
		ASSERT( hr == S_OK );
	*/
		m_localTalkers.erase( dwUserIndex );
	}

	return hr;
}


HRESULT VoiceClass::UnregisterRemoteTalker( XUID xuid )
{
	return S_OK;
	HRESULT hr = S_OK;

	RemoteTalkers::iterator it = m_remoteTalkers.find( xuid );
	if( it != m_remoteTalkers.end() )
	{
#ifdef _DEBUG
		__asm int 3;
#endif
	/*
		hr = m_pXHVEngine->UnregisterRemoteTalker( xuid );
		ASSERT( hr == S_OK );
	*/
		m_remoteTalkers.erase( xuid );
	}

	return hr;
}


//-----------------------------------------------------------------------------

void VoiceClass::HandleGSVoicePacket( const RawPacket & packet )
{
	if ( m_PlaybackDevice )
	{
	// decode raw packet
		GVSource source;
		DWORD size;

		unsigned offset = 1;	// 1st byte is msg
		packet.ReadBlock( (byte*) &size, sizeof(size), offset );		// packet size
		packet.ReadBlock( (byte*) &source, sizeof(source), offset );

		int voiceDataLen = packet.GetSize() - offset;
		packet.ReadBlock( m_PlaybackPacket, voiceDataLen, offset );

		int len = voiceDataLen;

		GVFrameStamp frameStamp;

		if ( ( len % m_CaptureFrameSize ) == sizeof( GVFrameStamp ) )
		{
		// get out the frameStamp
			len -= sizeof(GVFrameStamp);
			memcpy( &frameStamp, m_PlaybackPacket + len, sizeof(GVFrameStamp) );
			frameStamp = ntohs(frameStamp);

		// queue it
			gvPlayPacket( m_PlaybackDevice, m_PlaybackPacket, len, source, frameStamp, 0);
		}
	}
}

//-----------------------------------------------------------------------------

void VoiceClass::HandleVDPPacket( const VDPPacket& packet )
{
	const BYTE *voice_data = packet.GetVoiceData();

	// Make a list of local teams
	PlayerList local_players = PlayerManager.GetLocalPlayers();
	std::map<TeamId,TeamId> local_teams;
	FOREACH( PlayerList, local_players, it )
	{
		Player *player = *it;
		TeamId team = player->GetTeam();
		local_teams[team] = team;
	}

	GVFrameStamp frameStamp;

	const GVByte * voiceData = packet.GetVoiceData();
	int len = packet.GetVoiceDataSize();
	if ( m_PlaybackDevice )
	{
		if ( ( len % m_CaptureFrameSize ) == sizeof( GVFrameStamp ) )
		{
		// get out the frameStamp
			len -= sizeof(GVFrameStamp);
			memcpy( &frameStamp, voiceData + len, sizeof(GVFrameStamp) );
			frameStamp = ntohs(frameStamp);

		// queue it
			//gvPlayPacket( m_PlaybackDevice, voiceData, len, packet.GetGVSource(), frameStamp, 0);
		}
	}

/*
	DWORD data_size = packet.GetVoiceDataSize();
	DWORD index = 0;
	while( index < data_size )
	{
		VoiceHeader *header = (VoiceHeader*)(voice_data + index);

		// Make sure talker id and voice data are in range
		if( (header->m_talker_id_number < PlayerManager.MaxPlayers) && (index + header->m_size <= data_size) )
		{
			index += sizeof( VoiceHeader );

			PlayerId player_id = PlayerId::FromInt( header->m_talker_id_number );
			Player *talker = PlayerManager.FindPlayer( player_id );
			if( talker != NULL )
			{
				// submit chat data from everyone if we're in the lobby
				bool submit_chat_data = true;
				if( Global.GetActiveMode()->GetClassId() == PlayMode::StaticClassId() )
				{
					// If we're in play mode, only submit chat data to teammates
					submit_chat_data = local_teams.find( talker->GetTeam() ) != local_teams.end();
				}
				// If the talker is on the same team
				if( submit_chat_data )
				{
					XUID remote_talker = talker->GetXuid();
					DWORD voice_size = header->m_size;
					HRESULT hr = m_pXHVEngine->SubmitIncomingChatData( remote_talker, voice_data + index, &voice_size );
					if( (hr != S_OK) || (voice_size == header->m_size) )
					{
						// TODO: Save buffer that didn't submit properly and resubmit later?
						//WARNING( "SubmitIncomingChatData failed... Internal buffer could be full." );
					}
				}

				// If we're the server and this is not a local talker, forward voice to other clients
				if( Network.IsServer() && !talker->IsLocal() )
				{
					// TODO: Coalesce multiple voice streams into fewer packets
					Router.SendVoiceData( (BYTE*)header, header->m_size );
				}
			}
			index += header->m_size;
		}
		else
		{
			// If we encountered an inconsistency in the vdp packet, stop processing
			ERROR( "Malformed VDP data\nTalker id: %d\ndata_size: %d\nindex: %d\nheader->m_size: %d",
				(int)header->m_talker_id_number, data_size, index, (int)header->m_size );
			break;
		}
	}
*/
}

//-----------------------------------------------------------------------------

void VoiceClass::Handle( const class MuteListPacket& packet )
{
	m_globalMuteGrid = packet.GetMuteGrid();
}

//-----------------------------------------------------------------------------

// Returns the list of players who have voice data in the given packet
PlayerList VoiceClass::GetTalkerPlayerList(const RawPacket &packet)
{
	PlayerList talkers;

	GVSource source;
	DWORD size;

	unsigned offset = 1;	// 1st byte is msg
	packet.ReadBlock( (byte*) &size, sizeof(size), offset );		// packet size
	packet.ReadBlock( (byte*) &source, sizeof(source), offset );

// source is XUID.
	PlayerList plist = PlayerManager.GetPlayerList();
	FOREACH( PlayerList, plist, it )
	{
		Player *player = *it;
		if ( player && ( player->GetXuid() == source ) )
		{
			talkers.push_back( player );
			break;
		}
	}

	return talkers;
}


// Returns the list of players who have voice data in the given packet
PlayerList VoiceClass::GetTalkerPlayerList( const VDPPacket &packet )
{
	PlayerList talkers = PlayerManager.GetLocalPlayers();

/*
	const BYTE *voice_data = packet.GetVoiceData();
	int data_size = packet.GetVoiceDataSize();
	int index = 0;
	while( index < data_size )
	{
		VoiceHeader *header = (VoiceHeader*)(voice_data + index);

		// Make sure talker id and voice data are in range
		if( (header->m_talker_id_number < PlayerManager.MaxPlayers) && (index + header->m_size <= data_size) )
		{
			index += sizeof( VoiceHeader );
			PlayerId player_id = PlayerId::FromInt( header->m_talker_id_number );
			Player *talker = PlayerManager.FindPlayer( player_id );
			if( talker != NULL )
			{
				talkers.push_back( talker );
			}
			index += header->m_size;
		}
		else
		{
			// If we encountered an inconsistency in the vdp packet, stop processing
			ERROR( "Malformed VDP data\nTalker id: %d\ndata_size: %d\nindex: %d\nheader->m_size: %d",
				(int)header->m_talker_id_number, data_size, index, (int)header->m_size );
			talkers.clear();
			break;
		}
	}
*/
	return talkers;
}
//-----------------------------------------------------------------------------

bool VoiceClass::IsChatRestrictedToTeammates()
{
	if( Global.GetActiveMode()->GetClassId() == PlayMode::StaticClassId() )
	{
		if( Game.IsOver() )
		{
			// If the game is over, open up chat so you can talk with everyone
			m_cachedIsChatRestrictedToTeammates = false;
		}
		else
		{
			// If we're in play mode and the game isn't over, allow talking
			// with everyone only if all teams have max of one human player
			float now = Global.GetTime();
			if( now > m_lastCheckOfIfChatIsRestricted + 1.0f )
			{
				// Defaults to false and is set to true if there are any teams
				// with more than one human player.
				m_cachedIsChatRestrictedToTeammates = false;

				// count how many humans are on each team
				int humans_on_team[TeamId::MaxNumTeams] = { 0 };
				PlayerList players = PlayerManager.GetPlayerList();
				FOREACH( PlayerList, players, it )
				{
					Player *player = *it;
					if( player->IsHuman() )
					{
						unsigned int team_int = player->GetTeam().Id;
						ASSERT( team_int < TeamId::MaxNumTeams );
						humans_on_team[ team_int ]++;
					}
				}

				// set 'can talk' value to false if any team has more than 1 human
				for( int i = 0; i < countof(humans_on_team); i++ )
				{
					if( humans_on_team[i] > 1 )
					{
						m_cachedIsChatRestrictedToTeammates = true;
					}
				}

				m_lastCheckOfIfChatIsRestricted = now;
			}
		}
	}
	else
	{
		// If we're not in play mode, assume we're in the lobby where it's
		// okay to talk with people on other teams
		m_cachedIsChatRestrictedToTeammates = false;
	}

	return m_cachedIsChatRestrictedToTeammates;
}

//-----------------------------------------------------------------------------

bool VoiceClass::ProcessVoice()
{
	WORD voice_bytes = 0;
	bool need_to_send = false;
/*XXX
	// Count of how many bytes we have available
//	DWORD voice_flags = m_pXHVEngine->GetDataReadyFlags();


	for( DWORD user = 0; user < XUSER_MAX_COUNT; user++ )
	{
		if( m_pXHVEngine->IsLocalTalking( user ) )
		{
			DWORD dwNumPackets;
			DWORD dwBytes;

			dwBytes = m_ChatBufferSize - m_wLocalDataSize[ user ];

			if( dwBytes < XHV_VOICECHAT_MODE_PACKET_SIZE )
			{
				need_to_send = true;
			}
			else
			{
				m_pXHVEngine->GetLocalChatData(user, m_ChatBuffer[user] + m_wLocalDataSize[user], &dwBytes, &dwNumPackets);
				m_wLocalDataSize[user] += ((WORD)dwBytes) & MAXWORD;
				if( m_wLocalDataSize[user] > ((m_ChatBufferSize * 7) / 10) )
				{
					// Send voice data if 70% full
					need_to_send = true;
				}
			}
		}

		voice_bytes += m_wLocalDataSize[ user ] & MAXWORD;
	}
*/

	voice_bytes = gvGetAvailableCaptureBytes( m_CaptureDevice );
	if ( voice_bytes > 0 )
	{
		int captureLen;
		GVFrameStamp frameStamp;
		GVScalar volume;
		gvCapturePacket( m_CaptureDevice, m_CapturePacket, &captureLen, &frameStamp, &volume );

		Debug::Print( "gv c %d, %d\n", captureLen, (int) frameStamp );

	// LOCAL ECHO
		XUID xuid;
		XUserGetXUID( 0, &xuid );
		gvPlayPacket( m_PlaybackDevice, m_CapturePacket, captureLen, xuid, frameStamp, GVFalse );
	}

	float time_since_last_send = Global.GetTime() - m_lastVoiceSendTime;
	need_to_send |= (voice_bytes > 0) && (time_since_last_send > MAX_VOICE_BUFFER_TIME);
	return need_to_send;
}

//-----------------------------------------------------------------------------

void VoiceClass::ProcessMuteList()
{
	// Mute all local talkers not in the game
	FOREACH( LocalTalkers, m_localTalkers, local_it )
	{
		DWORD local_user = local_it->first;
		Player *local_player = PlayerManager.FindPlayerByControllerIndex((BYTE)local_user);
		if( local_player == NULL )
		{
			FOREACH( RemoteTalkers, m_remoteTalkers, remote_it )
			{
				XUID remote_xuid = remote_it->first;
// XXX
//				m_pXHVEngine->SetPlaybackPriority(remote_xuid, local_user, XHV_PLAYBACK_PRIORITY_NEVER);
			}
		}
	}

	// Build the list of which players are muted by local players.
	// This can be because of xbox mute lists or team membership.
	MuteGrid local_mute;
	FOREACH( LocalTalkers, m_localTalkers, local_it )
	{
		DWORD local_user = local_it->first;
		Player *local_player = PlayerManager.FindPlayerByControllerIndex((BYTE)local_user);
		if( local_player != NULL )
		{
			TeamId local_team = local_player->GetTeam();
			bool use_mute_list = (SignIn.IsSignedInToLive(local_user) && (SignIn.IsGuest(local_user) == false));

			FOREACH( RemoteTalkers, m_remoteTalkers, remote_it )
			{
				XUID remote_xuid = remote_it->first;
				Player *remote_player = PlayerManager.FindPlayer(remote_xuid);
				if( remote_player != NULL )
				{
					enum
					{
						UNSET,
						MUTE,
						PLAY
					} priority = UNSET;

					if (use_mute_list)
					{
						BOOL muted = FALSE;
						HRESULT hr = XUserMuteListQuery( local_user, remote_xuid, &muted );
						if (hr == S_OK)
						{
							if (muted)
							{
								priority = MUTE;
							}
						}
						else
						{
							WARNING( "Failed to get mute list. This is known to happen in edge cases, such as just after we've lost connection with Live" );
						}
					}

					// If we haven't already decided to mute this player see if we
					// should ignore them based on game mode and team
					if (priority == UNSET)
					{
						if (local_player == NULL)
						{
							// If user is ghosted, mute everyone
							priority = MUTE;
						}
						else if( Voice.IsChatRestrictedToTeammates() )
						{
							// mute everyone except teammates
							if (remote_player->GetTeam() == local_team)
							{
								priority = PLAY;
							}
							else
							{
								priority = MUTE;
							}
						}
						else
						{
							// Allow players to talk cross-team
							priority = PLAY;
						}
					}
					ASSERT_MESSAGE(priority != UNSET, "Failed to set voice mute state");

					local_mute.SetMuted( local_player->GetPlayerId(), remote_player->GetPlayerId(), priority == MUTE );
				}
			}
		}
	}

	// Check if any mute status has changed
	if( local_mute != m_localMuteGrid )
	{
		m_localMuteGrid = local_mute;
		Router.SendLocalMuteList( m_localMuteGrid );
	}


	FOREACH( LocalTalkers, m_localTalkers, local_it )
	{
		DWORD local_user = local_it->first;
		Player *local_player = PlayerManager.FindPlayerByControllerIndex((BYTE)local_user);
		if( local_player != NULL )
		{
			TeamId local_team = local_player->GetTeam();
			bool use_mute_list = (SignIn.IsSignedInToLive(local_user) && (SignIn.IsGuest(local_user) == false));

			FOREACH( RemoteTalkers, m_remoteTalkers, remote_it )
			{
				XUID remote_xuid = remote_it->first;
				Player *remote_player = PlayerManager.FindPlayer(remote_xuid);
				if( remote_player != NULL )
				{
					bool muted = m_globalMuteGrid.IsMuted( local_player->GetPlayerId(), remote_player->GetPlayerId() );
// XXX
//					m_pXHVEngine->SetPlaybackPriority(remote_xuid, local_user, muted ? XHV_PLAYBACK_PRIORITY_NEVER : XHV_PLAYBACK_PRIORITY_MAX);
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------

// Fills out data buffer with voice data.  Size is input of how large
// data buffer is.  Returns how many bytes were copied into buffer.
int VoiceClass::GetData( BYTE *buffer, int bufferSize )
{
	int size = bufferSize;
	int written = 0;

    BOOL bAllSent = TRUE;

    // Check to see who has voice waiting
    for( UINT i = 0; (i < XUSER_MAX_COUNT) && (size > 0); i++ )
    {
        if( m_wLocalDataSize[ i ] )
        {
            if( size >= (int)sizeof( VoiceHeader ) + m_wLocalDataSize[ i ] )
            {
                // Save out the voice data
                VoiceHeader* pHeader = ( VoiceHeader* )buffer;

				Player *player = PlayerManager.FindPlayerByControllerIndex(i);
				if( player != NULL )
				{
					pHeader->m_talker_id_number = (BYTE)player->GetPlayerId().Id;
					pHeader->m_size = m_wLocalDataSize[ i ];

					buffer += sizeof( VoiceHeader );
					written += sizeof( VoiceHeader );
					size -= sizeof( VoiceHeader );

					memcpy_s( buffer, size, m_ChatBuffer[ i ], m_wLocalDataSize[ i ] );

					buffer += m_wLocalDataSize[ i ] & MAXWORD;
					written += m_wLocalDataSize[ i ] & MAXWORD;
					size -= m_wLocalDataSize[ i ] & MAXWORD;
					m_wLocalDataSize[ i ] = 0;
				}
            }
            else
            {
                // The buffer wasn't big enough, so don't reset the last voice send
                bAllSent = FALSE;
            }
        }
    }

    if( bAllSent )
    {
		m_lastVoiceSendTime = Global.GetTime();
    }

	return written;
}

void VoiceClass::OnSignInChanged( BaseSignal *data )
{
	ASSERT( data->GetClassId() == SignInEventSignal::StaticClassId() );
	SignInEventSignal* signal = static_cast<SignInEventSignal*>(data);

	BYTE user_index = signal->m_controllerId;

	if (signal->IsSignIn())
	{
		RegisterLocalTalker( user_index );
	}
	else if (signal->IsSignOut())
	{
		UnregisterLocalTalker( user_index );
	}
}

//-----------------------------------------------------------------------------
// Called whenever players join or leave.  This function makes sure
// leaving players get removed from the correct talker list.
void VoiceClass::OnPlayerEvent( BaseSignal *data )
{
	BaseSignal &sig = *(BaseSignal*)data;
	if( sig.GetClassId() == PlayerEventSignal::StaticClassId() )
	{
		PlayerEventSignal& pev = *(PlayerEventSignal*)data;
		PlayerId pid = pev.m_playerId;
		Player *player = PlayerManager.FindPlayer( pid );

		if ((player != NULL) && player->IsHuman() && player->IsRemote())
		{
			if (pev.IsAdd())
			{
				RegisterRemoteTalker( player->GetXuid() );
			}
			else if (pev.IsRemove())
			{
				UnregisterRemoteTalker( player->GetXuid() );
			}
		}
	}
}
