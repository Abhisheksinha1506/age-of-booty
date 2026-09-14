#pragma once

#include "CustomXuiClass.h"

class XuiChooseTownName : public CustomXuiClass
{
public:
	XuiChooseTownName();
	virtual ~XuiChooseTownName();
	
	class TownNameList: public CustomXuiClass
	{
	public:
		TownNameList();
		virtual ~TownNameList();

		virtual bool HandleGetSourceText( int iItem, LPCWSTR *outText );
		virtual bool HandleGetItemCount( XUI_ITEMCOUNT countType, int *outCount );

		void UpdateList();
	private:
		int m_numNames;
	};

protected:

	virtual bool HandleInit( HXUIOBJ hObj, void* data );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

private:

	void InitializeMembers( );
	void NavigateBack( BYTE userIndex );

private:

	HXUIOBJ m_rootObj;

	TownNameList *m_townNameList;

	XuiStateObject m_townNameListObj;
	XuiStateObject m_backButtonText;

	BuildingFacet *m_buildingFacet;
};