#pragma once

#include "CustomXuiDialog.h"
#include "UI\Input.h"

class XuiCensoredDialog : public CustomXuiDialog
{
	DEFINE_CLASS_ID( XuiCensoredDialog );
public: // Public member functions --------------------------------------------

	XuiCensoredDialog();
	virtual ~XuiCensoredDialog();

protected: // Protected member functions --------------------------------------

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj, void* data );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

private: // Private member functions ------------------------------------------

	void InitializeMembers( );

private: // Private member variables ------------------------------------------
	HXUIOBJ m_rootObj;
	XuiStateObject m_renameMapButton;
	XuiStateObject m_continueButton;
};

