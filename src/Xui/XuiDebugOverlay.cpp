//-----------------------------------------------------------------------------
// Implements out DebugOverlay
//
// DebugOverlay.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiDebugOverlay.h"
#include "Util\DebugChannel.h"

#ifndef RETAIL_BUILD

enum
{
	BytesSentTcp,
	BytesReceivedTcp,
	BytesSentVdp,
	BytesReceivedVdp,

	PacketsSentTcp,
	PacketsReceivedTcp,
	PacketsSentVdp,
	PacketsReceivedVdp,

	NUM_ARRAYS
};

#define NumNetworkBuckets 10
static int s_byteArrays[NUM_ARRAYS][NumNetworkBuckets] = {0};
static float s_ping = 0;

//-----------------------------------------------------------------------------

const int MAX_SEC = 3600;	// 3600 seconds = 1 hour of data
static short s_tcpSent[MAX_SEC] = {0};
static short s_vdpSent[MAX_SEC] = {0};

void ShowNetworkHistroy( short *sent )
{
	int now = (int)Global.GetTime();
	now = Math::Min(now, MAX_SEC);
	for (int i = 0; i < now; i++)
	{
		WARNING( "%d, %d\n", i, sent[i] );
	}
}

VOID CmdVdpHistory( int argc, char* argv[] )
{
	WARNING( "VDP History -----------------\n" );
	ShowNetworkHistroy( s_vdpSent );
}
CONSOLE("VdpHistory", CmdVdpHistory, "Outputs vdp data in csv format");

VOID CmdTcpHistory( int argc, char* argv[] )
{
	WARNING( "TCP History -----------------\n" );
	ShowNetworkHistroy( s_tcpSent );
}
CONSOLE("TcpHistory", CmdTcpHistory, "Outputs vdp data in csv format");

//-----------------------------------------------------------------------------


void DebugNetworkDataSentTcp( int packetSize )
{
	if( packetSize > 0 )
	{
		// estimate tcp overhead
		packetSize = (packetSize + 7) & 0xFFF8;		// Round up to nearest multiple of 8
		packetSize += 56;		// Assume best case of 44 byte tcp header

		int bucket = ((int)(Global.GetTime() * NumNetworkBuckets)) % NumNetworkBuckets;
		s_byteArrays[BytesSentTcp][bucket] += packetSize;
		s_byteArrays[PacketsSentTcp][bucket] += 1;

		int sec = (int)Global.GetTime();
		if (sec < MAX_SEC)
		{
			s_tcpSent[sec] += packetSize;
		}
	}
}

void DebugNetworkDataSentVdp( int packetSize )
{
	if( packetSize > 0 )
	{
		// estimate vdp overhead
		packetSize = (packetSize + 7) & 0xFFF8;		// Round up to nearest multiple of 8
		packetSize += 44;		// Assume best case of 44 byte vdp header

		int bucket = ((int)(Global.GetTime() * NumNetworkBuckets)) % NumNetworkBuckets;
		s_byteArrays[BytesSentVdp][bucket] += packetSize;
		s_byteArrays[PacketsSentVdp][bucket] += 1;

		int sec = (int)Global.GetTime();
		if (sec < MAX_SEC)
		{
			s_vdpSent[sec] += packetSize;
		}
	}
}

void DebugNetworkDataReceivedTcp( int packetSize )
{
	if( packetSize > 0 )
	{
		// estimate tcp overhead
		packetSize = (packetSize + 7) & 0xFFF8;		// Round up to nearest multiple of 8
		packetSize += 56;		// Assume best case of 44 byte tcp header

		int bucket = ((int)(Global.GetTime() * NumNetworkBuckets)) % NumNetworkBuckets;
		s_byteArrays[BytesReceivedTcp][bucket] += packetSize;
		s_byteArrays[PacketsReceivedTcp][bucket] += 1;
	}
}

void DebugNetworkDataReceivedVdp( int packetSize )
{
	if( packetSize > 0 )
	{
		// estimate vdp overhead
		packetSize = (packetSize + 7) & 0xFFF8;		// Round up to nearest multiple of 8
		packetSize += 44;		// Assume best case of 44 byte vdp header

		int bucket = ((int)(Global.GetTime() * NumNetworkBuckets)) % NumNetworkBuckets;
		s_byteArrays[BytesReceivedVdp][bucket] += packetSize;
		s_byteArrays[PacketsReceivedVdp][bucket] += 1;
	}
}

void DebugNetworkPing( float ping )
{
	s_ping = ping;
}

