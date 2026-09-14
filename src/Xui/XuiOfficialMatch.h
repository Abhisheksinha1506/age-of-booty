#pragma once

#include "CustomXuiClass.h"

//-----------------------------------------------------------------------------

class XuiOfficialMatch : public CustomXuiClass
{
public: // Public member functions --------------------------------------------

	XuiOfficialMatch();
	virtual ~XuiOfficialMatch();

protected: // Protected member functions --------------------------------------

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandleSelectionChanged( HXUIOBJ hObj, int oldItem, int newItem );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

private: // Private member functions ------------------------------------------

	void InitializeMembers();
	void NavigateBack();

private: // Private member variables ------------------------------------------

	HXUIOBJ m_menu;

	XuiStateObject m_MatchTypeList;

	XuiStateObject m_DescriptionText;
};
