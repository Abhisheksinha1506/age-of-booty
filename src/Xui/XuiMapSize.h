#pragma once

#include "CustomXuiClass.h"

class XuiMapSize : public CustomXuiClass
{
public:
	XuiMapSize();
	virtual ~XuiMapSize();

	// close this dialog if it is open
	static void Close();

protected:
	
	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );
	virtual bool HandleValueChanged( HXUIOBJ hObj, int value );

private:
	void InitializeMembers();
	void SetValues();
	void GetValues();

private:
	static HXUIOBJ m_XuiMapSize;

	XuiStateObject m_mapWidth;
	XuiStateObject m_mapHeight;
	XuiStateObject m_backButton;
};

