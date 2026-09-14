#pragma once

//#include <xuiapp.h>

typedef int CharacterId;
#define InvalidCharacterId CharacterId(-1)

//-----------------------------------------------------------------------------

class XuiSelectComputerPlayer : public CXuiSceneImpl
{
public:
	XUI_IMPLEMENT_CLASS( XuiSelectComputerPlayer, L"SelectComputerPlayer", XUI_CLASS_SCENE);

public: // Public member functions --------------------------------------------

	XuiSelectComputerPlayer();
	virtual ~XuiSelectComputerPlayer();

	HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);
	HRESULT OnDestroy();
	HRESULT OnNotifyPress(HXUIOBJ hObjSource, BOOL& bHandled);
	HRESULT OnNotifySetFocus(HXUIOBJ hObjSource, XUINotifyFocus *pNotifyFocusData, BOOL& bHandled);
	HRESULT OnKeyDown(XUIMessageInput *pInputData, BOOL& bHandled);

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_DESTROY(OnDestroy)
		XUI_ON_XM_NOTIFY_SET_FOCUS(OnNotifySetFocus)
		XUI_ON_XM_NOTIFY_PRESS(OnNotifyPress)
		XUI_ON_XM_KEYDOWN(OnKeyDown)
	XUI_END_MSG_MAP()

	void SetPlayer( PlayerId pid, bool off );
	void SetCharacter( CharacterId profileId );
	void SetTeam( TeamId teamId );

private: // Private member functions ------------------------------------------

	void NavigateBack();

	// Write the team/profile information back into player manager.
	void SaveCharacter();
	void UpdateSlot();

	// return index (0..7) of FaceButton control or (-1) if none
	int WhichButton( HXUIOBJ obj );

	CharacterId ButtonToCharacter( int buttonIndex )
	{
		if (buttonIndex >= 0 && buttonIndex < countof(m_characterList))
		{
			return m_characterList[ buttonIndex ];
		}
		return InvalidCharacterId;
	}

	int CharacterToButton ( CharacterId id )
	{
		for (unsigned i=0; i<countof(m_characterList); ++i)
		{
			if (m_characterList[i] == id)
			{
				return i;
			}
		}
		return 0; // Off
	}

private: // Private member variables ------------------------------------------

	PlayerId m_viewPlayer;			// which computer player are we viewing?

	TeamId m_teamId;				// currently selected Team
	CharacterId m_characterId;		// currently selected AI profile

	XuiStateObject CharacterName;
	XuiStateObject CharacterDescription;
	XuiImage       CharacterImage;

	XuiImage       TeamPanel;
	XuiImage       CharacterFlagImage;
	XuiImage       CharacterTeamName;

	XuiStateObject FaceButton[8];	// Off, 1-7

	CharacterId m_characterList[8];	// list of characters for each button index

	XuiStateObject	m_backButton;
	XuiStateObject	m_LeftShoulder;
	XuiStateObject	m_RightShoulder;
};
