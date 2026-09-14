//-----------------------------------------------------------------------------
// Base implementation for custom xui classes
//-----------------------------------------------------------------------------
#include "stdafx.h"
#include "CustomXuiClass.h"
#include <map>

typedef std::map<HXUICLASS, CustomXuiClass*> XuiClassMap;
typedef XuiClassMap::iterator XuiClassMapIt;
static XuiClassMap XuiClasses;

//-----------------------------------------------------------------------------

XuiStateObject::XuiStateObject()
{
	m_object = NULL;
	m_animState = XuiAnimState::Invalid;
	m_cachedIsVisible = XuiAnimState::Invalid;
}

XuiStateObject::XuiStateObject(HXUIOBJ obj)
{
	if (obj == NULL )
	{
		m_object = NULL;
		m_animState = XuiAnimState::Invalid;
		m_cachedIsVisible = XuiAnimState::Invalid;
	}
	else
	{
		(*this) = obj;
	}
}

//-----------------------------------------------------------------------------

void XuiStateObject::operator =(HXUIOBJ obj)
{
	m_object = obj;
	m_animState = XuiAnimState::Invalid;
	m_cachedIsVisible = XuiElementIsShown(obj) ? XuiAnimState::On : XuiAnimState::Off;

	// Xui automatically sets the visibility of tabbed scenes which can
	// invalidate our cache.  Therefore, if this object's parent is a tabbed
	// scene, turn off the visibility cache by setting it to invalid
	HXUIOBJ parent;
	if (XuiElementGetParent(obj, &parent) == S_OK)
	{
		// Only get 
		static HXUICLASS TabSceneClass = XuiFindClass( L"XuiTabScene" );
		HXUICLASS parent_class = XuiGetObjectClass(parent);

		if( XuiClassDerivesFrom( parent_class, TabSceneClass ) == TRUE )
		{
			m_cachedIsVisible = XuiAnimState::Invalid;
		}
	}
}

//-----------------------------------------------------------------------------

void XuiStateObject::SetVisible( bool visible )
{
	XuiAnimState new_state = visible ? XuiAnimState::On : XuiAnimState::Off;
	if ((new_state != m_cachedIsVisible) && IsValid())
	{
		HRESULT hr= XuiElementSetShow(m_object, visible);
		XuiControlSetEnable(m_object, visible);
		
		if (!SUCCEEDED(hr))
		{
			LPCWSTR pszId= L"<unknown>";
			
			XuiElementGetId(m_object, &pszId);
			WARNING("XuiElementSetShow() failed with hr= 0x%08lX for '%S'", hr, pszId);
		}
		if( m_cachedIsVisible != XuiAnimState::Invalid )
		{
			m_cachedIsVisible = new_state;
		}
	}
}

//-----------------------------------------------------------------------------

void XuiStateObject::SetText( int number )
{
	if (IsValid())
	{
		String<64> text;
		text.SetNumber( number );
		SetText( text );
	}
}

//-----------------------------------------------------------------------------

void XuiStateObject::SetText( const char* text )
{
	if (IsValid())
	{
		WCHAR w_text[1024];
		
		mbstowcs( w_text, text, 1024 );
		SetText( w_text );
	}
}

//-----------------------------------------------------------------------------

void XuiStateObject::SetText( const WCHAR* text )
{
	if (IsValid())
	{
		// Store off these values since they don't change and are expensive to get
		static HXUICLASS textElementClass = NULL;
		static HXUICLASS controlElementClass = NULL;
		if( (textElementClass == NULL) || (controlElementClass == NULL) )
		{
			textElementClass = XuiFindClass(XUI_CLASS_TEXT);
			controlElementClass = XuiFindClass(XUI_CLASS_CONTROL);
		}

		HXUICLASS thisClass= XuiGetObjectClass(m_object);
		HRESULT hr;
		
		if (XuiClassDerivesFrom(thisClass, controlElementClass))
		{
			hr= XuiControlSetText(m_object, text);
		}
		else if (XuiClassDerivesFrom(thisClass, textElementClass))
		{
			hr= XuiTextElementSetText(m_object, text);
		}
		else
		{
			hr= XUI_ERR_CAST_FAILED;
		}

#ifndef RETAIL_BUILD
		if (!SUCCEEDED(hr))
		{
			LPCWSTR pszId= L"<unknown>";
			
			XuiElementGetId(m_object, &pszId);
			WARNING("XuiTextElementSetText() failed with hr= 0x%08lX for '%S'", hr, pszId);
		}
#endif
	}
	
	return;
}

//-----------------------------------------------------------------------------

