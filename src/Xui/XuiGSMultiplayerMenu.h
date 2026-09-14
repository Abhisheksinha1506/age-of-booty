#pragma once

//

#include "CustomXuiClass.h"

//


class GSGameList : public CXuiListImpl
{
public:

	XUI_IMPLEMENT_CLASS( GSGameList, L"GSGameList", XUI_CLASS_LIST );
	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_GET_SOURCE_TEXT(OnGetSourceDataText)
		XUI_ON_XM_GET_ITEMCOUNT_ALL(OnGetItemCountAll)
		XUI_ON_XM_NOTIFY_PRESS_EX(OnNotifyPressEx)
	XUI_END_MSG_MAP()

protected:

	virtual HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);
	virtual HRESULT OnNotifyPressEx(HXUIOBJ hObj, XUINotifyPress *msg, BOOL &bHandled);
	virtual HRESULT OnGetSourceDataText(XUIMessageGetSourceText *pGetSourceTextData, BOOL &bHandled);
	virtual HRESULT OnGetItemCountAll(XUIMessageGetItemCount *pGetItemCountData, BOOL &bHandled);

};

//

class GSPlayerList : public CXuiListImpl
{
public:

	XUI_IMPLEMENT_CLASS( GSPlayerList, L"GSPlayerList", XUI_CLASS_LIST );
	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_GET_SOURCE_TEXT(OnGetSourceDataText)
		XUI_ON_XM_GET_ITEMCOUNT_ALL(OnGetItemCountAll)
		XUI_ON_XM_NOTIFY_PRESS_EX(OnNotifyPressEx);
	XUI_END_MSG_MAP()

protected:

	virtual HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);
	virtual HRESULT OnNotifyPressEx(HXUIOBJ hObj, XUINotifyPress *msg, BOOL &bHandled);
	virtual HRESULT OnGetSourceDataText(XUIMessageGetSourceText *pGetSourceTextData, BOOL &bHandled);
	virtual HRESULT OnGetItemCountAll(XUIMessageGetItemCount *pGetItemCountData, BOOL &bHandled);

};

//

class XuiGSMultiplayerMenu : public CustomXuiClass
{
public:

	XuiGSMultiplayerMenu(void);
	virtual ~XuiGSMultiplayerMenu(void);

	static void RegisterControls( void );
	void Update( void );

	bool XuiGSMultiplayerMenu::StartGame( void );

protected:

	virtual HRESULT CreateInstance( HXUIOBJ obj );
	virtual bool HandleInit( HXUIOBJ obj );
	virtual void HandleDestroy( void );
	virtual bool HandleKeyDown(BYTE userIndex, DWORD keyCode);
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

private:
	void InitializeMembers( void );
	void NavigateBack( void );

	GSGameList		mGameList;
	GSPlayerList	mPlayerList;

	HXUIOBJ			m_menu;
	XuiStateObject	m_HostLANGameButton;
	XuiStateObject	m_HostNetGameButton;
	XuiStateObject	m_FindGameButton;
	XuiStateObject	m_StartGameButton;
	XuiStateObject	m_GameList;
	XuiStateObject	m_PlayerList;


};