#pragma once

//#include "XAudio.h"
//#include "Xhv.h"
#include <Gamespy/Voice2/gv.h>

struct VoiceStatusEnum
{
	enum Enum
	{
		NoHeadset,
		Talking,
		Silent,
		Muted,
		PrivateChat,
	};
};
typedef VoiceStatusEnum::Enum VoiceStatus;

typedef std::map<XUID,bool> RemoteTalkers;
typedef std::map<DWORD,bool> LocalTalkers;

class VoiceClass
{
public:
	VoiceClass();
	~VoiceClass();

	void Initialize();
	void Update();
	VoiceStatus GetVoiceStatus( Player *player );

	void HandleVDPPacket( const VDPPacket& packet );
	void HandleGSVoicePacket( const RawPacket & packet );
	void Handle( const class MuteListPacket& packet );

	// Returns the list of players who have voice data in the given packet
	PlayerList GetTalkerPlayerList( const VDPPacket &packet );
	PlayerList GetTalkerPlayerList( const RawPacket & packet );

	// Returns false if we're in the lobby or if each team has only one human
	// Returns true if we're in play mode and a team has multiple players
	bool IsChatRestrictedToTeammates();

private:
	bool ProcessVoice();

	// Updates which players are muted and which ones aren't
	void ProcessMuteList();

	// Fills out data buffer with voice data.  Size is input of how large
	// data buffer is and returns how many bytes were copied into it.
	int GetData( BYTE *buffer, int bufferSize );

	HRESULT RegisterLocalTalker( DWORD dwUserIndex );
	HRESULT UnregisterLocalTalker( DWORD dwUserIndex );
	HRESULT RegisterRemoteTalker( XUID xuid );
	HRESULT UnregisterRemoteTalker( XUID xuid );

	// Called whenever local sign-in changes. Makes sure local users are
	// added and removed from the local talkers list
	void __fastcall OnSignInChanged( BaseSignal *data );

	// Called whenever players join or leave.  This function makes sure
	// leaving players get removed from the correct talker list.
	void __fastcall OnPlayerEvent( BaseSignal *data );

private:

	GVDevice	m_CaptureDevice;
	GVDevice	m_PlaybackDevice;

	int			m_CaptureSamplesPerFrame;
	int			m_CaptureFrameSize;
	int			m_CaptureBitsPerSecond;

	GVByte *	m_CapturePacket;
	int			m_CapturePacketLen;

	GVByte *	m_PlaybackPacket;
	int			m_PlaybackPacketLen;

	bool		m_Initialized;
	PIXHVENGINE  m_pXHVEngine;
	HANDLE  m_hWorkerThread;
	XHV_PROCESSING_MODE rgMode;

    // Local chat data
	static const float MAX_VOICE_BUFFER_TIME;	// How much time to wait for more voice data
    static const WORD m_ChatBufferSize = XHV_VOICECHAT_MODE_PACKET_SIZE * XHV_MAX_VOICECHAT_PACKETS;
    BYTE m_ChatBuffer[ XUSER_MAX_COUNT ][ m_ChatBufferSize ];
    WORD m_wLocalDataSize[ XUSER_MAX_COUNT ];
	float m_lastVoiceSendTime;

	bool m_cachedIsChatRestrictedToTeammates;
	float m_lastCheckOfIfChatIsRestricted;

	MuteGrid m_localMuteGrid;
	MuteGrid m_globalMuteGrid;

	RemoteTalkers m_remoteTalkers;
	LocalTalkers m_localTalkers;

public:
	static bool Enable;
};

extern VoiceClass Voice;
