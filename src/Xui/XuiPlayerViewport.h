#pragma once

#include "CustomXuiClass.h"

typedef std::map<HXUIOBJ, HXUIOBJ> XuiObjectMap;

class XuiPlayerViewport : public CustomXuiClass
{
public: // Public member functions --------------------------------------------
	XuiPlayerViewport();
	virtual ~XuiPlayerViewport();

	void Signal( BaseSignal &sig );

protected: // Protected member functions --------------------------------------
	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual HRESULT DestroyInstance();
	virtual bool HandleInit( HXUIOBJ hObj );

private: // Private member variables ------------------------------------------
	XuiObjectMap m_PlayerViewports;
};
