#pragma once

//

#include <stack>
#include "ATG\ATGXMLParser.h"
#include "CustomXuiClass.h"

//

using namespace ATG;

//

struct IntXuiObj
{
	HXUICLASS	mHClass;

	IntXuiObj(void) : mHClass(NULL)
	{
	}
};

class XuiLayer : public ISAXCallback
{
protected:

	struct XuiFigurePoint
	{
		Vector2	mPoint;
		Vector2	mCtrl1;
		Vector2 mCtrl2;
		BOOL	mSmooth;
	};

	struct FileProperties
	{
		std::wstring	mId;
		float			mWidth;
		float			mHeight;
		bool			mEnabled;
		std::wstring	mClassOverride;
		std::wstring	mVisual;
		std::wstring	mDefaultFocus;
		int				mValue;
		int				mRangeMin;
		int				mRangeMax;
		Vector3			mPosition;
		int				mAnchor;
		std::wstring	mImagePath;
		int				mBlendMode;
		int				mSizeMode;
		int				mDataAssociation;
		int				mDirection;
		std::wstring	mNavUp;
		std::wstring	mNavDown;
		std::wstring	mText;
		unsigned int	mTextColor;
		unsigned int	mDropShadowColor;
		float			mPointSize;
		int				mTextStyle;
		int				mTabCount;
		std::wstring	mPressPath;
		std::wstring	mFontName;
		bool			mShow;
		float			mOpacity;
		bool			mClipChildren;
		Vector3			mPivot;
		D3DXQUATERNION	mRotation;
		Vector3			mScale;
		unsigned int	mFillColor;
		Vector3			mInterItemSpacing;

		std::vector<XuiFigurePoint>	mFigurePoints;

		FileProperties( void ) 
		{
			memset( this, 0, sizeof(*this) );

			mShow				= true;
			mOpacity			= 1.0f;
			mScale				= Vector3::One;			
			mPivot				= Vector3::Zero;
			mInterItemSpacing	= Vector3::Zero;
			D3DXQuaternionIdentity( &mRotation );
			mEnabled			= true;

			// need to use -1 instead of 0 as default because in
			// XUI the value 0 is a valid data association
			// mDataAssociation	= -1;
		}

		~FileProperties(void);
	};

	struct FileElement
	{
		std::wstring											m_name;
		std::wstring											m_content;
		std::list< std::pair< std::wstring, std::wstring > >	m_attributes;
		std::list< FileElement >								m_children;
		FileProperties											m_properties;

		~FileElement(void);
	};


	std::list<FileElement>		mFileElements;
	std::stack< FileElement * > mFileHierarchy;
	FileProperties				mProperties;
	int							mCreatingProperties;
	int							mCreatingTimelines;
	bool						mCreatingVisualElements;

	std::list<FileElement>		mVisualFileElements;

	struct KeyFrameDesc
	{
		int						mTime;
		int						mInterpolation;
		std::list<std::wstring>	mProp;
	};

	struct Timeline
	{
		std::wstring			mId;
		std::list<std::wstring> mProp;
		std::list<KeyFrameDesc>	mKeyFrames;
	};

	struct NamedFrame
	{
		std::wstring	mName;
		int				mTime;
		std::wstring	mCommand;
		std::wstring	mCommandParams;
	};

	typedef std::vector<NamedFrame> NamedFramesList;

	struct TimelineDesc
	{
		std::vector<Timeline>	mTimelines;
		NamedFramesList			mNamedFrames;
	};

	std::stack<TimelineDesc>	mTimelines;

	std::map< DWORD, ATG::Font *>	mFontMap;

	std::list< XUITimeline * >	mActiveTimelines;

public:

	typedef enum 
	{
		XET_SCREEN,
		XET_CANVAS,
		XET_SCENE,
		XET_TABSCENE,
		XET_CONTROL,
		XET_SLIDER,
		XET_IMAGE,
		XET_BUTTON,
		XET_NAVBUTTON,
		XET_BACKBUTTON,
		XET_TEXT,
		XET_PROPS,
		XET_GROUP,
		XET_FIGURE,
		XET_LABEL,
		XET_LIST,
		XET_COMMON_LIST,
		XET_LIST_ITEM,
		XET_EDIT,
		XET_SCROLLEND,
		XET_IMAGEPRESENTER,
		XET_TEXTPRESENTER,
		XET_VISUAL,
		XET_SOUNDXACT,
		XET_CHECKBOX,
		XET_NONE,
		XET_NUM_TYPES
	} XuiElementType;

