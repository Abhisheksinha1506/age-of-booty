#include "stdafx.h"
#if 0 // this duplicates the pre-existing UI in XuiNotSignedIn.[cpp,h] - use that instead
#include "XuiSignInDialog.h"
#include "Network\SignIn.h"
#include "Network\Network.h"
#include "Network\NetSession.h"

XuiSignInDialog::XuiSignInDialog() 
: CustomXuiDialog( L"XuiSignInDialog", XUI_CLASS_SCENE )
{
	//nothing to do here
}

XuiSignInDialog::~XuiSignInDialog( )
{
	//nothing to do here
}

HRESULT XuiSignInDialog::CreateInstance( HXUIOBJ hObj )
{
	InitializeMembers();
	return S_OK;
}

bool XuiSignInDialog::HandleInit( HXUIOBJ hObj, void* data )
{
	InitializeMembers();
	m_rootObj = hObj;

	XuiClass::ItemRef items[] = 
	{
		{ &m_SignInButton, "SignInButton" },
		{ &m_CancelButton, "CancelButton" },
	};
	
	Xui.FindChildren( m_rootObj, items, countof(items) );
	m_createTime = Global.GetTime();
	GetInputData( data );

	FunctorVoid<XuiSignInDialog> func(this, &XuiSignInDialog::OnSystemUI );
	SystemUI.Request( func );

	return false; //pass the init on to whoever is interested
}

void XuiSignInDialog::HandleDestroy( )
{
	FunctorVoid<XuiSignInDialog> func(this, &XuiSignInDialog::OnSystemUI );
	SystemUI.Cancel( func );

	SendReturnData();
}

void XuiSignInDialog::InitializeMembers( )
{
	m_rootObj = NULL;
	m_SignInButton = NULL;
	m_CancelButton = NULL;
}

bool XuiSignInDialog::HandlePress(HXUIOBJ hObj, BYTE controller_index)
{
	// Ignore the first button press because of how this scene is created
	float elapsed_time = Global.GetTime() - m_createTime;
	if( elapsed_time < 0.5f )
	{
		return false;
	}

	// If this user is signed in, go ahead and return success.
	if( SignIn.IsSignedIn( controller_index ) )
	{
		Return( controller_index, XuiDialogReturnStruct::DIALOG_RESULT_OK );
	}
	else if( hObj == m_SignInButton )
	{
		// Show single pane signin ui
		NetSession *session= Network.GetSession();
		DWORD dwFlags= (session!=NULL && session->IsLive()) ? XSSUI_FLAGS_SHOWONLYONLINEENABLED : 0;
		DWORD result= XShowSigninUI(1, dwFlags);
		
		if (!SUCCEEDED(result))
		{
			Audio.Instance.PlayCue(AudioCue::InvalidClick);
			WARNING("###warning: failed to show sign-in UI!");
		}
	}
	else
	{
		Return( controller_index, XuiDialogReturnStruct::DIALOG_RESULT_CANCEL );
	}

	return true; //pass it along
}

//-----------------------------------------------------------------------------

void XuiSignInDialog::OnSystemUI(void* data)
{
	if (m_rootObj != NULL)
	{
		// SystemUI open/closed
		bool open= (data != 0);
		if (!open) // closed?
		{
			BYTE controllerIndex;
			
			if (0<=m_retValue.m_userIndex && m_retValue.m_userIndex<XUSER_MAX_COUNT)
			{
				controllerIndex= m_retValue.m_userIndex;
			}
			else
			{
				controllerIndex= XuiElementGetFocusUser(m_rootObj);
			}
			
			if (0<=m_retValue.m_userIndex && m_retValue.m_userIndex<XUSER_MAX_COUNT)
			{
				// ok
			}
			else
			{
				controllerIndex= 0;
			}
			
			Return( controllerIndex, XuiDialogReturnStruct::DIALOG_RESULT_OK );
		}
	}
}

void XuiSignInDialog::Return( BYTE controller_index, XuiDialogReturnStruct::XuiDialogResultEnum retval )
{
	m_retValue.m_resultEnum = retval;
	m_retValue.m_userIndex= controller_index;
	
	HXUIOBJ backScene = XuiSceneGetBackScene( m_rootObj );
	
	if (backScene!=NULL)
	{
		XuiSceneNavigateBack( m_rootObj, backScene, XUSER_INDEX_ANY);
	}
	else
	{
		XuiDestroyObject( m_rootObj );
	}
	
	return;
}
#endif
