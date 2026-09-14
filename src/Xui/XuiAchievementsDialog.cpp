#include "stdafx.h"

//

#include "XuiAchievementsDialog.h"
#include "Player/Achievements.h"

//

XuiAchievementsDialog::XuiAchievementsDialog() : CustomXuiDialog( L"XuiAchievementsDialog", XUI_CLASS_SCENE )
{
}

//

XuiAchievementsDialog::~XuiAchievementsDialog()
{
}

//

HRESULT XuiAchievementsDialog::CreateInstance( HXUIOBJ hObj )
{
	return S_OK;
}

//

bool XuiAchievementsDialog::HandleInit( HXUIOBJ hObj )
{
	XuiClass::ItemRef items[] = 
	{
		{ &m_AchievementList, "AchievementList" },
	};
	
	Xui.FindChildren( hObj, items, countof(items) );

	return false;
}

//

void XuiAchievementsDialog::HandleDestroy( HXUIOBJ hObj )
{
}

//

bool XuiAchievementsDialog::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	bool result = false;

	if ( hObj == m_AchievementList )
	{
		result = true;
	}

	return result;
}

HRESULT XuiAchievementsDialog::AchievementList::OnInit(XUIMessageInit *pInitData, BOOL& bHandled)
{
	for ( int i = 0; i < Achievement::MAX; i++ )
	{
		wchar_t str[256];
		swprintf( str, L"achievement %d", i );
		m_TextItems.push_back( str );

		swprintf( str, L"Achievement_%02d.png", i+1 );
		m_imagePath.push_back( str );
	}

	XUserReadAchievements( m_achievements, Achievement::MAX, 0 );

	return S_OK;
}

HRESULT XuiAchievementsDialog::AchievementList::OnDestroy()
{
	return S_OK;
}

// These get called every frame
HRESULT XuiAchievementsDialog::AchievementList::OnGetSourceDataText(XUIMessageGetSourceText *pGetSourceTextData, BOOL& bHandled)
{
	pGetSourceTextData->szText = m_TextItems[pGetSourceTextData->iItem].c_str();
	return S_OK;
}

HRESULT XuiAchievementsDialog::AchievementList::OnGetSourceDataImage(XUIMessageGetSourceImage *pGetSourceImageData, BOOL& bHandled)
{
	if ( m_achievements[pGetSourceImageData->iItem] )
	{
		pGetSourceImageData->szPath = m_imagePath[pGetSourceImageData->iItem].c_str();
	}
	else
	{
		pGetSourceImageData->szPath = NULL;
	}
	return S_OK;
}

HRESULT XuiAchievementsDialog::AchievementList::OnGetItemCountAll(XUIMessageGetItemCount *pGetItemCountData, BOOL& bHandled)
{
	pGetItemCountData->cItems = m_TextItems.size();
	return S_OK;
}