	static const char * XuiElementTypeNames[XET_NUM_TYPES];

	typedef enum
	{
		XUI_ANCHOR_NONE		= 0x00,	// The element is not anchored to its parent. 
		XUI_ANCHOR_LEFT		= 0x01,	// The element is anchored to the left edge of its parent. 
		XUI_ANCHOR_TOP		= 0x02,	// The element is anchored to the top edge of its parent. 
		XUI_ANCHOR_RIGHT	= 0x04,	// The element is anchored to the right edge of its parent. 
		XUI_ANCHOR_BOTTOM	= 0x08,	// The element is anchored to the bottom edge of its parent. 
		XUI_ANCHOR_HCENTER	= 0x10,	// The element is anchored to the horizontal center of its parent. 
		XUI_ANCHOR_VCENTER	= 0x20,	// The element is anchored to the vertical center of its parent. 
		XUI_ANCHOR_XSCALE	= 0x40,	
		XUI_ANCHOR_YSCALE	= 0x80
	} XuiAnchorType;

	struct XuiElement : public IntXuiObj
	{
		DWORD				mZeroIfValid;
		std::wstring		mId;
		XuiElementType		mType;
		Vector3				mPosition;
		D3DXQUATERNION		mRotation;
		float				mWidth;
		float				mHeight;
		LPDIRECT3DTEXTURE9	mTexture;
		XuiElement *		mNext;
		XuiElement *		mParent;
		XuiElement *		mChild;
		FileProperties *	mProperties;
		void *				mCustomClass;
		XUIClass *			mXuiClass;
		void *				mUserData;

		bool				mShow;
		bool				mEnabled;
		DWORD				mFontID;
		DWORD				mVisualID;
		std::wstring		mText;
		WCHAR				mTextHideCharacter;
		std::wstring		mHiddenText;
		unsigned int		mTextColor;		// I don't really want to keep copying data into the element, but ...
		XUITimeline *		mTimeline;

		int					mAnchorRightOffset;
		int					mAnchorBottomOffset;

		Matrix				mTransform;

		XuiElement*			mTextPresenter;


		XuiElement(void) : mType(XET_NONE), mTexture(NULL), mNext(NULL), mChild(NULL), mPosition(Vector3::Zero), 
			mWidth(0.0f), mHeight(0.0f), mProperties(NULL), mCustomClass(NULL), mXuiClass(NULL), mParent(NULL), mShow(true), mUserData(NULL),
			mEnabled( true ), mFontID(0), mVisualID(0), mTimeline( NULL ), mTextColor( 0xffffffff ), mTextPresenter( NULL )
		{			
			D3DXQuaternionIdentity( &mRotation );
			mZeroIfValid = 0;

			mAnchorRightOffset = mAnchorBottomOffset = 0;

			mTextHideCharacter = 0;
		}

	// copy constructor
		XuiElement( const XuiElement & el );

		virtual XuiElement* Clone( void );

		virtual ~XuiElement(void);

		virtual void Draw( XuiLayer & layer, const Matrix & xform, float opacity );

		virtual void ProcessVisual(){}

		virtual void HandlePress( XuiLayer& layer, int mouseX, int mouseY ){}
		virtual void MouseOver( XuiLayer& layer, int mouseX, int mouseY ){}
		virtual void HandleRelease( XuiLayer& layer, int mouseX, int mouseY ){}

		void ComputeTransform( const Matrix & parentTransform );

		bool IsPointInside( int x, int y ) const
		{
			//int xx = x - mPosition.x;
			//int yy = y - mPosition.y;

			return ( x >= 0 && y >= 0 && x <= mWidth && y <= mHeight );
		}
	};

	struct XuiImage : public XuiElement
	{
		XuiImage( void )
		{
			mType = XET_IMAGE;
		}
	};

	struct XuiButton : public XuiImage
	{
		XuiButton( void )
		{
			mType = XET_BUTTON;
			mTextPresenter = NULL;
		}