void XuiStateObject::SetState( XuiAnimState state )
{
	if( m_animState == state )
		return;

	const WCHAR* named_frame = NULL;
	if( m_animState == XuiAnimState::Invalid )
	{
		named_frame = (state == XuiAnimState::On) ? L"On" : L"Off";
	}
	else
	{
		named_frame = (state == XuiAnimState::On) ? L"OffToOn" : L"OnToOff";
	}
	Xui.PlayAnimation( m_object, named_frame );
	m_animState = state;
}

//-----------------------------------------------------------------------------

int XuiStateObject::GetValue()
{
	int value = 0;
	HRESULT hr= XuiSliderGetValue( m_object, &value );
	
	if (!SUCCEEDED(hr))
	{
		LPCWSTR pszId= L"<unknown>";
		
		XuiElementGetId(m_object, &pszId);
		WARNING("XuiSliderGetValue() failed with hr= 0x%08lX for '%S'", hr, pszId);
		value= -1;
	}
	
	return value;
}

//-----------------------------------------------------------------------------

void XuiRadioButton::SetRadioChecked()
{
	HXUIOBJ parent;
	if( SUCCEEDED( XuiElementGetParent( m_object, &parent ) ) )
	{
		HRESULT hr= XuiRadioGroupSetChecked(parent, m_object);
		
		if (!SUCCEEDED(hr))
		{
			LPCWSTR pszId= L"<unknown>";
			
			XuiElementGetId(m_object, &pszId);
			WARNING("XuiRadioGroupSetChecked() failed with hr= 0x%08lX for '%S'", hr, pszId);
		}
	}
}

bool XuiRadioButton::IsRadioChecked()
{
	HXUIOBJ parent;
	if( SUCCEEDED( XuiElementGetParent( m_object, &parent ) ) )
	{
		HXUIOBJ checked = XuiRadioGroupGetChecked( parent );
		return checked == m_object;
	}
	return false;
}

//-----------------------------------------------------------------------------

bool XuiCheckbox::IsChecked()
{
	BOOL chk = XuiCheckboxIsChecked( m_object );
	return (chk != 0);
}

void XuiCheckbox::SetChecked(bool checked)
{
	HRESULT hr= XuiCheckboxSetCheck(m_object, checked);
	
	if (!SUCCEEDED(hr))
	{
		LPCWSTR pszId= L"<unknown>";
		
		XuiElementGetId(m_object, &pszId);
		WARNING("XuiCheckboxSetCheck() failed with hr= 0x%08lX for '%S'", hr, pszId);
	}
	
	return;
}

//-----------------------------------------------------------------------------

CustomXuiClass::CustomXuiClass( LPCWSTR className, LPCWSTR baseClass )
{
	ZeroMemory( &m_XuiClass, sizeof(m_XuiClass) );

	m_XuiClass.szClassName = className;
	m_XuiClass.szBaseClassName = baseClass;
    m_XuiClass.Methods.CreateInstance = S_CreateInstance;
    m_XuiClass.Methods.DestroyInstance = S_DestroyInstance;
    m_XuiClass.Methods.ObjectProc = S_ObjectProc;
    m_XuiClass.pPropDefs = NULL;
    m_XuiClass.dwPropDefCount = 0;
    
	HRESULT hr = XuiRegisterClass( &m_XuiClass, &m_hXuiClass );
	ASSERT( SUCCEEDED(hr) );
	if( SUCCEEDED(hr) )
	{
		// It's assumed that each class is only added to the map once
		assert( XuiClasses.find(m_hXuiClass) == XuiClasses.end() );

		if( XuiClasses.find(m_hXuiClass) == XuiClasses.end() )
		{
			XuiClasses[m_hXuiClass] = this;
		}
	}
}


CustomXuiClass::~CustomXuiClass()
{
	XuiUnregisterClass( m_XuiClass.szClassName );
	XuiClassMapIt it = XuiClasses.find( m_hXuiClass );
	if( it != XuiClasses.end() )
	{
		XuiClasses.erase( it );
	}
}


HRESULT CustomXuiClass::CreateInstance( HXUIOBJ hObj )
{
	return S_OK;
}


HRESULT CustomXuiClass::DestroyInstance()
{
	return S_OK;
}


bool CustomXuiClass::HandleInit( HXUIOBJ hObj )
{
	return false;
}
void CustomXuiClass::HandleDestroy( HXUIOBJ hObj )
{
}


bool CustomXuiClass::HandleRender( HXUIOBJ hObj )
{
	return false;
}

bool CustomXuiClass::HandleKeyDown( BYTE userIndex, DWORD keyCode )
{
	return false;
}

bool CustomXuiClass::HandleKeyUp( BYTE userIndex, DWORD keyCode )
{
	return false;
}

bool CustomXuiClass::HandlePress( HXUIOBJ hObj, BYTE controller_index )
{
	return false;
}


bool CustomXuiClass::HandleValueChanged( HXUIOBJ hObj, int value )
{
	return false;
}

