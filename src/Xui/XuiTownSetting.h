#pragma once

#include "CustomXuiClass.h"

class XuiTownSetting : public CustomXuiClass
{
public:
	XuiTownSetting();
	virtual ~XuiTownSetting();

protected:

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj, void* data );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );
	virtual bool HandleValueChanged( HXUIOBJ hObj, int value );

private:
	void InitializeMembers();
	void SetValues();
	void GetValues();

private:
	HXUIOBJ m_rootObj;

	XuiStateObject m_renameTownButton;
	XuiStateObject m_townUpgradeSlider;
	XuiStateObject m_townUpgradeText;

	TownUpgrade::Enum m_result;

	BuildingFacet *m_buildingFacet;
};