		virtual void Draw( XuiLayer & layer, const Matrix & xform, float opacity );

		virtual void ProcessVisual();
	};

	struct XuiNavButton : public XuiButton
	{
		XuiNavButton( void )
		{
			mType = XET_NAVBUTTON;
		}
	};

	struct XuiText : public XuiElement
	{
		XuiText( void ) : mSplitIntoLines( false )
		{
			mType = XET_TEXT;
		}

		void SplitTextIntoLines( XuiLayer & layer );

		virtual void Draw( XuiLayer & layer, const Matrix & xform, float opacity );

		virtual XuiElement* Clone( void );

	protected:

		bool	mSplitIntoLines;
		std::vector<int>	mLineStart;
	};

	struct XuiEdit : public XuiElement
	{
		int		mCursorPos;
		bool	mDrawCursor;
		int		mMaxTextLen;


		XuiEdit( void )
		{
			mType = XET_EDIT;
			mCursorPos = 0;
			mDrawCursor = false;
			mCursorOn = false;
			mMaxTextLen = 255;
		}

		virtual XuiElement* Clone( void );

		void Select();
		void UnSelect();
		void ProcessKeyCode( WORD keycode );
		void ProcessChar( WCHAR key );

		virtual void Draw( XuiLayer & layer, const Matrix & xform, float opacity );

	protected:
		bool	mCursorOn;
		float	mTime;

		void AddCharacterAtCursor( WORD keycode );
		void MoveCursorLeft();
		void MoveCursorRight();
		void RemovePreviousCharacter();
		void RemoveCurrentCharacter();
	};

	struct XuiSlider : public XuiElement
	{
		//int		mValue;

		XuiSlider( void ) : mX(0.0f), mY(0.0f), mSX(0.0f), mSY(0.0f),
			mHalfWidth(54.0f), mHalfHeight(27.0f), mPcnt( 0.0f ),
			mPressed( false )
		{
			mType = XET_SLIDER;
		}

		virtual void Draw( XuiLayer & layer, const Matrix & xform, float opacity );

		virtual XuiElement* Clone( void );

		virtual void HandlePress( XuiLayer & layer, int mouseX, int mouseY );
		virtual void MouseOver( XuiLayer& layer, int mouseX, int mouseY );
		virtual void HandleRelease( XuiLayer& layer, int mouseX, int mouseY );

		// these functions now return an int representing the percent from 0 - 100
		// that the slider bar is positioned at
		// 0 represents far left, 100 represents far right
		int		CalculateValueFromPosition();
		int		CalculatePositionFromValue();

	protected:
		float mX;
		float mY;

		float mSX;
		float mSY;

		float mHalfWidth;
		float mHalfHeight;

		float mPcnt;

		bool  mPressed;

		bool	IsOverMarker( int mouseX, int mouseY );
	};

	struct XuiListItem : public XuiElement
	{
		XuiListItem( void )
		{
			mType = XET_LIST_ITEM;
		}
	};

	struct XuiList : public XuiElement
	{
		int		mCurSel;
		bool	mScrolling;


		XuiList(void) : mCurSel( -1 ), mNumVisibleItems( -1 ), mScrolling( false ), 
			mArrowScrollSpeed( 2.5f ), mFirstVisibleItem( 0 ),mListOffset( 0.0f ), mPressTime( 0.0f ),
			mLastMouseX( 0 ), mLastMouseY( 0 ), mOldScrollbarYPos( 23 ), mScrollbarYPos( 23 ), 
			mHasScrollbar( false ), mDragging( false ), mSX( 0 ), mSY( 0 ), mListItemHeight( 0 ),
			mUpArrow( NULL ), mDnArrow( NULL ), mArrowWidth( 23 ), mArrowHeight( 23 )
		{
			mType = XET_LIST;
		}

		int		GetNumVisibleItems( XuiLayer& layer );
		void	Resize( XuiLayer& layer );

		virtual XuiElement* Clone( void );

		virtual void Draw( XuiLayer & layer, const Matrix & xform, float opacity );
		virtual void HandlePress( XuiLayer& layer, int mouseX, int mouseY );
		virtual void MouseOver( XuiLayer& layer, int mouseX, int mouseY );
		virtual void HandleRelease( XuiLayer& layer, int mouseX, int mouseY );