XuiDebugOverlay* XuiDebugOverlay::s_instance = NULL;
XuiDebugOverlay* XuiDebugOverlay::GetInstance()
{
	return s_instance;
}

void XuiDebugOverlay::Printf( const CHAR* strFormat, ... )
{
	XuiDebugOverlay *instance = GetInstance();
	if (instance != NULL)
	{
		CHAR strBuffer[1024];
		va_list arglist;
		va_start( arglist, strFormat );
		vsprintf_s( strBuffer, ARRAYSIZE( strBuffer ), strFormat, arglist );
		va_end( arglist );

		// Display the string
		instance->m_StatusText.SetText( strBuffer );
	}
}

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------
XuiDebugOverlay::XuiDebugOverlay()
:CustomXuiClass(L"DebugOverlay", XUI_CLASS_SCENE)
{
	s_instance = this;
	InitializeMembers();
}


XuiDebugOverlay::~XuiDebugOverlay()
{
	s_instance = NULL;
}

//-----------------------------------------------------------------------------

void XuiDebugOverlay::SetVisible( bool visible )
{
	XuiElementSetShow(m_XuiDebugOverlay, visible);
}

bool XuiDebugOverlay::GetVisible()
{
	return (XuiElementIsShown(m_XuiDebugOverlay) == TRUE);
}

//-----------------------------------------------------------------------------

extern const WCHAR* GetVersionString();

void XuiDebugOverlay::Update()
{
	if( m_FpsText != NULL )
	{
		WCHAR *Fps = Global.GetTimer().GetFrameRate();
		XuiTextElementSetText( m_FpsText, Fps );
	}

	if( m_NetworkTraffic != NULL )
	{
		static int last_bucket;
		int bucket = ((int)(Global.GetTime() * NumNetworkBuckets)) % NumNetworkBuckets;
		if( bucket == (last_bucket + 1) % NumNetworkBuckets )
		{
			for( int i = 0; i < NUM_ARRAYS; i++ )
			{
				s_byteArrays[i][bucket] = 0;
			}
			last_bucket = bucket;
		}
		else if( bucket != last_bucket )
		{
			ZeroMemory( s_byteArrays, sizeof(s_byteArrays) );
		}

		int sum[NUM_ARRAYS] = {0};
		for( int i = 0; i < NumNetworkBuckets; i++ )
		{
			for( int j = 0; j < NUM_ARRAYS; j++ )
			{
				sum[j] += s_byteArrays[j][i];
			}
		}
		PIXAddNamedCounter( (float)(sum[BytesSentTcp]), "Tcp Out" );
		PIXAddNamedCounter( (float)(sum[BytesReceivedTcp]), "Tcp In" );
		PIXAddNamedCounter( (float)(sum[BytesSentVdp]), "Vdp Out" );
		PIXAddNamedCounter( (float)(sum[BytesReceivedVdp]), "Vdp In" );
		WCHAR text[256];
		swprintf_s( text, L"Tcp [%3d/%d-> %3d/%d<-]\nVdp [%3d/%d-> %3d/%d<-]\nping: %dms",
			sum[BytesSentTcp],
			sum[PacketsSentTcp],
			sum[BytesReceivedTcp],
			sum[PacketsReceivedTcp],
			sum[BytesSentVdp],
			sum[PacketsSentVdp],
			sum[BytesReceivedVdp],
			sum[PacketsReceivedVdp],
			(int)(s_ping * 1000.0f) );
		m_NetworkTraffic.SetText( text );
	}
}


HRESULT XuiDebugOverlay::CreateInstance( HXUIOBJ hObj )
{
	// It's expected that there's only one instance
	// of this class in existence at any given time
	assert( m_XuiDebugOverlay == NULL );

	m_XuiDebugOverlay = hObj;
	return S_OK;
}


HRESULT XuiDebugOverlay::DestroyInstance()
{
	InitializeMembers();
	return S_OK;
}


bool XuiDebugOverlay::HandleInit( HXUIOBJ hObj )
{
	XuiClass::ItemRef itemList[] =
	{
		{ &m_FpsText,			"FpsText" },
		{ &m_NetworkTraffic,	"NetworkTraffic" },
		{ &m_StatusText,		"DebugStatusText" },
	};
	Xui.FindChildren(m_XuiDebugOverlay, itemList, countof(itemList));

	return false;	// keep passing Init event to anyone else who cares
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------
void XuiDebugOverlay::InitializeMembers()
{
	m_XuiDebugOverlay = NULL;

	m_FpsText = NULL;
	m_NetworkTraffic = NULL;
}

#endif // RETAIL_BUILD
