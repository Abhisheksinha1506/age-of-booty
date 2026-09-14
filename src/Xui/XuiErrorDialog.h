#pragma once
#ifndef __XUI_ERROR_DIALOG_H__
#define __XUI_ERROR_DIALOG_H__

/*
XuiErrorDialog.h
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Friday February 08, 2008 7:25pm Stefan S.

*/

/* ---------- headers */

#include "Xui\CustomXuiDialog.h"

/* ---------- constants */

#define ALERT_DIALOG_XUI_RESOURCE_NAME			"AlertDialog.xur"
#define ALERT_DIALOG_XUI_SCENE_OBJECT_NAME		"AlertDialog"

/* ---------- structures */

class XuiAlertDialog : public CustomXuiDialog
{
	// data
	private:
		// this is the data needed to repost an error, should our UI get
		// forcibly disposed of by the rest of our UI system
		XuiAlertDialogInputStruct m_invocation;
	
	// CustomXuiDialog
	DEFINE_CLASS_ID(XuiAlertDialog);
	
	// methods
	public:
		XuiAlertDialog(void);
		virtual ~XuiAlertDialog(void);

	protected:
		virtual HRESULT CreateInstance(HXUIOBJ hObj);
		virtual bool HandleInit(HXUIOBJ hObj, void *data);
		virtual void HandleDestroy( HXUIOBJ hObj );
		virtual bool HandlePress(HXUIOBJ hObj, BYTE controllerIndex);
};

#endif //__XUI_ERROR_DIALOG_H__