bool CustomXuiClass::HandleSelectionChanged( HXUIOBJ hObj, int oldItem, int newItem )
{
	return false;
}

bool CustomXuiClass::HandleGetSourceText( int iItem, LPCWSTR *outText )
{
	return false;
}


bool CustomXuiClass::HandleGetItemCount( XUI_ITEMCOUNT countType, int *outCount )
{
	return false;
}


//=============================================================================
// Static member functions
//=============================================================================
HRESULT CustomXuiClass::S_CreateInstance( HXUIOBJ hObj, void **ppvObj )
{
	HXUICLASS obj_class = XuiGetObjectClass( hObj );
	CustomXuiClass *custom_class = XuiClasses[obj_class];
	HRESULT hr = custom_class->CreateInstance( hObj );
	if (hr == S_OK)
	{
		*ppvObj = custom_class;
	}
	return hr;
}

HRESULT CustomXuiClass::S_DestroyInstance( void *pvObj )
{
	CustomXuiClass *custom_class = (CustomXuiClass*)pvObj;
	return custom_class->DestroyInstance();
}

//-----------------------------------------------------------------------------

#define DEBUGMSG(name) case name: Debug::Print(#name "\n"); break;

void DebugMessage(XUIMessage* pMessage)
{
#ifdef _DEBUG
	switch (pMessage->dwMessage)
	{
	default:
		Debug::Print("XuiMsg = %d\n", pMessage->dwMessage);
		break;
/*
		DEBUGMSG(XM_RENDER)
		DEBUGMSG(XM_PRERENDER)
		DEBUGMSG(XM_HITTEST)
		DEBUGMSG(XM_CHILD_ADDED)
		DEBUGMSG(XM_PARENT_CHANGED)
		DEBUGMSG(XM_GET_BOUNDS)
		DEBUGMSG(XM_PARENT_SIZE_CHANGING)
		DEBUGMSG(XM_SKIN_CHANGED)
		DEBUGMSG(XM_DESTROY)
		DEBUGMSG(XM_WANT_FOCUS)
		DEBUGMSG(XM_SET_FOCUS)
		DEBUGMSG(XM_KILL_FOCUS)
		DEBUGMSG(XM_NOTIFY)
		DEBUGMSG(XM_TIMELINE_END)
		DEBUGMSG(XM_SIZE)
		DEBUGMSG(XM_GET_SHOWSTATE)
		DEBUGMSG(XM_SET_SHOWSTATE)
		DEBUGMSG(XM_INIT)
		DEBUGMSG(XM_TIMELINE_START)
		DEBUGMSG(XM_GET_BASEPATH)
		DEBUGMSG(XM_SET_BASEPATH)
		DEBUGMSG(XM_NAV_RETURN)
		DEBUGMSG(XM_GET_BACKSCENE)
		DEBUGMSG(XM_SET_BACKSCENE)
		DEBUGMSG(XM_TRANSITION_START)
		DEBUGMSG(XM_TRANSITION_END)
		DEBUGMSG(XM_LOCALE_CHANGED)
		DEBUGMSG(XM_CHILD_REMOVED)
		DEBUGMSG(XM_CHILD_SAVING)
		DEBUGMSG(XM_GET_VISUALPREFIX)
		DEBUGMSG(XM_SET_VISUALPREFIX)
		DEBUGMSG(XM_KEYDOWN)
		DEBUGMSG(XM_KEYUP)
		DEBUGMSG(XM_CHAR)
		DEBUGMSG(XM_TIMER)
		DEBUGMSG(XM_DISCARD_RESOURCES)
		DEBUGMSG(XM_INIT_RESOURCES)
		DEBUGMSG(XM_TRANSITION_INTERRUPT)
		DEBUGMSG(XM_NAV_FORWARD)
		DEBUGMSG(XM_GET_LINEINDEX)
		DEBUGMSG(XM_INSERT_TEXT)
		DEBUGMSG(XM_DELETE_TEXT)
		DEBUGMSG(XM_GET_DISCARD_FLAGS)
*/
	}
#endif
}

//-----------------------------------------------------------------------------

