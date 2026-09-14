#include "stdafx.h"
#include "Audio.h"
#include "Util\DebugChannel.h"
#include "Network\Packets.h"
#include "World\World.h"
#include "Util\TickTimer.h"
#include "Util\FilePreloader.h"
//#include "xaudio.h"
//#include "xhv.h"

// Todo: there is a #define conflict here?
#undef Config
#include <xact.h>
#include <xact3d.h>

//

bool AudioClass::Enable			= true;
bool AudioClass::AllowEnable	= true;

//

AudioWrapper Audio;

IXACTEngine*    m_XACTEngine = 0;                  // XACT Engin instance
IXACTWaveBank*  m_waveBank = 0;                    // Wave bank
IXACTSoundBank* m_soundBank = 0;                   // Sound bank

//3D Audio
const unsigned SRCCHANNEL = 1; //the number of channels a cue uses
const unsigned DSTCHANNEL = 6; //the number of channels we are mixing to (5.1 surround)

X3DAUDIO_HANDLE m_X3DAudioHandle;
X3DAUDIO_LISTENER m_listener;
X3DAUDIO_DSP_SETTINGS m_DSPSettings; //This is used by XACT3DCalculate for storing the values used by XAudio when doing positional audio

//set DSPSettings.pMatrixCoefficients equal to this, used by XACT3DCalculate to set
//the volumes for each of the sound channels.
FLOAT MatrixCoefficients[ SRCCHANNEL * DSTCHANNEL ];

class SoundCue3D
{
public:
	SoundCue3D()
	{
		Initialize();
	}

	virtual HRESULT Prepare(XACTINDEX index, const X3DAUDIO_VECTOR &position, PlayerId m_playerId);
	virtual HRESULT Play();
	virtual HRESULT Update();
	virtual void Stop();
	bool IsPlaying();
	DWORD GetState();

	virtual void Destroy();

protected:
	void Initialize()
	{
		m_playerId = PlayerId::Invalid;
		m_cue = NULL;
	}

protected:
	XACTINDEX m_cueIndex;
	IXACTCue* m_cue;
	// Normally this is just the one local player.
	// in split-screen it is the closest player/listener to the sound
	PlayerId m_playerId;
	X3DAUDIO_EMITTER m_emitter;
	XACTVARIABLEINDEX m_volumeIndex;
};

//-----------------------------------------------------------------------------

typedef std::vector< IXACTCue* > XACTCueList;
XACTCueList InteractiveCues;

typedef std::vector< SoundCue3D* > SoundCue3DList;
SoundCue3DList m_cueList;

//-----------------------------------------------------------------------------

XACTINDEX VerifyIndex(AudioCue::Id id)
{
	
	XACTINDEX index = XACTINDEX(id);
	if ( m_soundBank )
	{
		XACT_CUE_PROPERTIES props;
		HRESULT hr = m_soundBank->GetCueProperties(index,&props);
		if (hr != S_OK)
		{
			index = XACTINDEX_INVALID;
		}
	}
	return index;
}

//-----------------------------------------------------------------------------

static void __stdcall XACTNotificationCallback( const XACT_NOTIFICATION* pNotification )
{
    if( ( NULL != pNotification ) && ( NULL != pNotification->pvContext ) )
    {
//        XAudioSetEvent( (HANDLE) pNotification->pvContext );
    }
}

//-----------------------------------------------------------------------------

