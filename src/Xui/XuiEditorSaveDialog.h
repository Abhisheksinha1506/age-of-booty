#pragma once

#include "CustomXuiDialog.h"
#include "Modes\MapEditorMode.h"

class XuiEditorSaveDialog : public CustomXuiDialog
{
	DEFINE_CLASS_ID( XuiEditorSaveDialog );
public: // Public member functions --------------------------------------------

	XuiEditorSaveDialog();
	virtual ~XuiEditorSaveDialog();

protected: // Protected member functions --------------------------------------

	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj, void* data );
	virtual void HandleDestroy( HXUIOBJ hObj );
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );
	virtual bool HandleKeyDown( BYTE userIndex, DWORD keyCode );

private: // Private member functions ------------------------------------------

	void InitializeMembers( );

private: // Private member variables ------------------------------------------
	HXUIOBJ m_rootObj;
	XuiStateObject m_saveButton;
	XuiStateObject m_discardButton;
	XuiStateObject m_saveGameNameEditBox;

};
