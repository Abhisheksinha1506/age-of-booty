#pragma once

#include "CustomXuiClass.h"


class XuiDebugOverlay : public CustomXuiClass
{
public: // Public member functions --------------------------------------------
	XuiDebugOverlay();
	virtual ~XuiDebugOverlay();

	void Update();
	void SetVisible( bool visible );
	bool GetVisible();

	static XuiDebugOverlay* GetInstance();
	static void Printf( const CHAR* strFormat, ... );

protected: // Protected member functions --------------------------------------
	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual HRESULT DestroyInstance();
	virtual bool HandleInit( HXUIOBJ hObj );

private: // Private member functions ------------------------------------------
	void InitializeMembers();

private: // Private member variables ------------------------------------------
	HXUIOBJ m_XuiDebugOverlay;

	XuiStateObject m_FpsText;
	XuiStateObject m_NetworkTraffic;
	XuiStateObject m_StatusText;

	static XuiDebugOverlay *s_instance;
};
