#pragma once
#include "GameMode.h"
#include <dshow.h>


class SplashScreenMode : public GameMode
{
	DEFINE_CLASS_ID(SplashScreenMode)

public:
	SplashScreenMode();
	virtual ~SplashScreenMode();

	virtual void Begin();
	virtual void End();

	virtual void Update();
	virtual void DrawWorld();

	virtual void DrawFull();

	void ForceVideoPaint( HWND hwnd, HDC hdc );

protected:

	IGraphBuilder*			m_pGB;		// GraphBuilder
	IMediaControl*			m_pMC;		// Media Control
	IMediaEventEx*			m_pME;		// Media Event
	IMediaSeeking*			m_pMP;		// Media Position
	IBasicAudio*			m_pAudio;
	IBaseFilter*			m_pVMR;
	IVMRWindowlessControl*  m_pWC;
	IBaseFilter*			m_pMovieSource;
	
	void PlayMovie( const char * fileName );

	void BuildGraph( void );
	void CloseGraph( void );
};
