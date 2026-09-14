#pragma once

#include <stack>
//#include <xuiapp.h>

class XuiDescriptionScene : public CXuiSceneImpl
{
protected:
	static std::stack<XuiStateObject> s_descriptionObjectStack;

public:
	XUI_IMPLEMENT_CLASS(XuiDescriptionScene, L"DescriptionScene", XUI_CLASS_SCENE);

	XuiDescriptionScene();

	static void UpdateDescription( HXUIOBJ focusedObject );
	HRESULT OnInit(XUIMessageInit *pInitData, BOOL &bHandled);
	HRESULT OnDestroy(void);

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_DESTROY(OnDestroy)
	XUI_END_MSG_MAP()
};


//-----------------------------------------------------------------------------
// New version is simpler to implement fixed layouts.
//-----------------------------------------------------------------------------

class XuiDescription : public CXuiSceneImpl
{
public:

	XUI_IMPLEMENT_CLASS(XuiDescription, L"XuiDescription", XUI_CLASS_SCENE);

	static XuiDescription* FromObject( HXUIOBJ hObj );

	XuiObjectDescriptionMap* GetDescriptions()
	{
		return &m_descriptions;
	}

protected:

	HRESULT OnInit(XUIMessageInit *pInitData, BOOL &bHandled);
	HRESULT OnDestroy(void);

	XUI_BEGIN_MSG_MAP()
		XUI_ON_XM_INIT(OnInit)
		XUI_ON_XM_DESTROY(OnDestroy)
	XUI_END_MSG_MAP()

	void __fastcall OnUpdate();

protected:

	HXUIOBJ m_lastFocus;
	XuiStateObject m_descriptionText;
	XuiObjectDescriptionMap m_descriptions;

};
