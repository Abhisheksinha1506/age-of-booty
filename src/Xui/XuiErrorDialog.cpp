/*
XuiErrorDialog.cpp
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Friday February 08, 2008 7:27pm Stefan S.

*/

/* ---------- headers */

#include "stdafx.h"

#include "Xui\XuiErrorDialog.h"
#include "Xui\CustomXuiDialog.h"
#include "Util\LicenseManager.h"

/* ---------- constants */

static const LPCWSTR kXuiAlertDialogClassName= L"XuiAlertDialog";

static const char *kOKButtonName= "OKButton";
static const char *kCancelButtonName= "CancelButton";
static const char *kIgnoreButtonName= "IgnoreButton";
static const char *kMessageTextName= "MessageText";
static const char *kTitleTextName= "Title";
static const char *kXuiBackButtonName= "XuiBackButton";

static const long kMaximumInterfaceTextSize = 1024;

// List of active alert dialogs
static std::vector< HXUIOBJ > s_activeAlerts;

//-----------------------------------------------------------------------------
// XuiAlertDialog
//-----------------------------------------------------------------------------

XuiAlertDialog::XuiAlertDialog(
	void) :
		CustomXuiDialog(kXuiAlertDialogClassName, XUI_CLASS_SCENE),
		m_invocation()
{
	return;
}

XuiAlertDialog::~XuiAlertDialog(
	void)
{
	return;
}

HRESULT XuiAlertDialog::CreateInstance(
	HXUIOBJ hObj)
{
	return S_OK;
}

bool XuiAlertDialog::HandleInit(
	HXUIOBJ hObj,
	void *data)
{
	// clear return data
	m_retValue.m_resultEnum= XuiDialogReturnStruct::DIALOG_RESULT_UNKNOWN;
	
	// pass input data to base class
	GetInputData(data);
	
	m_invocation= *(static_cast<XuiAlertDialogInputStruct *>(data));
	
	XuiStateObject okButton= NULL;
	XuiStateObject cancelButton= NULL;
	XuiStateObject messageText= NULL;
	XuiStateObject titleText= NULL;
	XuiClass::ItemRef items[] = 
	{
		{&okButton, kOKButtonName},
		{&cancelButton, kCancelButtonName},
		{&messageText, kMessageTextName},
		{&titleText, kTitleTextName},
	};
	WCHAR textBuffer[kMaximumInterfaceTextSize];
	HRESULT hr;
	
	Xui.FindChildren(hObj, items, countof(items));
	
	// trial version dialogs have different default settings
	if (m_invocation.style==AlertDialogStyle::TrialVersionBlocked)
	{
		if (m_invocation.customOKButtonStringId==DEFAULT_BUTTON_LABEL_STRING_ID)
		{
			m_invocation.customOKButtonStringId= IDS_TRIAL_VERSION_BUY_NOW_BUTTON_LABEL;
		}
		if (m_invocation.customCancelButtonStringId==DEFAULT_BUTTON_LABEL_STRING_ID)
		{
			m_invocation.customCancelButtonStringId= IDS_TRIAL_VERSION_NO_THANKS_BUTTON_LABEL;
		}
		if (m_invocation.titleStringId==DEFAULT_ALERT_TITLE_STRING_ID)
		{
			m_invocation.titleStringId= IDS_ALERT_FEATURE_BLOCKED_IN_TRIAL_VERSION_TITLE;
		}
	}
	
	// set button text as required
	if (m_invocation.customOKButtonStringId!=DEFAULT_BUTTON_LABEL_STRING_ID)
	{
		InterfaceStringBuildFromId(textBuffer, countof(textBuffer), m_invocation.customOKButtonStringId);
		okButton.SetText(textBuffer);
	}
	if (m_invocation.customCancelButtonStringId!=DEFAULT_BUTTON_LABEL_STRING_ID)
	{
		InterfaceStringBuildFromId(textBuffer, countof(textBuffer), m_invocation.customCancelButtonStringId);
		cancelButton.SetText(textBuffer);
	}
	
	// set title string as required
	if (m_invocation.titleStringId!=DEFAULT_ALERT_TITLE_STRING_ID)
	{
		InterfaceStringBuildFromId(textBuffer, countof(textBuffer), m_invocation.titleStringId);
		titleText.SetText(textBuffer);
	}
	
	// adjust for dialog style
	switch (m_invocation.style)
	{
		case AlertDialogStyle::OK:
		{
			// hide cancel button
			cancelButton.SetVisible(false);
			// focus goes to OK button
			hr= XuiElementSetFocus(okButton);
			break;
		}
		case AlertDialogStyle::OKCancel:
		{
			// focus goes to Cancel button
			hr= XuiElementSetFocus(cancelButton);
			break;
		}
		case AlertDialogStyle::TrialVersionBlocked:
		{
			// focus goes to OK (Buy Now!) button
			hr= XuiElementSetFocus(okButton);
			break;
		}
	}
	
	if ( !m_invocation.errorMessageOverride.empty() )
	{
		messageText.SetText( m_invocation.errorMessageOverride.c_str() );
	}
	else
	{
		// set message text
		InterfaceStringBuildFromId(textBuffer, countof(textBuffer), m_invocation.errorMessageId);
		messageText.SetText(textBuffer);
	}
	
	Xui.LockInput( XUSER_INDEX_ANY, hObj );

	return false; //pass the init on to whoever is interested
}