	public:
		int		mFirstVisibleItem;
		int		mNumVisibleItems;

	protected:
		float	mArrowScrollSpeed;
		float	mListOffset;
		float	mPressTime;

		// used to trigger scrollbutton when mouse not moving
		int		mLastMouseX;
		int		mLastMouseY;

		bool	mHasScrollbar;
		bool	mDragging;
		int		mSX;
		int		mSY;

		int	mOldScrollbarYPos;
		int mScrollbarYPos;
		int mListItemHeight;

		XuiElement*		mUpArrow;
		XuiElement*		mDnArrow;

		int				mArrowWidth;
		int				mArrowHeight;


		int		FindItem( XuiLayer & layer, int mouseX, int mouseY );
		// are controls for scrolling items being used
		bool	ScrollItems( XuiLayer& layer, int x, int y );

		void	ScrollUp( XuiLayer& layer );
		void	ScrollDown( XuiLayer& layer );
		void	ScrollScrollbar( XuiLayer& layer );
		void	DragList( XuiLayer& layer );

		void	FindElementWidthHeight( XuiLayer& layer, XuiElement* el, int& width, int& height );
		void	ShowChildElements( XuiLayer& layer, XuiElement* el, bool show );

		int		GetScrollbarHeight( XuiLayer& layer );

		int		GetListItemHeight();
		float	GetArrowHeight();
		float	GetArrowWidth();
		bool	TimeExpired( float time );
	};

	struct XuiCommonList : public XuiList
	{
		XuiCommonList( void )
		{
			mType = XET_COMMON_LIST;
		}

		virtual void Draw( XuiLayer & layer, const Matrix & xform, float opacity );
	};

	struct XuiFigure : public XuiElement
	{
		std::vector<XuiFigurePoint> mPoints;
		float						mPointsWidth;
		float						mPointsHeight;
		unsigned int				mFillColor;

		XuiFigure(void)
		{
			mType = XET_FIGURE;
			mFillColor = 0;
		}

		virtual void Draw( XuiLayer& layer, const Matrix & xform, float opacity );		

		virtual XuiElement* Clone( void );

	};

	struct XuiVisual : XuiElement
	{
		const FileElement * mFileElement;

		XuiVisual( void )
		{
			mType = XET_VISUAL;
			mFileElement = NULL;
		}
	};

	struct XuiTabScene : public XuiElement
	{
		bool						mTabEnabled;
		int							mNumTabs;
		int							mCurrentTab;
		std::vector< XuiElement * >	mTabs;

		XuiTabScene( void ) 
		{
			mType		= XET_TABSCENE;
			mTabEnabled	= true;
			mNumTabs	= 0;
			mCurrentTab	= 0;
		}	

		virtual XuiElement* Clone( void );
	};

	struct XuiCheckbox : public XuiElement 
	{
		bool	mCanOnlyTurnOn;
		bool	mChecked;

		XuiCheckbox( void )
		{
			mType			= XET_CHECKBOX;
			mChecked		= false;
			mCanOnlyTurnOn	= false;
		}

		virtual void Draw( XuiLayer & layer, const Matrix & xform, float opacity );
		virtual void HandlePress( XuiLayer & layer, int mouseX, int mouseY );

		virtual XuiElement* Clone( void );
	};

protected:

	// aka skin
	struct Visual : public XuiElement
	{
		// should probably be a map based on visual id
		//std::vector<XuiVisual *>	mVisuals;
		std::map< DWORD, XuiVisual *> mVisuals;

		Visual( void )
		{
			mType = XET_SCREEN;	// XET_VISUAL		
		}
	};

	Visual						mVisual;

	struct Screen : public XuiElement
	{
		bool						mActive;
		bool						mVisible;
		Screen *					mNavForward;
		Screen *					mNavBack;
		std::string					mPath;
		
		Screen( void ) : mNavForward( NULL ), mNavBack( NULL ), mActive( true ), mVisible( true )
		{
			mType = XET_SCREEN;
			mParent = NULL;
			mChild = NULL;
		}
	};

// mScreens this just contains all our screens so we can clean them up, etc.
	std::list<Screen *>				mScreens;

// mNavChain points to the first screen in the navigation chain.
// Each Screen's mNavForward and mNavBack pointers specify the navigation chain
//	Screen *						mNavChain;

