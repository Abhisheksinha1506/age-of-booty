#pragma once

#include "CustomXuiClass.h"

//-----------------------------------------------------------------------------

class XuiTitleMenu : public CustomXuiClass
{
public: // Public member functions --------------------------------------------
	XuiTitleMenu();
	virtual ~XuiTitleMenu();

	// Singleton
	static XuiTitleMenu* Instance;

	HXUIOBJ GetHandle()
	{
		return m_XuiTitleMenu;
	}

protected: // Protected member functions --------------------------------------

	virtual bool HandleInit( HXUIOBJ hObj );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

	// Called when child xui objects gain and lose focus
	virtual bool HandleSetFocus( HXUIOBJ hObj );
	virtual bool HandleLoseFocus( HXUIOBJ hObj );
	
	void __fastcall HandleDialog( XuiDialogReturnStruct& input );

	// Called when TitleMenu gains focus
	virtual bool OnSetFocus(XUIMessageSetFocus* msg);

	void __fastcall ShowNetworkMenu(XuiDialogReturnStruct &returnData);
	void __fastcall EnterSinglePlayer(XuiDialogReturnStruct &returnData);
	void __fastcall EnterMapEditor(XuiDialogReturnStruct &returnData);

	bool Navigate(const char* xui_file, BYTE userIndex, void* initData, bool stayVisible);
	void ShowSignIn( BYTE user, XuiDialogCallback callback );
	void ShowEula( BYTE user, XuiDialogCallback callback );
	void __fastcall ShowLeaderboards(XuiDialogReturnStruct& returnData);
	void __fastcall ShowAchievements(XuiDialogReturnStruct &returnData);
	void __fastcall ShowBuddies(XuiDialogReturnStruct &returnData);
	void __fastcall ShowDownloads( XuiDialogReturnStruct& returnData );
	void __fastcall ShowBuyGame(XuiDialogReturnStruct& returnData);

private: // Private member functions ------------------------------------------

	void InitializeMembers();
	void FindChildXuiObjects( HXUIOBJ node );

	void RestoreFocus();

	bool TryShowNetworkMenu(BYTE user);
	bool TryEnterSinglePlayer(BYTE user);
	bool TryEnterMapEditor(BYTE user);
	void __fastcall TryShowMapEditorEula(XuiDialogReturnStruct &returnData);
	bool TryShowLeaderboard(BYTE user);
	bool TryShowAchievements(BYTE user);
	bool TryShowBuddies(BYTE user);
	bool TryDownloadContent(BYTE user);
	bool TryBuyGame(BYTE user);

	// useful for NavigateBack behavior
	bool SetDefaultFocus( HXUIOBJ button );
	
	void __fastcall OnUpdate(void);
	
	BaseFunctor0 UpdateFunctor()
	{
		return Functor<XuiTitleMenu>(this,&XuiTitleMenu::OnUpdate);
	}

private: // Private member variables ------------------------------------------

	HXUIOBJ m_XuiTitleMenu;
	HXUIOBJ m_AchievementsDialog;

	XuiStateObject m_SinglePlayerButton;
	XuiStateObject m_MultiplayerButton;
	XuiStateObject m_MapEditorButton;
	XuiStateObject m_LeaderboardButton;
	XuiStateObject m_BuddiesButton;
	XuiStateObject m_OptionsButton;
	XuiStateObject m_DownloadButton;
	XuiStateObject m_BuyFullVersionButton;
	XuiStateObject m_ReturnToArcadeButton;
	XuiStateObject m_SignoutButton;

	// (Y) friends button detects un-focused input
	XuiStateObject m_FriendsButton;

	// display panel for time remaining for Trial Version
	XuiStateObject m_TrialInfo;
	
	XuiStateObject m_DescriptionText;
	XuiStateObject m_MessageOfTheDay;
	XuiStateObject m_MessageOfTheDayText;

	XuiStateObject m_VersionText;
};

inline HXUIOBJ GetTitleMenu()
{
	if (XuiTitleMenu::Instance != NULL)
	{
		return XuiTitleMenu::Instance->GetHandle();
	}
	return NULL;
}
