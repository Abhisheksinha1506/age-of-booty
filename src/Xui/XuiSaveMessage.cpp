//-----------------------------------------------------------------------------
// Draws a notification that something is being saved
//
// SavingMessage.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiSaveMessage.h"

#define SaveDisplayTime 1.0f		// how long to show message
#define SaveDisplaySpacing 3.0f		// minimum delay between message

float XuiSaveMessage::m_saveStartedSignalTime = 0.0f;
HXUIOBJ XuiSaveMessage::m_instance = NULL;

//-----------------------------------------------------------------------------

void XuiSaveMessage::SignalSaveStarted()
{
	float now = Global.GetTime();
	if( (m_instance == NULL) &&
		(now > m_saveStartedSignalTime + SaveDisplaySpacing) )
	{
		m_saveStartedSignalTime = Global.GetTime();
		m_instance = Xui.SceneCreate( "SaveMessage.xur", PlayerId::Invalid, NULL );
		XuiSceneNavigateFirst( Xui.GetCanvas(), m_instance, XUSER_INDEX_NONE );
	}
}

//-----------------------------------------------------------------------------

XuiSaveMessage::XuiSaveMessage()
{
}

XuiSaveMessage::~XuiSaveMessage()
{
}

HRESULT XuiSaveMessage::OnInit(XUIMessageInit *pInitData, BOOL &bHandled)
{
	Functor<XuiSaveMessage> update_func(this, &XuiSaveMessage::OnUpdate);
	Timing.PerFrame.Request( update_func );

	return S_OK;
}

HRESULT XuiSaveMessage::OnDestroy(void)
{
	Functor<XuiSaveMessage> update_func(this, &XuiSaveMessage::OnUpdate);
	Timing.PerFrame.Cancel( update_func );

	m_instance = NULL;

	return S_OK;
}

void XuiSaveMessage::OnUpdate()
{
	ASSERT( m_instance != NULL );
	if( Global.GetTime() > m_saveStartedSignalTime + SaveDisplayTime )
	{
		XuiDestroyObject( m_instance );
		ASSERT( m_instance == NULL );
	}
}