	XuiElement *					mPressingElement;
	XuiElement *					mLastPressedElement;
	XuiElement *					mMouseOverElement;

	ATG::Font *						mFont;

	typedef std::map< std::wstring, LPDIRECT3DTEXTURE9 > XuiTextureMap;

	XuiTextureMap					mTextureCache;

	static const UINT mBufferLen = 1024;
	WCHAR mStrBuffer[mBufferLen];

	typedef enum { NAMED_FRAMES, KEYFRAMES, NONE } FrameType;

	FrameType mReadingFrames;

	std::list<XuiElement*> mFixupElements;

	void FixupTimelines( void );

	void MakeString( std::wstring & dst, const WCHAR * str, UINT strLen )
	{
		assert( strLen < mBufferLen );
		wcsncpy( mStrBuffer, str, strLen );
		mStrBuffer[strLen] = 0;
		dst = mStrBuffer;
	}


	void CloneChildren( XuiLayer::XuiElement * dst, XuiLayer::XuiElement * src );

	void Reset();



	Screen * ParseFile( const char * fileName );
	Visual * ParseSkinFile( const char * fileName );

	XuiElement*	CreateXuiElement( const FileElement & e );

	void CreateElements( Screen * dstScreen, const std::list<FileElement> & file, XuiElement * parent );
	void ProcessElementTree( Screen * screen );
	void CreateFonts( XuiElement * el );
	void CreateVisualID( XuiElement * el );

	void ApplyProperties( XuiElement * el );
	void ApplyTimelines( const TimelineDesc & timelines, XuiElement * el );

	XuiElement * FindChildElementRecursive( XuiElement * start, const std::wstring & searchID ) const;

	void CreateVisuals( Visual * dstSkin, const std::list<FileElement> & file, XuiElement * parent );

	void ProcessProperty( FileProperties & props, const FileElement & e );

public:
	LPDIRECT3DTEXTURE9 XuiLayer::GetTexture( std::wstring& texturePath );
	
	static const float m_timePerFrame;
	static const float m_framesPerMSec;

	enum { RS_UNKNOWN, RS_IMAGE, RS_TEXT } mRenderStateSetup;

protected:
	void DrawTexture( LPDIRECT3DTEXTURE9 texture, const Matrix & xform, float opacity, float pixelWidth, float pixelHeight ); 


	bool CreateShaders(void);

	D3DVertexDeclaration *	mVertexDecl;
	D3DVertexShader *		mVertexShader;
	D3DPixelShader*			mPixelShader;
	LPDIRECT3DTEXTURE9		mWhiteTexture;
	XuiElement*				mCanvas;
	
	typedef std::map< std::wstring, XUIClass * > IntXuiClassMap;
	IntXuiClassMap mClassMap;

	XuiElement * FindElementAtPoint( int x, int y );

	HXUIOBJ		CreateCustomClasses( Screen * screen, void * init );
	void		InstantiateCustomClass( Screen * screen, void * init, XuiElement * xe );

	Screen *	GetScreenFromElement( XuiElement * el );
	void		RemoveScreen( Screen* screen );

	bool Message( WORD msg, XUIObjectMethods & methods, XuiElement * xe, void * data );
	bool Message( XUIMessage * msg, XuiElement * xe );
	void Notify( XUINotify * pNotify, XUIObjectMethods & methods, XuiElement * xe, HXUIOBJ hObjSource );

	HXUIOBJ	mFocusObj;

	int mMouseX;
	int mMouseY;

	XUIClass mInternalClass;

	// should these methods be changed to a generic ElementHandle...
	void	ListHandleMousePress( HXUIOBJ obj, int mouseX, int mouseY );	//mouseX, mouseY are in screen space
	void	ListHandleMouseOver( HXUIOBJ obj, int mouseX, int mouseY );
	void	ListHandleMouseRelease( HXUIOBJ obj, int mouseX, int mouseY );
	