HRESULT CustomXuiClass::S_ObjectProc( HXUIOBJ hObj, XUIMessage *pMessage, void *pvThis )
{
	HXUICLASS obj_class = XuiGetObjectClass( hObj );
	CustomXuiClass *custom_class = XuiClasses[obj_class];

#if 0 // for debugging
	DebugMessage( pMessage );
#endif

	switch( pMessage->dwMessage )
	{
		case XM_SET_FOCUS:
			pMessage->bHandled = custom_class->OnSetFocus( (XUIMessageSetFocus*)pMessage->pvData );
			break;
		case XM_CONTROL_NAVIGATE:
			pMessage->bHandled = custom_class->HandleControlNavigate( (XUIMessageControlNavigate*)pMessage->pvData );
			break;
		case XM_NAV_RETURN:
		{
			XUIMessageNavReturn* msgNavReturn = (XUIMessageNavReturn*)pMessage->pvData;
			pMessage->bHandled = custom_class->OnNavReturn( msgNavReturn->hScene );
			break;
		}

		case XM_INIT:
		{
			void* data = ((XUIMessageInit *)pMessage->pvData)->pvInitData;
			pMessage->bHandled = custom_class->HandleInit( hObj, data );
			break;
		}
		case XM_DESTROY:
			custom_class->HandleDestroy( hObj );
			pMessage->bHandled = true;
			break;

		case XM_RENDER:
			pMessage->bHandled = custom_class->HandleRender( hObj );
			break;
		case XM_GET_SOURCE_TEXT:
		{
			XUIMessageGetSourceText *pxuiMsgGetText;
			pxuiMsgGetText = (XUIMessageGetSourceText *) pMessage->pvData;
	        
			if( pxuiMsgGetText->iData == 0 )
			{
				pMessage->bHandled = custom_class->HandleGetSourceText(pxuiMsgGetText->iItem, &pxuiMsgGetText->szText);
			}
			break;
		}
		case XM_GET_ITEMCOUNT:
		{
			XUIMessageGetItemCount *pGetCount;
			pGetCount = (XUIMessageGetItemCount *)pMessage->pvData;
			pMessage->bHandled = custom_class->HandleGetItemCount( pGetCount->nType, &pGetCount->cItems );
			break;
		}
		case XM_NOTIFY:
		{
			XUINotify *pNotify;
			pNotify = (XUINotify*)pMessage->pvData;

			switch( pNotify->dwNotify )
			{
				case XN_KILL_FOCUS:
				{
					XUINotifyFocus *pxuiNotifyFocus = (XUINotifyFocus *) pNotify->pvData;
					// losing focus:  pNotify->hObjSource;
					// getting focus: pNotifyFocus->hObjOther
					pMessage->bHandled = custom_class->HandleLoseFocus( pNotify->hObjSource );
					break;
				}
				case XN_SET_FOCUS:
				{
					// handle press notification
					XUINotifyFocus *pxuiNotifyFocus = (XUINotifyFocus *) pNotify->pvData;
					// getting focus: pNotify->hObjSource;
					// losing focus:  pNotifyFocus->hObjOther
					pMessage->bHandled = custom_class->HandleSetFocus( pNotify->hObjSource );
					break;
				}

				case XN_PRESSING:
				{
					XUINotifyPressing* pPressing = (XUINotifyPressing*)pNotify->pvData;
					BYTE controller_index = pPressing->UserIndex;
					pMessage->bHandled = custom_class->HandlePressing( pNotify->hObjSource, controller_index );
					break;
				}

				case XN_PRESS:
				{
					XUINotifyPress *pNotifyPress;
					pNotifyPress = (XUINotifyPress*)pNotify->pvData;

					BYTE controller_index = pNotifyPress->UserIndex;
					pMessage->bHandled = custom_class->HandlePress( pNotify->hObjSource, controller_index );
					if (pMessage->bHandled == false)
					{
						// Todo: BackButton requires this?
						// Todo: should our TitleSafeArea class be passing noitify to children?
						HXUICLASS src_class = XuiGetObjectClass( pNotify->hObjSource );
						CustomXuiClass* source = XuiClasses[src_class];
						if (source != NULL)
						{
							pMessage->bHandled = source->HandlePress( pNotify->hObjSource, controller_index );
						}
					}
					break;
				}
				case XN_VALUE_CHANGED:
					pMessage->bHandled = custom_class->HandleValueChanged( pNotify->hObjSource, ((XUINotifyValueChanged*)pNotify->pvData)->nValue );
					break;
				case XN_SELCHANGED:
				{
					XUINotifySelChanged *pNotifySel;
					pNotifySel = (XUINotifySelChanged *) pNotify->pvData;
					pMessage->bHandled = custom_class->HandleSelectionChanged( pNotify->hObjSource, pNotifySel->iOldItem, pNotifySel->iItem );
					break;
				}
			}
			break;
		}
		case XM_KEYDOWN:
		{
			XUIMessageInput *pInputData= (XUIMessageInput *)pMessage->pvData;
			
			pMessage->bHandled= custom_class->HandleKeyDown(pInputData->UserIndex, pInputData->dwKeyCode);
			break;
		}
		case XM_KEYUP:
		{
			XUIMessageInput *pInputData= (XUIMessageInput *)pMessage->pvData;
			
			pMessage->bHandled= custom_class->HandleKeyUp(pInputData->UserIndex, pInputData->dwKeyCode);
			break;
		}
	}

	return S_OK;
}
