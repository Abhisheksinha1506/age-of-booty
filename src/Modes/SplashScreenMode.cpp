#include "stdafx.h"
#include "SplashScreenMode.h"
#include "Modes\TitleMode.h"
//#include <xaudio.h>
//#include <xmedia.h>
#include "Util\FileLoader.h"

//

const char* NO_MOVIE = NULL;

static const int NumMovies = 5;
static const char* s_strMovies[38][NumMovies] =
{
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 0 = XC_LOCALE_UNKNOWN
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 1 = XC_LOCALE_AUSTRALIA		
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 2 = XC_LOCALE_AUSTRIA         
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 3 = XC_LOCALE_BELGIUM         
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 4 = XC_LOCALE_BRAZIL          
	{ ESRB_MOV_FILE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 5 = XC_LOCALE_CANADA          
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 6 = XC_LOCALE_CHILE           
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 7 = XC_LOCALE_CHINA           
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 8 = XC_LOCALE_COLOMBIA        
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 9 = XC_LOCALE_CZECH_REPUBLIC  
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 10 = XC_LOCALE_DENMARK         
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 11 = XC_LOCALE_FINLAND         
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 12 = XC_LOCALE_FRANCE          
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 13 = XC_LOCALE_GERMANY         
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 14 = XC_LOCALE_GREECE          
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 15 = XC_LOCALE_HONG_KONG       
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 16 = XC_LOCALE_HUNGARY         
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 17 = XC_LOCALE_INDIA           
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 18 = XC_LOCALE_IRELAND         
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 19 = XC_LOCALE_ITALY           
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 20 = XC_LOCALE_JAPAN           
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 21 = XC_LOCALE_KOREA           
	{ ESRB_MOV_FILE, CAPCOM_LOGO_FILE, CA_LOGO_FILE },		// 22 = XC_LOCALE_MEXICO          
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 23 = XC_LOCALE_NETHERLANDS     
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 24 = XC_LOCALE_NEW_ZEALAND     
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 25 = XC_LOCALE_NORWAY          
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 26 = XC_LOCALE_POLAND          
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 27 = XC_LOCALE_PORTUGAL        
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 28 = XC_LOCALE_SINGAPORE       
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 29 = XC_LOCALE_SLOVAK_REPUBLIC 
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 30 = XC_LOCALE_SOUTH_AFRICA    
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 31 = XC_LOCALE_SPAIN           
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 32 = XC_LOCALE_SWEDEN          
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 33 = XC_LOCALE_SWITZERLAND     
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 34 = XC_LOCALE_TAIWAN          
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 35 = XC_LOCALE_GREAT_BRITAIN   
	{ ESRB_MOV_FILE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE },		// 36 = XC_LOCALE_UNITED_STATES   
	{ NO_MOVIE, CAPCOM_LOGO_FILE, CA_LOGO_FILE, MOCKSCIENCE_LOGO_FILE, GAMESPY_LOGO_FILE }		// 37 = XC_LOCALE_RUSSIAN_FEDERATION	// 37
};

// Number of milliseconds to force each movie to play
static const int s_minMovieTime[NumMovies] = { 1250, 1250, 1500, 1250, 1250 };

#ifndef XC_LOCALE_UNKNOWN
#define XC_LOCALE_UNKNOWN 0
#endif

static DWORD s_locale = XC_LOCALE_UNKNOWN;
static int s_movieIndex = 0;
static int s_skipCount = 0;

//--------------------------------------------------------------------------------------
// Name: VideoCallback()
// Desc: This function is called at the end of each movie frame to process
//       user input. This allows pausing or canceling video playback.
//--------------------------------------------------------------------------------------
void VideoCallback( PVOID pMovieData )
{
/*
    assert( pMovieData );
    IXMediaXmvPlayer* xmvPlayer = ( IXMediaXmvPlayer* )pMovieData;

    // See if the user wants to pause, un-pause, or cancel movie playback.
    // This function will be called after every frame, including while the
    // movie is paused.

    // Watch for user input.
    ATG::GAMEPAD* pGamepad = ATG::Input::GetMergedInput();

    // Keep track of how many times someone pressed 'A' and skip that many movies
    if( pGamepad->wPressedButtons & XINPUT_GAMEPAD_A )
    {
		s_skipCount++;
	}

	// If we were told to skip the movie, make sure enough time has passed
	if( s_skipCount > 0 )
	{
        XMEDIA_PLAYBACK_STATUS playbackStatus;
        if (SUCCEEDED(xmvPlayer->GetStatus(&playbackStatus)))
		{
			// Make sure we show a minimum amount of each movie
			if( playbackStatus.lDuration >= s_minMovieTime[s_movieIndex] )
			{
				// Only stop playing the movie if the FileLoader is done
				// TODO: Make FileLoader work in the background when movies are playing
				//if( !FileLoader.IsBusy() )
				{
					xmvPlayer->Stop( XMEDIA_STOP_IMMEDIATE );
				}
			}
			else
			{
				WARNING( "Waiting to skip movie.  Only %d ms have elapsed.", playbackStatus.lDuration );
			}
		}
	}
*/
}

//-----------------------------------------------------------------------------

SplashScreenMode::SplashScreenMode()
{
	s_locale = XGetLocale();
	if( s_locale > countof(s_strMovies) )
	{
		s_locale = XC_LOCALE_UNKNOWN;
	}

	m_pMovieSource = NULL;
	m_pGB = NULL;
	m_pMP = NULL;
	m_pME = NULL;
	m_pMC = NULL;
	m_pVMR = NULL;
	m_pWC = NULL;
	m_pAudio = NULL;
}

SplashScreenMode::~SplashScreenMode()
{
}

//-----------------------------------------------------------------------------

void SplashScreenMode::Begin()
{
	GameMode::Begin();

	s_movieIndex = 0;
}

//-----------------------------------------------------------------------------

void SplashScreenMode::End()
{
	GameMode::End();

	CloseGraph();
}

//

void SplashScreenMode::BuildGraph( void )
{
	HRESULT hr;

	hr = CoCreateInstance(CLSID_FilterGraph, NULL, CLSCTX_INPROC_SERVER, IID_IGraphBuilder, (void**)&m_pGB);

	// Add the VMR-7 to the graph.
	if (SUCCEEDED(hr))
	{
		hr = CoCreateInstance( CLSID_VideoMixingRenderer, NULL, CLSCTX_INPROC_SERVER, IID_IBaseFilter, (void**) &m_pVMR );
		hr = m_pGB->AddFilter( m_pVMR, L"VMR-7" );
	}

	IBaseFilter *pAudioRenderer = NULL;
	// Add the DSound Renderer to the graph.
	if (SUCCEEDED(hr))
	{
		hr = CoCreateInstance( CLSID_DSoundRender, NULL, CLSCTX_INPROC_SERVER, IID_IBaseFilter, (void **) &pAudioRenderer );
		hr = m_pGB->AddFilter( pAudioRenderer, L"Audio Renderer" );
	}

    m_pGB->QueryInterface(&m_pMC);
    m_pGB->QueryInterface(&m_pMP);
    m_pGB->QueryInterface(&m_pME);

	// Set the rendering mode.  
	IVMRFilterConfig* pConfig;
    hr = m_pVMR->QueryInterface( IID_IVMRFilterConfig, (void**) &pConfig ); 
    if (SUCCEEDED(hr)) 
    { 
        hr = pConfig->SetRenderingMode( VMRMode_Windowless ); 
    }

	// Query for the windowless control interface.
    if (SUCCEEDED(hr))
    {
        hr = m_pVMR->QueryInterface( IID_IVMRWindowlessControl, (void**)&m_pWC );
	}

	// Set the clipping window.
	if (SUCCEEDED(hr))
	{
		hr = m_pWC->SetVideoClippingWindow( g_hWnd );
	}

	// Preserve aspect ratio by letter-boxing
	if (SUCCEEDED(hr))
	{
		hr = m_pWC->SetAspectRatioMode(VMR_ARMODE_LETTER_BOX);
	}

	RECT rc;
	GetClientRect(g_hWnd, &rc);
	m_pWC->SetVideoPosition(NULL, &rc);

	pConfig->Release();
}

//

void SplashScreenMode::CloseGraph( void )
{
    // Shut down the graph
    if ( m_pMC )
	{
		m_pMC->Stop();
		m_pMC->Release();
		m_pMC = NULL;
	}
	if ( m_pAudio )
	{
		m_pAudio->Release();
		m_pAudio = NULL;
	}
    if ( m_pME ) 
	{
		m_pME->Release();
		m_pME = NULL;
	}
	if ( m_pMP ) 
	{
		m_pMP->Release();
		m_pMP = NULL;
	}
    if ( m_pGB ) 
	{
		m_pGB->Release();
		m_pGB = NULL;
	}
	if ( m_pMovieSource )
	{
		m_pMovieSource->Release();
		m_pMovieSource = NULL;
	}
	if ( m_pWC )
	{
		m_pWC->Release();
		m_pWC = NULL;
	}
}

//-----------------------------------------------------------------------------

void SplashScreenMode::DrawWorld()
{
}

void SplashScreenMode::DrawFull()
{
// DO NOTHING - no clear or present since DirectShow is in control of the rendering...
}

//-----------------------------------------------------------------------------

void SplashScreenMode::PlayMovie( const char * filename )
{
	if ( m_pMovieSource )
	{
		m_pGB->RemoveFilter( m_pMovieSource );
		m_pMovieSource->Release();
		m_pMovieSource = NULL;
	}

	if ( m_pMC )
	{
		m_pMC->Stop();
	}

	CloseGraph();
	BuildGraph();

	IFilterGraph2 *pGraph2 = NULL;
	HRESULT hr = m_pGB->QueryInterface( IID_IFilterGraph2, (void**)&pGraph2 );

    WCHAR wFileName[MAX_PATH];
	StringTable::WideStringCopy( wFileName, NUMELMS(wFileName), filename );


	{
		/*
		IBaseFilter* pF = NULL;
		HRESULT hr = CoCreateInstance( CLSID_WMAsfReader, 0, CLSCTX_INPROC_SERVER, IID_IBaseFilter, reinterpret_cast<void**>(&pF));

		int dummy = 1;
		*/
	}

	m_pGB->AddSourceFilter( wFileName, L"SOURCE", &m_pMovieSource );

	IEnumPins * enumPins;
	hr = m_pMovieSource->EnumPins( &enumPins );
	if ( enumPins )
	{
		IPin* pin;
		ULONG fetched;
		while ( enumPins->Next( 1, &pin, &fetched ) == S_OK )
		{
			HRESULT hr2 = pGraph2->RenderEx( pin, AM_RENDEREX_RENDERTOEXISTINGRENDERERS, NULL );

			pin->Release();
		}
	}

	pGraph2->Release();

    // Start the graph running;
    hr = m_pMC->Run();
	if ( hr != S_OK )
	{
		OAFilterState filterState;
		do
		{
			m_pMC->GetState( 100, &filterState );

		} while ( filterState != State_Running );
	}
}

//

void SplashScreenMode::Update()
{
	if( s_movieIndex >= countof(s_strMovies[s_locale]) )
	{
		Global.ChangeGameMode( TitleMode::StaticClassId() );
	}
	else if (s_strMovies[s_locale][s_movieIndex] == NULL)
	{
		s_movieIndex++;
	}
	else
	{
	    long lEventCode;
	    LONG_PTR lParam1, lParam2;
		HRESULT hr;

	    if ( !m_pMovieSource )
		{
			PlayMovie( s_strMovies[s_locale][s_movieIndex] );
		}

		// Check for completion events
		hr = m_pME->GetEvent(&lEventCode, &lParam1, &lParam2, 0);
		if (SUCCEEDED(hr))
		{
			// If we have reached the end of the media file, reset to beginning
			if (EC_COMPLETE == lEventCode)
			{
				s_movieIndex++;

				if ( s_strMovies[s_locale][s_movieIndex] != NULL )
				{
					PlayMovie( s_strMovies[s_locale][s_movieIndex] );
				}
			}

			// Free any memory associated with this event
			hr = m_pME->FreeEventParams(lEventCode, lParam1, lParam2);
		}

	/*
		IXMediaXmvPlayer* xmvPlayer;
		XMEDIA_XMV_CREATE_PARAMETERS XmvParams;

		ZeroMemory(&XmvParams, sizeof(XmvParams));
		XmvParams.createType = XMEDIA_CREATE_FROM_FILE;
		XmvParams.createFromFile.szFileName = s_strMovies[s_locale][s_movieIndex];

		// Use the default audio and video streams.
		// If using a wmv file with multiple audio or video streams
		// (such as different audio streams for different languages)
		// the dwAudioStreamId & dwVideoStreamId parameters can be used 
		// to select which audio (or video) stream will be played back

		XmvParams.dwAudioStreamId = XMEDIA_STREAM_ID_USE_DEFAULT;
		XmvParams.dwVideoStreamId = XMEDIA_STREAM_ID_USE_DEFAULT;

		D3DDevice *device = Global.GetDevice();

		HRESULT hr = XMediaCreateXmvPlayer(device, &XmvParams, &xmvPlayer);
		if(SUCCEEDED(hr))
		{
			// Set up a callback for processing input. This callback will be called
			// once per frame.
			hr = xmvPlayer->SetCallback( XMEDIA_NOTIFY_END_OF_FRAME, VideoCallback, xmvPlayer );

			// Play the movie.
			hr = xmvPlayer->Play( 0, NULL );

			// When the movie ends, decrement how many movies we'll try to skip
			s_skipCount = Math::Max( s_skipCount - 1, 0 );

			// Release the movie object
			hr = xmvPlayer->Release();
			xmvPlayer = NULL;
			// Movie playback changes various D3D states, so you should reset the
			// states that you need after movie playback is finished.
			device->SetRenderState(D3DRS_VIEWPORTENABLE, TRUE);
			device->SetRenderState(D3DRS_ZENABLE, TRUE);
			device->SetRenderState(D3DRS_CULLMODE, D3DCULL_CCW);
		}
		else
		{
			ERROR( "Failed to play %s.  That file missing or an invalid format.", XmvParams.createFromFile.szFileName );
		}

		s_movieIndex++;
	*/
	}
}

//

void SplashScreenMode::ForceVideoPaint( HWND hwnd, HDC hdc )
{
	if ( m_pWC )
	{
		m_pWC->RepaintVideo( hwnd, hdc );
	}
}

//