void AudioClass::Initialize()
{
	if ( !Enable ) 
	{
		return;
	}
// HACK
	//Enable = false;
// END HACK
	TickTimer ticks;
	ticks.Start();

    DWORD dwFileSize  = 0;

	HRESULT hr;

    // Load the XACT global settings file
    VOID* pbGlobalSettings = NULL;
	if( FilePreloader.GetFileInfo( XGS_FILE, &pbGlobalSettings, &dwFileSize ) == false )
	{
		Global.DirtyDiscError();
	}

    // Create XACT Engine
    if( FAILED( hr = XACTCreateEngine( 0, &m_XACTEngine ) ) )
        ERROR( "Could not create a XACT Engine\n", hr );

    // Initialize the XACT runtime parameters
    XACT_RUNTIME_PARAMETERS xrParams = { 0 };
    xrParams.pGlobalSettingsBuffer = pbGlobalSettings;
    xrParams.globalSettingsBufferSize = dwFileSize;
    xrParams.fnNotificationCallback = XACTNotificationCallback;
    xrParams.lookAheadTime = XACT_ENGINE_LOOKAHEAD_DEFAULT;

    // Create the XACT runtime engine
    hr = m_XACTEngine->Initialize( &xrParams );
    if( FAILED( hr ) )
        ERROR( "Initialize failed with error %#X\n", hr );

    // Open the in memory wave bank
    VOID* pbWaveBank = NULL;
	if( FilePreloader.GetFileInfo( XWB_FILE, &pbWaveBank, &dwFileSize ) == false )
	{
		Global.DirtyDiscError();
    }

    // Register the wave bank with XACT
    if( FAILED( hr = m_XACTEngine->CreateInMemoryWaveBank( pbWaveBank, dwFileSize, 0, 0, &m_waveBank ) ) )
        ERROR( "CreateInMemoryWaveBank failed with error %#X\n", hr );

    // Load the sound bank
    VOID* pbSoundBank = NULL;
	if( FilePreloader.GetFileInfo( XSB_FILE, &pbSoundBank, &dwFileSize ) == false )
	{
		Global.DirtyDiscError();
    }

    // Register the sound bank with XACT
    if( FAILED( hr = m_XACTEngine->CreateSoundBank( pbSoundBank, dwFileSize, 0, 0, &m_soundBank ) ) )
        ERROR( "CreateSoundBank failed with error %#X\n", hr );

#if 0
    // Look up the index for each of our cues
    for( DWORD i = 0; i < NUM_CUES; ++i )
    {
        g_CueDescriptions[i].CueIndex = m_soundBank->GetCueIndex( g_CueDescriptions[i].strCueName );
        if( g_CueDescriptions[i].CueIndex == XACTINDEX_INVALID )
            ERROR( "GetCueIndex failed\n" );
    }
#endif

    //m_dwSelectedCue = 0;

	hr = Initialize3DAudio();
	ASSERT(hr == S_OK);

	m_volume = 1.0f;
	m_debug = false;

	ticks.Stop("Audio initialize");

	DWORD language = XGetLanguage();
/*XXX	
	hr = m_XACTEngine->SetGlobalVariable( XACT_VARIABLE::XACT_VARIABLE_LANGUAGE, (XACTVARIABLEVALUE)language );
	ASSERT( hr == S_OK );
*/
	InteractiveCues.clear();
}

HRESULT AudioClass::Initialize3DAudio()
{
	HRESULT hr = XACT3DInitialize( m_XACTEngine, m_X3DAudioHandle );
	if( hr == S_OK )
	{
		m_DSPSettings.SrcChannelCount = SRCCHANNEL;

		// can't assume...
		//m_DSPSettings.DstChannelCount = DSTCHANNEL;

		WAVEFORMATEXTENSIBLE mixFormat;
		m_XACTEngine->GetFinalMixFormat( &mixFormat );

	// count bits in mixFormat.dwChannelMask
		int nChannels = 0;
		DWORD channelMask = mixFormat.dwChannelMask;
		while ( channelMask != 0 )
		{
			if ( (channelMask & 1 ) != 0 )
			{
				nChannels++;
			}
			channelMask >>= 1;
		}

		m_DSPSettings.DstChannelCount = nChannels;
		m_DSPSettings.pMatrixCoefficients = MatrixCoefficients;
		
		m_listener.OrientTop = Vector3::Down;
		m_listener.OrientFront = Vector3::Forward;
		m_listener.pCone = NULL;
		m_listener.Position = Vector3(10.0f,10.0f,10.0f);
		m_listener.Velocity = Vector3::Zero;

	}
	else
	{
		ERROR("Failed to initialize XACT3D.\n");
	}


	return hr;
}

