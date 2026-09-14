#pragma once

#include "CustomXuiClass.h"

//-----------------------------------------------------------------------------

#define NUM_ENEMY_FLAGS 7

class XuiChooseAdventure : public CustomXuiClass
{
public: // Public member functions --------------------------------------------

	XuiChooseAdventure();
	virtual ~XuiChooseAdventure();

	static bool s_PlayEarnedAnimation;

protected: // Protected member functions --------------------------------------

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj, void* data  );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );
	virtual bool HandleSelectionChanged( HXUIOBJ hObj, int oldItem, int newItem );
	virtual bool HandleRender( HXUIOBJ hObj );

private: // Private member functions ------------------------------------------

	void InitializeMembers();
	void NavigateBack();

	void RefreshMapInfo( bool playAnim );
	void RefreshChallengeInfo( bool playAnim );

private: // Private member variables ------------------------------------------

	HXUIOBJ m_menu;
	HXUIOBJ m_startScreen;

	XuiStateObject	m_ChallengeSpinner;
	XuiStateObject	m_BackButton;

	XuiStateObject	m_EnemyFlag[NUM_ENEMY_FLAGS];
	XuiStateObject	m_EnemyName[NUM_ENEMY_FLAGS];

	XuiStateObject m_miniMap;
	XuiStateObject m_flavorImage;

	PlayerId		m_playerId;
	BYTE			m_user; //controller index

	//testing Colm's new adventure page design
	XuiStateObject m_LastMapTitleScene;
	XuiStateObject m_LastMap;
	XuiStateObject m_LastMapTitle;

	XuiStateObject m_CurrentMap;
	XuiStateObject m_MapName;
	XuiStateObject m_MapNumber;
	XuiStateObject m_ChallengeName;
	XuiStateObject m_Difficulty;

	XuiStateObject m_NextMapTitleScene;
	XuiStateObject m_NextMap;
	XuiStateObject m_NextMapTitle;

	XuiStateObject m_DownLThumbCapture;
	XuiStateObject m_UpLThumbCapture;
	XuiStateObject m_DownDPadCapture;
	XuiStateObject m_UpDPadCapture;

	//XXX
	// add so that the pc user can use the mouse to
	// switch between challenges
	XuiStateObject m_DownArrowButton;
	XuiStateObject m_UpArrowButton;

	//XXX
	// added so that the pc user can use the mouse to
	// switch between difficulty levels for the challenges
	XuiStateObject m_EasyButton;
	XuiStateObject m_MediumButton;
	XuiStateObject m_HardButton;

	XuiStateObject m_StartButton;

	//the currently selected adventure and challenge [persistant]
	static int m_adventure;
	static int m_challenge;
};
