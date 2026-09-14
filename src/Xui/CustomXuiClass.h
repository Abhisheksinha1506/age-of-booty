#pragma once


//-----------------------------------------------------------------------------
// Used for somewhat cleaner linking of xui objects to text descriptions
typedef std::map<HXUIOBJ,DWORD> XuiObjectDescriptionMap;

//-----------------------------------------------------------------------------

// TODO: Move into separate file?
struct XuiAnimStateEnum
{
	enum Enum
	{
		Invalid,
		Off,
		On,
	};
};
typedef XuiAnimStateEnum::Enum XuiAnimState;

struct XuiStateObject
{
public:

	XuiStateObject();
	XuiStateObject( HXUIOBJ obj );

	operator HXUIOBJ() { return m_object; }
	void operator =(HXUIOBJ obj);
	void operator =(XuiStateObject obj);
	
	inline bool IsValid(void) const { return (m_object!=NULL && m_object!=INVALID_HANDLE_VALUE); }

	void SetVisible( bool visible );
	void SetText( int number );
	void SetText( const char* text );
	void SetText( const WCHAR* text );
	void SetState( bool on ) { SetState( on ? XuiAnimState::On : XuiAnimState::Off ); }
	void SetState( XuiAnimState state );
	void SetValue( int sliderValue ) { XuiSliderSetValue( m_object, sliderValue ); }
	int GetValue();
	void SetRange( int minRange, int maxRange ) { XuiSliderSetRange( m_object, minRange, maxRange ); }

	void PlayAnimation( const WCHAR *namedFrame );

	void SetPosition(D3DXVECTOR3*pos)
	{
		XuiElementSetPosition(m_object,pos);
	}
	void GetPosition(D3DXVECTOR3* pos)
	{
		XuiElementGetPosition(m_object,pos);
	}

protected:

	HXUIOBJ m_object;
	XuiAnimState m_animState;

	// Cached value for knowing if this object is visible.
	// If this is set to Invalid, calls to SetVisible will always 
	XuiAnimState m_cachedIsVisible;
};

inline void XuiStateObject::operator =(XuiStateObject obj)
{
	m_object = obj.m_object;
	m_animState = obj.m_animState;
	m_cachedIsVisible = obj.m_cachedIsVisible;
}

struct XuiRadioButton : public XuiStateObject
{
	bool IsRadioChecked();
	void SetRadioChecked();
};

struct XuiCheckbox : public XuiStateObject
{
	bool IsChecked();
	void SetChecked(bool chk);
};

struct XuiImage : public XuiStateObject
{
	XuiImage( HXUIOBJ obj=NULL ) : XuiStateObject(obj)
	{
	}
	void SetImage(const char* fname)
	{
		WCHAR imagePath[MAX_PATH];
		mbstowcs(imagePath, fname, countof(imagePath));
		SetImage(imagePath);
	}
	void SetImage(const WCHAR* fname)
	{
		XuiImageElementSetImagePath( m_object, fname );
	}
	void ShowOptional(const WCHAR* image)
	{
		bool visible = (image != NULL);
		if (visible)
		{
			SetImage( image );
		}
		SetVisible( visible );
	}
};

//-----------------------------------------------------------------------------
// Base implementation for custom xui classes
//-----------------------------------------------------------------------------
class CustomXuiClass
{
	friend class XuiLayer;

public:
	CustomXuiClass( LPCWSTR className, LPCWSTR baseClass );
	virtual ~CustomXuiClass();

protected:

	// allows user to abort creation
	virtual HRESULT CreateInstance( HXUIOBJ hObj );
	virtual HRESULT DestroyInstance();

	// called after CreateInstance() is complete
	virtual bool HandleInit( HXUIOBJ hObj );
	virtual bool HandleInit( HXUIOBJ hObj, void* init_data );
	// called before DestroyInstance()
	virtual void HandleDestroy( HXUIOBJ hObj );

	virtual bool HandleRender( HXUIOBJ hObj );
	virtual bool HandleKeyDown(BYTE userIndex, DWORD keyCode);
	virtual bool HandleKeyUp(BYTE userIndex, DWORD keyCode);
	virtual bool HandlePress( HXUIOBJ hObj, BYTE controller_index );
	virtual bool HandlePressing( HXUIOBJ hObj, BYTE controller_index );
	virtual bool HandleValueChanged( HXUIOBJ hObj, int value );
	virtual bool HandleSelectionChanged( HXUIOBJ hObj, int oldItem, int newItem );
	virtual bool HandleGetSourceText( int iItem, LPCWSTR *outText );
	virtual bool HandleGetItemCount( XUI_ITEMCOUNT countType, int *outCount );

	virtual bool HandleControlNavigate( XUIMessageControlNavigate* pData )
	{
		return false;
	}

	// Callbacks for when contained entities lose and gain focus
	virtual bool HandleSetFocus( HXUIOBJ hObj );
	virtual bool HandleLoseFocus( HXUIOBJ hObj );

	// Callback for when xui scene of this type gets focus set
	virtual bool OnSetFocus(XUIMessageSetFocus* msg);

	virtual bool OnNavReturn(HXUIOBJ fromScene);

protected:
	XUIClass m_XuiClass;
	HXUICLASS m_hXuiClass;

private:
	static HRESULT APIENTRY S_CreateInstance( HXUIOBJ hObj, void **ppvObj );
	static HRESULT APIENTRY S_DestroyInstance( void *pvObj );
	static HRESULT APIENTRY S_ObjectProc( HXUIOBJ hObj, XUIMessage *pMessage, void *pvThis );
};


//-----------------------------------------------------------------------------
// Inline implementation
//-----------------------------------------------------------------------------
inline bool CustomXuiClass::HandleInit( HXUIOBJ hObj, void* init_data )
{
	return HandleInit(hObj); // default
}

inline bool CustomXuiClass::HandlePressing( HXUIOBJ hObj, BYTE controller_index )
{
	return false;
}

inline bool CustomXuiClass::HandleSetFocus( HXUIOBJ hObj )
{
	return false;
}

inline bool CustomXuiClass::HandleLoseFocus( HXUIOBJ hObj )
{
	return false;
}

inline bool CustomXuiClass::OnSetFocus( XUIMessageSetFocus* msg )
{
	return false;
}

inline bool CustomXuiClass::OnNavReturn( HXUIOBJ fromScene )
{
	return false;
}
