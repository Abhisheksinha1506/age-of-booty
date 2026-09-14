#pragma once

#include "CustomXuiClass.h"

#define kTitleSafeSceneClassName		L"TitleSafeArea"

//-----------------------------------------------------------------------------

struct XuiBounds
{
	D3DXVECTOR3 pos;
	float width;
	float height;
	void UpdateElement( HXUIOBJ obj);
	HRESULT ReadFromElement( HXUIOBJ obj );
};

//-----------------------------------------------------------------------------

class XuiTitleSafeArea : public CustomXuiClass
{
public: // Public member functions --------------------------------------------
	XuiTitleSafeArea();
	virtual ~XuiTitleSafeArea();

	void Signal( BaseSignal &sig );
	static void UseCustomTitleSafeArea( bool use_custom );

protected: // Protected member functions --------------------------------------
	virtual bool HandleInit( HXUIOBJ hObj );
	virtual void HandleDestroy( HXUIOBJ hObj );

	void RecomputeTitleSafeValues();

private: // Private member variables ------------------------------------------
	typedef std::vector<HXUIOBJ> List;
	List m_titleSafeAreas;

	static bool s_useCustomTitleSafeArea;
};
