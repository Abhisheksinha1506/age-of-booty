#pragma once

#include "CustomXuiDialog.h"
#include "Modes\MapEditorMode.h"

class XuiEditorQuitDialog : public CustomXuiDialog
{
	DEFINE_CLASS_ID( XuiEditorQuitDialog );
public: // Public member functions --------------------------------------------

	XuiEditorQuitDialog();
	virtual ~XuiEditorQuitDialog();

protected: // Protected member functions --------------------------------------

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj, void* data );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );

private: // Private member functions ------------------------------------------

	void InitializeMembers( );

private: // Private member variables ------------------------------------------
	HXUIOBJ m_rootObj;
	XuiStateObject m_saveButton;
	XuiStateObject m_discardButton;

};
