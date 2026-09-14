#include "stdafx.h"
#include "XuiDescriptionScene.h"

std::stack<XuiStateObject> XuiDescriptionScene::s_descriptionObjectStack;

//-----------------------------------------------------------------------------

XuiDescriptionScene::XuiDescriptionScene()
{
}

HRESULT XuiDescriptionScene::OnInit(XUIMessageInit *pInitData, BOOL &bHandled)
{
	XuiStateObject description = Xui.FindChild( m_hObj, L"DescriptionText" );
	s_descriptionObjectStack.push( description );
	return S_OK;
}

HRESULT XuiDescriptionScene::OnDestroy(void)
{
	s_descriptionObjectStack.pop();
	return S_OK;
}

//-----------------------------------------------------------------------------
// XuiDescription
//-----------------------------------------------------------------------------

#include "Util\Timing.h"

const int MaxDescriptionText = 512;

XuiDescription* XuiDescription::FromObject(HXUIOBJ hObj)
{
	void *ptr = NULL;
	XuiElementGetUserData(hObj, &ptr);
	return (XuiDescription*)ptr;
}

HRESULT XuiDescription::OnInit(XUIMessageInit *pInitData, BOOL& bHandled)
{
	XuiElementSetUserData( m_hObj, this );

	m_descriptionText = Xui.FindChild( m_hObj, L"DescriptionText" );

	Functor<XuiDescription> func( this, &XuiDescription::OnUpdate );
	Timing.PerFrame.Request( func );

	m_lastFocus = NULL;

	return S_OK;
}

HRESULT XuiDescription::OnDestroy()
{
	Functor<XuiDescription> func( this, &XuiDescription::OnUpdate );
	Timing.PerFrame.Cancel( func );

	return S_OK;
}

void XuiDescription::OnUpdate()
{
	HXUIOBJ focus = XuiElementGetUserFocus( XUSER_INDEX_ANY );

	// Always NULL when a specific user has focus... so check individuals?
	if (focus == NULL)
	{
		for (unsigned u=0; u<XUSER_MAX_COUNT; ++u)
		{
			focus = XuiElementGetUserFocus( u );
			if (focus != NULL)
				break;
		}
	}

	if (focus != m_lastFocus)
	{
		XuiObjectDescriptionMap::iterator it = m_descriptions.find( focus );
		if (it != m_descriptions.end())
		{
			DWORD description_id = it->second;
			if ( description_id != INVALID_STRING_ID )
			{
				WCHAR textBuffer[ MaxDescriptionText ];
				InterfaceStringBuildFromId(textBuffer, countof(textBuffer), description_id);
				m_descriptionText.SetText(textBuffer);
			}
		}
		else
		{
			m_descriptionText.SetText( L"" );
		}
		m_lastFocus = focus;
	}
}