	void	SliderHandleMousePress( HXUIOBJ obj, int mouseX, int mouseY );
	void	SliderHandleMouseOver( HXUIOBJ obj, int mouseX, int mouseY );
	void	SliderHandleMouseRelease( HXUIOBJ obj, int mouseX, int mouseY );
	void	CheckboxHandleMousePress( HXUIOBJ obj, int mouseX, int mouseY );

public:

	XuiLayer(void);
	~XuiLayer(void);

// parser helper functions
	static void ParseVector( const std::wstring & str, Vector4 * vec );
	static void ParseFigurePointList( const std::wstring & str, std::vector<XuiLayer::XuiFigurePoint> & points );

// parser callbacks
	virtual HRESULT  StartDocument();
	virtual HRESULT  EndDocument();
    virtual HRESULT  ElementBegin( CONST WCHAR* strName, UINT NameLen, 
                                   CONST XMLAttribute *pAttributes, UINT NumAttributes );
    virtual HRESULT  ElementContent( CONST WCHAR *strData, UINT DataLen, BOOL More );
    virtual HRESULT  ElementEnd( CONST WCHAR *strName, UINT NameLen );
	virtual HRESULT  CDATABegin( );
	virtual HRESULT  CDATAData( CONST WCHAR *strCDATA, UINT CDATALen, BOOL bMore );
	virtual HRESULT  CDATAEnd( );
    virtual VOID     Error( HRESULT hError, CONST CHAR *strMessage );

	HRESULT		RegisterClass( XUIClass* xuiClass, HXUICLASS* hxuiClass );
	HXUICLASS	GetObjectClass( HXUIOBJ hObj );
	void		DestroyScene(void);
	HXUIOBJ		SceneGetBackScene( HXUIOBJ obj );
	HRESULT		SceneNavigateBack( HXUIOBJ cur, HXUIOBJ back, BYTE user );
	HRESULT		SceneNavigateFirst( HXUIOBJ obj1, HXUIOBJ obj2, BYTE user );
	HRESULT		SceneNavigateForward( HXUIOBJ obj, bool stayVisible, HXUIOBJ fwd, BYTE user );
	HRESULT		SceneNavigateBackToFirst( HXUIOBJ obj, BYTE user );
	HRESULT		SceneResetCurrent();

	void		CreateCanvas( HXUIOBJ * canvas );

	HXUIOBJ		CreateSceneFromFile( const char * scenepath, void * init );
	HRESULT		CreateSkinFromFile( const char * skinpath );

	HRESULT		DestroyObject( HXUIOBJ obj );
	HRESULT		ElementGetFirstChild( HXUIOBJ parent, HXUIOBJ* child );
	HRESULT		ElementGetId( HXUIOBJ obj, LPCWSTR* name );
	HRESULT		ElementGetNext( HXUIOBJ obj, HXUIOBJ* next );
	HRESULT		ElementSetPosition( HXUIOBJ obj, const D3DXVECTOR3 * pos );
	HRESULT		ElementGetPosition( HXUIOBJ obj, D3DXVECTOR3 * pos );
	HRESULT		ElementSetRotation( HXUIOBJ obj, const D3DXQUATERNION * rot );
	HRESULT		ElementGetScale( HXUIOBJ obj, D3DXVECTOR3* scale );
	HRESULT		ElementSetShow( HXUIOBJ obj, bool visible );
	HRESULT		ElementGetFullXForm( HXUIOBJ hObj, D3DXMATRIX* xui_xform );
	HRESULT		ElementSyncVisual( HXUIOBJ obj );
	HRESULT		TextElementSetText( HXUIOBJ obj, const WCHAR * text );
	HRESULT		TextElementMeasureText( HXUIOBJ obj, const WCHAR * text, XUIRect * rect );
	HRESULT		TextElementSetMaxTextLength( HXUIOBJ obj, int maxLen );
	LPCWSTR		TextElementGetText( HXUIOBJ obj );
	HRESULT		TextElementObscureText( HXUIOBJ obj, WCHAR c );
	HRESULT		ElementSetOpacity( HXUIOBJ obj, float opacity );
	void		ImageElementSetImagePath( HXUIOBJ obj, const WCHAR * path );
	HRESULT		ElementGetPivot( HXUIOBJ obj, D3DXVECTOR3 * pos );
	HRESULT		ElementSetBounds( HXUIOBJ obj, float width, float height );
	HRESULT		ElementGetBounds( HXUIOBJ obj, float * width, float * height );
	bool		HandleIsValid( HXUIOBJ obj );
	HRESULT		ElementGetParent( const HXUIOBJ obj, HXUIOBJ* parent );
	HXUIOBJ		ElementGetUserFocus( BYTE user );
	BOOL		ElementIsShown( HXUIOBJ obj );
	HRESULT		ElementSetUserData( HXUIOBJ obj, void * userData );
	HRESULT		ElementGetUserData( HXUIOBJ obj, void ** userData );
	HRESULT		ElementSetText( HXUIOBJ obj, const WCHAR * text );
	HXUIOBJ		ElementGetFocus( void );
	HRESULT		ElementSetFocus( HXUIOBJ obj );
	BOOL		ElementHasFocus( HXUIOBJ obj );
	HRESULT		ElementSetUserFocus( HXUIOBJ obj, BYTE user );
	
