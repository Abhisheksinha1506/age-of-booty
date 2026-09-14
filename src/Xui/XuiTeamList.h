#pragma once
#ifndef __XUI_TEAM_LIST_H__
#define __XUI_TEAM_LIST_H__

/*
XuiTeamList.h
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Tuesday February 05, 2008 3:28pm Stefan S.

*/

/* ---------- headers */

//#include <xuiapp.h> // CXuiListImpl

/* ---------- constants */

#define kTeamListClassName			L"TeamList"

/* ---------- structures */

class XuiTeamListBase : public CXuiListImpl
{
	// data
	protected:
		bool mOperateAsSpinner;
	
	// methods
	public:
		XuiTeamListBase();
		XuiTeamListBase(bool operateAsSpinner);
		virtual ~XuiTeamListBase();
		HRESULT OnNotifyPress(HXUIOBJ hObj, BOOL &bHandled);
		// These get called every frame
		HRESULT OnGetItemCountAll(XUIMessageGetItemCount *pGetItemCountData, BOOL &bHandled);
		HRESULT OnGetSourceDataText(XUIMessageGetSourceText *pGetSourceTextData, BOOL &bHandled);
		HRESULT OnGetSourceDataImage(XUIMessageGetSourceImage *pGetSourceImageData, BOOL &bHandled);
		HRESULT OnSelectChanged(HXUIOBJ hObjSource, XUINotifySelChanged *pData, BOOL &bHandled);

		static void RegisterControls(void);
};

class XuiTeamList : public XuiTeamListBase
{
	// methods
	public:
		XuiTeamList();
	
	// Xui implementation
	public:
		XUI_IMPLEMENT_CLASS(XuiTeamList, kTeamListClassName, XUI_CLASS_LIST);

		XUI_BEGIN_MSG_MAP()
			XUI_ON_XM_NOTIFY_PRESS(OnNotifyPress)
			XUI_ON_XM_GET_ITEMCOUNT_ALL(OnGetItemCountAll)
			XUI_ON_XM_GET_SOURCE_TEXT(OnGetSourceDataText)
			XUI_ON_XM_GET_SOURCE_IMAGE(OnGetSourceDataImage)
			XUI_ON_XM_NOTIFY_SELCHANGED(OnSelectChanged)
		XUI_END_MSG_MAP()
};

#endif //__XUI_TEAM_LIST_H__