void XuiAlertDialog::HandleDestroy(
	HXUIOBJ hObj)
{
	Xui.UnlockInput( XUSER_INDEX_ANY, hObj );

	//###stefan $HACK $TODO our UI system doesn't handle persisting UI in a nice way
	// see also the notes inside of XuiClass::HandleQueuedAlerts()
	// if we are getting disposed of without user interaction, we need to re-post a copy of ourself
	if (m_retValue.m_resultEnum==XuiDialogReturnStruct::DIALOG_RESULT_UNKNOWN)
	{
		XuiDialogInputStruct nullCallbackInput;
		
		// whoever invoked us is gone now, so don't call back into them
		m_invocation.m_callback= nullCallbackInput.m_callback;
		DisplayAlertDialog(
			m_invocation.controllerIndex,
			NULL, //HXUIOBJ hCallingObj, - whoever invoked us is gone now
			m_invocation.style,
			m_invocation.errorMessageId,
			m_invocation.titleStringId,
			&m_invocation,
			m_invocation.customOKButtonStringId,
			m_invocation.customCancelButtonStringId);
	}
	else // send result data to our caller if they requested it
	{
		SendReturnData();
	}
	
	return;
}

bool XuiAlertDialog::HandlePress(
	HXUIOBJ hObj,
	BYTE controllerIndex)
{
	LPCWSTR pszId;
	HRESULT hr;
	
	hr= XuiElementGetId(hObj, &pszId);
	if (SUCCEEDED(hr))
	{
		String<64> okButtonName(kOKButtonName);
		String<64> cancelButtonName(kCancelButtonName);
		String<64> ignoreButtonName(kIgnoreButtonName);
		String<64> xuiBackButtonName(kXuiBackButtonName);
		String<64> objectName(pszId);
		
		if (objectName==okButtonName)
		{
			m_retValue.m_resultEnum= XuiDialogReturnStruct::DIALOG_RESULT_OK;
			
			// if this is a trial-version-blocked dialog & the user selected "buy now",
			// send them to the Xbox Live marketplace UI
			if (m_invocation.style==AlertDialogStyle::TrialVersionBlocked)
			{
				LicenseManager.ShowMarketplacePurchaseUI(controllerIndex);
			}
		}
		else if (objectName==cancelButtonName ||
			objectName==xuiBackButtonName)
		{
			m_retValue.m_resultEnum= XuiDialogReturnStruct::DIALOG_RESULT_CANCEL;
		}
		else if (objectName==ignoreButtonName)
		{
			m_retValue.m_resultEnum= XuiDialogReturnStruct::DIALOG_RESULT_IGNORE;
		}
		else
		{
			m_retValue.m_resultEnum= XuiDialogReturnStruct::DIALOG_RESULT_UNKNOWN;
		}
		
		m_retValue.m_userIndex= controllerIndex;
	}
	
	NavBackOneScene(hObj, m_invocation.returnIndex);
	
	return true;
}