	HXUIOBJ		ElementTreeGetFocus( HXUIOBJ obj );

	HRESULT		ElementGetTimeline( HXUIOBJ obj, XUITimeline** timeline );
	HRESULT		ElementPlayTimeline( HXUIOBJ obj, int start, int initial, int end, bool loop, bool notify );

	HRESULT		SliderGetValue( HXUIOBJ obj, int* value );
	HRESULT		SliderSetValue( HXUIOBJ obj, int value );
	void		SliderSetRange( HXUIOBJ obj, int minRange, int maxRange );
	HRESULT		SliderGetRange( HXUIOBJ obj, int * minRange, int * maxRange );

	HRESULT		ListInsertItems( HXUIOBJ obj, int pos, int nitems );
	void		ListDeleteItems( HXUIOBJ obj, int pos, int nitems );
	int			ListGetCurSel( HXUIOBJ obj, void * a );
	void		ListSetCurSel( HXUIOBJ obj, int item );
	void		ListSetText( HXUIOBJ obj, int item, const WCHAR * text );
	LPCWSTR		ListGetText( HXUIOBJ obj, int item );
	LPCWSTR		ListGetText( HXUIOBJ obj, int item, int dataAssociation );
	int			ListGetItemCount( HXUIOBJ obj );
	int			ListGetVisibleItemCount( HXUIOBJ obj );
	int			ListGetTopItem( HXUIOBJ obj );
	HRESULT		ListSetTopItem( HXUIOBJ obj, int item );
	void		ListSetImagePath( HXUIOBJ obj, int item, const WCHAR * path );
	LPCWSTR		ListGetImagePath( HXUIOBJ obj, int item );
	LPCWSTR		ListGetImagePath( HXUIOBJ obj, int item, int dataAssociation );
	HRESULT		ListSetCurSelVisible( HXUIOBJ obj, int item );
	HXUIOBJ		ListGetItemControl( HXUIOBJ obj, int item );

	HRESULT		ObjectGetPropertyId( HXUIOBJ obj, LPCWSTR propertyName, DWORD * propertyId );
	HRESULT		ObjectGetProperty( HXUIOBJ obj, DWORD propertyId, int, XUIElementPropVal * val );

	HRESULT		SendMessage( HXUIOBJ obj, XUIMessage * msg );

	HRESULT		TabSceneGoto( HXUIOBJ scene, int tab, BOOL setFocus );
	int			TabSceneGetCurrentTab( HXUIOBJ scene, HXUIOBJ * tab );
	HRESULT		TabSceneGotoNext( HXUIOBJ scene );
	HRESULT		TabSceneGotoPrev( HXUIOBJ scene );
	int			TabSceneGetCount( HXUIOBJ obj );

	HRESULT		CheckboxSetCheck( HXUIOBJ obj, bool checked );
	bool		CheckboxIsChecked( HXUIOBJ obj );
	HRESULT		CheckboxSetOnlyFlag( HXUIOBJ obj, bool checked );

	void		AnimRun( float dtMSecs );

	HRESULT		ControlSetEnable( HXUIOBJ obj, bool enable );