AudioClass::~AudioClass()
{
	//nothing for d'tor to do
}

//-----------------------------------------------------------------------------

#if 0
const char* ToString(AudioCue::Id id)
{
	#define CASE(name) case AudioCue::name: return #name;
	switch(id)
	{
        CASE( CannonBallExplosionBuilding )
        CASE( CannonBallMissedBuilding )
        CASE( CannonBallExplosion )
        CASE( CannonBallMissed )
        CASE( FireCannonBall )
        CASE( BadWaypoint )
        CASE( WaypointSet )
        CASE( InvalidMenuSelection )

        CASE( PickupRum )
        CASE( PickupGold )
        CASE( PickupWood )
        CASE( PickupCard )

        CASE( CardActivate )
        CASE( CardFizzle )

        CASE( UnderAttack )
        CASE( PlayerUnderAttack )
        CASE( TeammateUnderAttack )
        CASE( PlayerSinking )
        CASE( FrigateSinking )
        CASE( VillageDestroyed )
        CASE( TownDestroyed )

        CASE( HireWorker )

        CASE( CanAffordNewItem )
        CASE( ShopPurchaseUnsuccessful )

        CASE( PanelOpen )
        CASE( PanelClose )
        CASE( UpgradeBuyPoint )
        CASE( UpgradeAddPoint )
        CASE( UpgradeRemovePoint )
        CASE( UpgradeTownArmor )
        CASE( UpgradeTownCannon )

        CASE( TitleMusic )
	}
	WARNING("Unknown CueId %d", id);
	return "ERROR"; // Todo: custom error sound?
}
#endif

//-----------------------------------------------------------------------------

void AudioClass::PlayMusic( AudioCue::Id cue )
{
	if( Enable && ( cue != m_currentSong ) )
	{
		m_currentSong = cue;
		XACTINDEX index = VerifyIndex(cue);
		if( index != XACTINDEX_INVALID )
		{
			PlayCue( cue );
		}
	}
}

//-----------------------------------------------------------------------------

void AudioClass::PlayCue(AudioCue::Id cue)
{
	if(Enable && (cue != AudioCue::Invalid))
    {
		XACTINDEX index = VerifyIndex(cue);
		if (index != XACTINDEX_INVALID)
		{
#ifndef RETAIL_BUILD
			if( m_debug )
			{
				DebugChannel.Printf("Playing 2d Sound: CueId[%d]\n", cue );
			}
#endif
			if ( m_soundBank )
			{
				m_soundBank->Play( index, 0,0, NULL );
			}
		}
    }
}

//-----------------------------------------------------------------------------

void AudioClass::PlayCueForTeam( AudioCue::Id cue, TeamId team )
{
	if( team == TeamId::Invalid )
	{
		WARNING("Attempting to play cue for an Invalid team.\n");
		PlayCue( cue );
		return;
	}
	PlayerList players;
	PlayerManager.GetPlayers<MatchLocalHumanPlayers>( players );
	for( unsigned i=0; i<players.size(); ++i )
	{
		Player *player = players[i];
		if(player->GetTeam() == team)
		{
#ifndef RETAIL_BUILD
			if( m_debug )
			{
				const WCHAR *name = Team::GetName(team);
				char teamName[256];
				wcstombs(teamName, name, 256);
				DebugChannel.Printf("Playing cue for team (%s).  CueId[%d]\n", teamName, cue );
			}
#endif
			PlayCue( cue );
			break;
		}
	}
}

//-----------------------------------------------------------------------------

