#pragma once

#include "CustomXuiClass.h"

//-----------------------------------------------------------------------------

class XuiGameOver : public CustomXuiClass
{
public: // Public member functions --------------------------------------------

	XuiGameOver();
	virtual ~XuiGameOver();

	static XuiGameOver * GetSingleton() {return s_GameOverInst;};

	void Update();

protected: // Protected member functions --------------------------------------

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj, void* data  );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandleRender( HXUIOBJ hObj );

private: // Private member functions ------------------------------------------

	void InitializeMembers();

private: // Private member variables ------------------------------------------

	HXUIOBJ m_menu;

	XuiStateObject m_winnerText;
	XuiStateObject m_winnerImage;
	XuiStateObject m_scoreList;
	XuiStateObject m_gameOverScene;
	XuiStateObject m_mainExitScene;

	float m_endTimer;
	bool m_bForceQuit;
	bool m_bNeedToFade;

	static XuiGameOver * s_GameOverInst;
};
