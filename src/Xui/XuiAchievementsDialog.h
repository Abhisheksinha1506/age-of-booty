#pragma once

//

#include "CustomXuiDialog.h"

//

class XuiAchievementsDialog : public CustomXuiDialog
{
	DEFINE_CLASS_ID( XuiAchievementsDialog );

public:
	XuiAchievementsDialog();
	~XuiAchievementsDialog();

	static void RegisterControls()
	{
		AchievementList::Register();
	}


	class AchievementList : public CXuiListImpl
	{
	public:

	    XUI_IMPLEMENT_CLASS(AchievementList, L"AchievementList", XUI_CLASS_LIST);

		XUI_BEGIN_MSG_MAP()
			XUI_ON_XM_INIT(OnInit)
			XUI_ON_XM_DESTROY(OnDestroy);
			XUI_ON_XM_GET_SOURCE_TEXT(OnGetSourceDataText)
			XUI_ON_XM_GET_ITEMCOUNT_ALL(OnGetItemCountAll)
			XUI_ON_XM_GET_SOURCE_IMAGE(OnGetSourceDataImage)
		XUI_END_MSG_MAP()

	protected:

		std::vector< std::wstring >	m_TextItems;
		std::vector< std::wstring > m_imagePath;
		int m_achievements[Achievement::MAX];

		HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);
		HRESULT OnDestroy();

		// These get called every frame
		HRESULT OnGetSourceDataText(XUIMessageGetSourceText *pGetSourceTextData, BOOL& bHandled);
		HRESULT OnGetSourceDataImage(XUIMessageGetSourceImage *pGetSourceTextData, BOOL& bHandled);
		HRESULT OnGetItemCountAll(XUIMessageGetItemCount *pGetItemCountData, BOOL& bHandled);
	};

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

private: // Private member functions ------------------------------------------

	void InitializeMembers();

private: // Private member variables ------------------------------------------

	HXUIOBJ m_menu;
	XuiStateObject m_AchievementList;

};


//