void AudioClass::PlayInteractiveCue( AudioCue::Id cue )
{
	if(Enable && (cue != AudioCue::Invalid) && m_soundBank)
    {
		XACTINDEX index = VerifyIndex(cue);
		if (index != XACTINDEX_INVALID)
		{
			IXACTCue *xactCue = NULL;
			HRESULT hr = m_soundBank->Play( index, 0, 0, &xactCue );
			switch( hr )
			{
			case S_OK:
				{
					if( xactCue != NULL )
					{
						InteractiveCues.push_back( xactCue );
					}
					else
					{
						ERROR("Failed to retrieve XACTCue from soundbank.\n");
					}
					break;
				}
			case XACTENGINE_E_INSTANCELIMITFAILTOPLAY:
				{
					//if we reached the instance limit of a cue
					//this happens with multiple dialog cues in split screen, for example.
					break;
				}
			default:
				{
					ERROR("Failed to play interactive cue.\n");
					break;
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
void AudioClass::PlayCue3d(AudioCue::Id cue, Vector4 spot, TeamId team)
{
#ifndef RETAIL_BUILD
	if( m_debug )
	{
		const WCHAR *name = Team::GetName(team);
		char teamName[256];
		wcstombs(teamName, name, 256);
		DebugChannel.Printf("[3dCue]: Id( %d ) @(%d,%d,%d) Team(%s)\n", cue, (int)spot.x, (int)spot.y, (int)spot.z, teamName );
	}
#endif

	if (Enable && (cue != AudioCue::Invalid))
	{
		XACTINDEX index = VerifyIndex(cue);
		if (index != XACTINDEX_INVALID)
		{
			PlayerList players;
			PlayerManager.GetPlayers<MatchLocalHumanPlayers>( players );
			if( players.empty() )
			{
				WARNING("No local player? Playing sound without 3D.\n");
				PlayCue(cue);
				return;
			}

			//If we have multiple players on a single box
			//find the closest one and make him/her the listener.
			Vector4 emitterPos = spot;
			Vector4 closestPos = Vector4::Zero;
			Player *closestPlayer = NULL;
			float closestDistSq = 0;

			unsigned size = players.size();
			for( unsigned i=0; i<size; ++i )
			{
				Player *checkPlayer = players[i];
				if( team == TeamId::Invalid || checkPlayer->GetTeam() == team )
				{
					Camera3d *checkCam = checkPlayer->GetCamera();
					if( checkCam ) //AI players have no camera, ensure we are only using Human players
					{
						Vector4 checkPos = checkCam->GetPosition();
						checkPos = (emitterPos - checkPos );
						float checkDistSq = checkPos.LengthSquared();
						if( (closestPlayer == NULL) || checkDistSq < closestDistSq )
						{
							closestDistSq = checkDistSq;
							closestPos = checkPos;
							closestPlayer = checkPlayer;
						}
					}
				}
			}

			//The closest player who is also on the same team as the Cue's target team.
			if (closestPlayer != NULL)
			{
				m_listener.Position = closestPos.ToVector3();

				SoundCue3D *newCue3d = new SoundCue3D;
				HRESULT hr = newCue3d->Prepare(index, D3DXVECTOR3(spot.x, spot.y, spot.z), closestPlayer->GetPlayerId());
				if( hr == S_OK )
				{
					hr = newCue3d->Play();
					if( hr != S_OK )
					{
						ERROR("Failed to play cue.\n");
					}
					m_cueList.push_back(newCue3d);
				}
				else
				{
					delete newCue3d;
					ERROR("Failed to prepare cue.\n");
				}
			}
			else
			{
				WARNING( "PlayCue3d: there is no valid listener?\n" );
			}
		}
		else
		{
			WARNING("PlayCue3d: Cue not found in Sound Bank = %d\n", cue);
		}
	}
}

//-----------------------------------------------------------------------------

void AudioClass::Update()
{
	PERF_TIMING( "AudioUpdate" );
	if (m_XACTEngine != NULL)
	{
		// free managed resources etc.
		m_XACTEngine->DoWork();
	}

	//go through the list of 3d sounds and update them.
	//if they are no longer playing, destroy them and remove them from the list.
	SoundCue3DList::iterator it = m_cueList.begin();
	for( ; it != m_cueList.end(); )
	{
		SoundCue3D* sound = *it;
		sound->Update();

		if( !sound->IsPlaying() )
		{
			sound->Destroy();
			delete sound;
			it = m_cueList.erase(it);
		}
		else
		{
			it++;
		}
	}

	//similarly go through the localized cues list and remove anything that has finished playing
	XACTCueList::iterator iter = InteractiveCues.begin();
	for( ; iter != InteractiveCues.end(); )
	{
		IXACTCue *cue = (*iter);
		if( cue )
		{
			DWORD state;
			HRESULT res = cue->GetState( &state );
			ASSERT( res == S_OK );
			if( state == XACT_CUESTATE_STOPPED )
			{
				cue->Destroy();
				iter = InteractiveCues.erase(iter);
			}
			else
			{
				++iter;
			}
		}
		else
		{
			ERROR("NULL Interactive cue?");
			iter = InteractiveCues.erase(iter);
		}
	}
}

void AudioClass::HandlePacket(const class SoundCuePacket& packet)
{
	AudioCue::Id id = (AudioCue::Id)(byte)packet.m_cueId;
	Point p = packet.m_point;
	if( p == AUDIO_POSITION_NONE )
	{
		PlayCueForTeam( id, packet.m_team );
	}
	else
	{
		Vector4 pos = World.Map.WorldPosFromTile( packet.m_point );
		TeamId team = packet.m_team;
		PlayCue3d( id, pos, team );
	}
}

//-----------------------------------------------------------------------------

void AudioClass::SetVolume( float volume )
{
	if ( !Enable ) return;

	//0.0f = -96dB | 1.0f = 0dB | 2.0f = 6dB//
	ASSERT( volume >= 0.0f && volume <= 2.0f );

	m_volume = volume;
	XACTCATEGORY defCat = m_XACTEngine->GetCategory( "Default" );
	XACTCATEGORY sfxCat = m_XACTEngine->GetCategory("sound_effects");
	XACTCATEGORY musicCat = m_XACTEngine->GetCategory( "Music" );

	HRESULT hr = E_FAIL;
	hr = m_XACTEngine->SetVolume( defCat, m_volume );
	ASSERT( hr == S_OK );
	hr = m_XACTEngine->SetVolume( sfxCat, m_volume );
	ASSERT( hr == S_OK );
	hr = m_XACTEngine->SetVolume( musicCat, m_volume );
	ASSERT( hr == S_OK );
}

bool AudioClass::SetProfileVolume( float volume )
{
	bool result = false;
	if( !m_profileVolumeSet )
	{
		if( volume >= 0.0f && volume < 1.0f )
		{
			m_profileVolumeSet = true;
			SetVolume( volume );
			result = true;
		}
	}

	return result;
}

float AudioClass::GetVolume( )
{
	return m_volume;
}

//-----------------------------------------------------------------------------


void AudioClass::Reset()
{
	for( unsigned i=0; i< InteractiveCues.size(); i++ )
	{
		IXACTCue *cue = InteractiveCues[i];
		if( cue )
		{
			cue->Destroy();
			cue = NULL;
		}
	}

	InteractiveCues.clear();

	for( unsigned i=0; i< m_cueList.size(); ++i )
	{
		SoundCue3D *cue = m_cueList[i];
		if( cue )
		{
			cue->Destroy();
			cue = NULL;
		}
	}

	m_cueList.clear();
}

//-----------------------------------------------------------------------------
// SoundCue3D functions
//-----------------------------------------------------------------------------

	static XACTCHANNELMAPENTRY ChannelMapEntries[] =
    {
        { 0, 0, 0.0f },
        { 0, 1, 0.0f },
        { 0, 2, 0.0f },
        { 0, 3, 0.0f },
        { 0, 4, 0.0f },
        { 0, 5, 0.0f },
    };

HRESULT SoundCue3D::Prepare(XACTINDEX index, const X3DAUDIO_VECTOR &position, PlayerId playerId)
{
	if ( !m_soundBank )
	{
		return E_FAIL;
	}

	m_cueIndex = index;
	HRESULT hr = m_soundBank->Prepare(index,0,0,&m_cue);
	if( hr == S_OK )
	{
		m_playerId = playerId;
        DWORD dwNumEntries = countof( ChannelMapEntries );
        XACTCHANNELMAP ChannelMap = { (XACTCHANNEL)dwNumEntries, ChannelMapEntries };
        m_cue->SetChannelMap( &ChannelMap );

		m_emitter.OrientFront = Vector3::Forward;
		m_emitter.OrientTop = Vector3::Up;
		m_emitter.Position = position;
		m_emitter.Velocity = Vector3::Zero;
		m_emitter.InnerRadius = 0.0f;
		m_emitter.InnerRadiusAngle = 0.0f;
		m_emitter.pCone = NULL;

		m_emitter.ChannelCount = SRCCHANNEL;
		m_emitter.ChannelRadius = 0.0f;
		m_emitter.CurveDistanceScaler = 1.0f;
		m_emitter.DopplerScaler = 0.0f;

		//these can be null?
		m_emitter.pChannelAzimuths = NULL;
		m_emitter.pVolumeCurve = NULL;// &m_volumeCurve;
		m_emitter.pLFECurve = NULL; //&m_volumeCurve;
		m_emitter.pLPFDirectCurve = NULL;
		m_emitter.pLPFReverbCurve = NULL;

		hr = Update();
	}
	else
	{
		ERROR("Failed to prepare m_cue.\n");
	}
	return hr;
}

HRESULT SoundCue3D::Play()
{
	if ( m_cue )
	{
		return m_cue->Play();
	}
	else
	{
		return E_FAIL;
	}
}

//this is not yet being used but I don't want to take it out just yet.
void SoundCue3D::Stop()
{
	ASSERT( m_cue != NULL );
	if( m_cue != NULL )
	{
		m_cue->Stop( XACT_FLAG_CUE_STOP_IMMEDIATE );
	}
}

HRESULT SoundCue3D::Update()
{
	HRESULT hr = E_FAIL;
	Player *player = PlayerManager.FindPlayer(m_playerId);
	if( player )
	{
		Camera3d *camera = player->GetCamera();
		if( camera )
		{
			Vector4 camPos = camera->GetPosition();
			m_listener.Position = D3DXVECTOR3( camPos.x, camPos.y, camPos.z );

			hr = XACT3DCalculate( m_X3DAudioHandle, &m_listener, &m_emitter, &m_DSPSettings );
			if( hr == S_OK )
			{
				XACTCHANNELVOLUMEENTRY ChannelVolumeEntries[DSTCHANNEL];
				XACTCHANNELVOLUME ChannelVolume = { DSTCHANNEL, ChannelVolumeEntries };

				for( DWORD i = 0; i < ChannelVolume.EntryCount; ++i )
				{
					ChannelVolumeEntries[i].EntryIndex = (XACTCHANNEL)i;
					ChannelVolumeEntries[i].Volume = m_DSPSettings.pMatrixCoefficients[i];
				}

				m_cue->SetChannelVolume( &ChannelVolume );

				hr = XACT3DApply( &m_DSPSettings, m_cue );
				if( hr != S_OK )
				{
					ERROR("Failed to apply DSPSettings.\n");
				}
			}
			else
			{
				ERROR("Failed to calculate DSPSettings.\n");
			}
		}
		else
		{
			ERROR("A valid player but with no camera.  Did this sound get attached to an AI?\n");
		}
	}
	else
	{
		WARNING("Player is no longer available? Stopping the sound.\n");
		Stop();
	}

	return hr;
}

bool SoundCue3D::IsPlaying()
{
	DWORD state = GetState();
	return (state == XACT_CUESTATE_PLAYING);
}

DWORD SoundCue3D::GetState()
{
	DWORD state = 0;
	HRESULT hr = m_cue->GetState( &state );
	ASSERT( hr == S_OK );
	return state;		
}

void SoundCue3D::Destroy()
{
	m_cue->Destroy();
}