	HRESULT		FigureSetFill(HXUIOBJ hObj, XUI_FILL_TYPE nFillType, DWORD dwFillColor, XUIGradientStop *pStops, int nNumStops, float fGradientAngle, const D3DXVECTOR2 *pvScale, const D3DXVECTOR2 *pvTrans);

	HXUICLASS	FindClass(LPCWSTR szClassName);
	HXUIOBJ		DynamicCast( HXUIOBJ obj, HXUICLASS hclass );

	void		MouseEvent( UINT msg, int x, int y );
	void		CharEvent( WCHAR character );
	void		KeyUpEvent( WORD keycode );

	inline int	GetMouseX( void ) const
	{
		return mMouseX;
	}
	inline int	GetMouseY( void ) const
	{
		return mMouseY;
	}

// 
	void Update( float deltaTimeSecs );
	void Draw( void );

	void AddTimeline( XUITimeline * tl );
	void RemoveTimeline( XUITimeline * tl );

	Font* GetFont( XuiElement *el );

	void TimelineGotoFrame( XUITimeline * pThis, int nFrame );
};


//

class CommonList : public CXuiListImpl
{
	// constants
	public:
		
	// data
	private:
		long mDisplayedItemCount;

		struct ListItemInfo
		{
			std::wstring	mText;
			std::wstring	mImagePath;
		};
		std::vector< ListItemInfo >	mItems;
	
	// methods
	public:
		XUI_IMPLEMENT_CLASS( CommonList, L"CommonList", XUI_CLASS_LIST );

		XUI_BEGIN_MSG_MAP()
			XUI_ON_XM_INIT(OnInit)
			XUI_ON_XM_DESTROY(OnDestroy)
			XUI_ON_XM_NOTIFY_PRESS_EX(OnNotifyPressEx)
			XUI_ON_XM_GET_SOURCE_TEXT(OnGetSourceDataText)
			XUI_ON_XM_GET_ITEMCOUNT_ALL(OnGetItemCountAll)
			XUI_ON_XM_GET_SOURCE_IMAGE(OnGetSourceDataImage)
			XUI_ON_XM_NOTIFY_SELCHANGED(OnSelectChanged)
			XUI_ON_XM_INSERT_ITEMS(OnInsertItems)
			XUI_ON_XM_DELETE_ITEMS(OnDeleteItems)
			XUI_ON_XM_SET_SOURCE_TEXT(OnSetSourceText)	
			XUI_ON_XM_SET_SOURCE_IMAGE(OnSetSourceImage)
			XUI_ON_XM_RENDER(OnRender)
		XUI_END_MSG_MAP()

		CommonList(void);
		~CommonList(void);

		HRESULT SetCurSel( int index );

	protected:

		virtual HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled);
		virtual HRESULT OnDestroy(void);
		virtual HRESULT OnNotifyPressEx(HXUIOBJ hObj, XUINotifyPress *msg, BOOL &bHandled);
		virtual HRESULT OnGetSourceDataImage(XUIMessageGetSourceImage *pGetSourceImageData, BOOL &bHandled);
		virtual HRESULT OnGetSourceDataText(XUIMessageGetSourceText *pGetSourceTextData, BOOL &bHandled);
		virtual HRESULT OnGetItemCountAll(XUIMessageGetItemCount *pGetItemCountData, BOOL &bHandled);
		virtual HRESULT OnSelectChanged(HXUIOBJ hObj, XUINotifySelChanged* pData, BOOL &bHandled);
		virtual HRESULT OnInsertItems(XUIMessageInsDelItems* pMsg, BOOL &bHandled);
		virtual HRESULT OnDeleteItems(XUIMessageInsDelItems* pMsg, BOOL &bHandled);
		virtual HRESULT OnSetSourceText(XUIMessageSetSourceText* pMsg, BOOL & bHandled);
		virtual HRESULT OnSetSourceImage(XUIMessageSetSourceImage* pMsg, BOOL & bHandled);
        virtual HRESULT OnRender(XUIMessageRender* pData, BOOL & bHandled);
			
		inline BaseFunctor0 UpdateFunctor(void) { return Functor<CommonList>(this,&CommonList::OnUpdate); }
		void __fastcall OnUpdate(void);
			
		long GetDesiredItemCount(void);
};

//
