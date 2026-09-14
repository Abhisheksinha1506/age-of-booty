
#include "stdafx.h"

#include <stack>
#include <sstream>

#include "XuiLayer.h"
#include "ATG\AtgNamedTypedObject.h"

//

using namespace ATG;

//
// use these flags, as obtained from properties.mSizeMode, to determine
// how to display images within an element.
// 
#define XUI_IMAGE_PRESENTER_MODE_NORMAL                         0x00000000
#define XUI_IMAGE_PRESENTER_MODE_AUTOSIZE                       0x00000001
#define XUI_IMAGE_PRESENTER_MODE_CENTER                         0x00000002
#define XUI_IMAGE_PRESENTER_MODE_STRETCH                        0x00000004
#define XUI_IMAGE_PRESENTER_MODE_STRETCH_MAINTAIN_ASPECT        0x00000008
#define XUI_IMAGE_PRESENTER_MODE_STRETCH_CENTER_MAINTAIN_ASPECT 0x00000010

//
//
// TextStyle flags
//
#define XUI_FONT_STYLE_NORMAL                       0x00000000
#define XUI_FONT_STYLE_DROPSHADOW                   0x00000001
#define XUI_FONT_STYLE_ITALIC                       0x00000002
#define XUI_FONT_STYLE_BOLD                         0x00000004
#define XUI_FONT_STYLE_UNDERLINE                    0x00000008
#define XUI_FONT_STYLE_NO_WORDWRAP                  0x00000010
#define XUI_FONT_STYLE_SINGLE_LINE                  0x00000020
#define XUI_FONT_STYLE_LEFT_ALIGN                   0x00000100   // This is the default alignment
#define XUI_FONT_STYLE_RIGHT_ALIGN                  0x00000200
#define XUI_FONT_STYLE_CENTER_ALIGN                 0x00000400 
#define XUI_FONT_STYLE_VERTICAL_CENTER              0x00001000
#define XUI_FONT_STYLE_MEASURE_HEIGHT               0x00002000
#define XUI_FONT_STYLE_ELLIPSIS                     0x00004000
#define XUI_FONT_STYLE_LINEBREAK_USE_DEFAULT        0x00000000  // Uses default or globally set linebreak style
#define XUI_FONT_STYLE_LINEBREAK_LEFT_HANGUL_WORD   0x00010000  // Word and Char are mutually exclusive...
#define XUI_FONT_STYLE_LINEBREAK_LEFT_HANGUL_CHAR   0x00020000
#define XUI_FONT_STYLE_LINEBREAK_CENTER_HANGUL_WORD 0x00040000
#define XUI_FONT_STYLE_LINEBREAK_CENTER_HANGUL_CHAR 0x00080000
#define XUI_FONT_STYLE_LINEBREAK_RIGHT_HANGUL_WORD  0x00100000
#define XUI_FONT_STYLE_LINEBREAK_RIGHT_HANGUL_CHAR  0x00200000
#define XUI_FONT_STYLE_LINEBREAK_MASK               0x003F0000

//

static bool LoadingVisuals = false;

//

const char * XuiLayer::XuiElementTypeNames[XET_NUM_TYPES] =
{
	"XET_SCREEN",
	"XET_CANVAS",
	"XET_SCENE",
	"XET_TABSCENE",
	"XET_CONTROL",
	"XET_SLIDER",
	"XET_IMAGE",
	"XET_BUTTON",
	"XET_NAVBUTTON",
	"XET_BACKBUTTON",
	"XET_TEXT",
	"XET_PROPS",
	"XET_GROUP",
	"XET_FIGURE",
	"XET_LABEL",
	"XET_LIST",
	"XET_COMMON_LIST",
	"XET_LIST_ITEM",
	"XET_EDIT",
	"XET_SCROLLEND",
	"XET_IMAGEPRESENTER",
	"XET_TEXTPRESENTER",
	"XET_VISUAL",
	"XET_CHECKBOX",
	"XET_NONE"
};


//

XuiLayer::FileElement::~FileElement( void )
{
}

//

XuiLayer::FileProperties::~FileProperties( void )
{
}

//

unsigned int CXuiListImpl::GetCurSel()
{ 
	return mCurSel; 
}
HRESULT CXuiListImpl::SetCurSel( int index )
{
// mNumItems doesn't always get set correctly
	if ( 1 )//index < mNumItems )
	{
		if ( index != mCurSel )
		{
			mCurSel = index;
		}
		return S_OK;
	}
	else
	{
		return E_FAIL;
	}
}

HRESULT CXuiListImpl::InsertItems( int slot, int nSlots )
{
	mNumItems += nSlots;

	if ( mCurSel < 0 )
	{
		SetCurSel( 0 );
	}
	return S_OK;
}

HRESULT CXuiListImpl::DeleteItems( int slot, int nSlots )
{
	mNumItems -= nSlots;
	return S_OK;
}

bool CXuiListImpl::TreeHasFocus()
{ 
	return false; 
}


//

const float XuiLayer::m_timePerFrame	= 1000.0f / 60.0f;
const float XuiLayer::m_framesPerMSec	= FLT_EPSILON + 60.0f / 1000.0f;

//

XuiLayer::XuiLayer(void) : mVertexDecl(NULL),  mVertexShader(NULL), mPixelShader(NULL), mMouseOverElement( NULL ), mPressingElement( NULL ), 
							mLastPressedElement( NULL ), mMouseX(0), mMouseY(0), mCreatingVisualElements( false )
{
	CreateShaders();

	mWhiteTexture = NULL;

 	const char* fontFileName = "Fonts\\Button Plunder_12";

	mFont = new Font;
	mFont->Create( fontFileName );

	mReadingFrames = NONE;

	mCanvas = NULL;

	mFocusObj = 0;
}

//

XuiLayer::~XuiLayer(void)
{
	if ( mFont )
	{
		delete mFont;
		mFont = NULL;
	}

	if ( mVertexDecl )
	{
		mVertexDecl->Release();
		mVertexDecl = NULL;
	}
	if ( mVertexShader )
	{
		mVertexShader->Release();
		mVertexShader = NULL;
	}
	if ( mPixelShader )
	{
		mPixelShader->Release();
		mPixelShader = NULL;
	}
}

//

static const CHAR* g_strXuiShader =
"struct VS_IN                                                 		\n"
"{                                                            		\n"
"   float3   Pos             : POSITION;                      		\n"
"   float2   Tex             : TEXCOORD0;                     		\n"
"	float4	 Color			 : COLOR;								\n"
"};                                                           		\n"
"                                                             		\n"
"struct VS_OUT                                                		\n"
"{                                                            		\n"
"   float4 Position        : POSITION;                        		\n"
"   float4 Diffuse         : COLOR0;                          		\n"
"   float2 TexCoord0       : TEXCOORD0;                       		\n"
"};                                                           		\n"
"                                                             		\n"
"uniform float4 Color       : register(c1);                   		\n"
"uniform float2 TexScale    : register(c2);                   		\n"
"uniform float2 ViewportDim : register(c3);					  		\n"
"uniform float4x4 World		: register(c4);							\n"
"                                                             		\n"
"sampler        XuiTexture : register(s0);                    		\n"
"                                                             		\n"
"VS_OUT XuiVertexShader( VS_IN In )                           		\n"
"{                                                            		\n"
"   VS_OUT Out;                                               		\n"
"   Out.Position.z  = ( 0.0 );                                		\n"
"   Out.Position.w  = ( 1.0 );                                		\n"
"																	\n"
"	float4 pos;														\n"
"	pos.x = In.Pos.x;												\n"
"	pos.y = In.Pos.y;												\n"
"	pos.z = In.Pos.z;												\n"
"	pos.w = 1.0;													\n"
"																	\n"
"	float4 wpos = mul( pos, World );								\n"
"																	\n"
"   Out.Position.x = ((wpos.x-0.5) / (ViewportDim.x/2.0)) - 1;		\n"
"   Out.Position.y = -((wpos.y-0.5) / (ViewportDim.y/2.0)) + 1;		\n"
"																	\n"
"   Out.Diffuse     = In.Color;										\n"
"   Out.TexCoord0.x = In.Tex.x * TexScale.x;                  		\n"
"   Out.TexCoord0.y = In.Tex.y * TexScale.y;                  		\n"
"   return Out;                                               		\n"
"}                                                            		\n"
"                                                             		\n"
"float4 XuiPixelShader( VS_OUT In ) : COLOR0                  		\n"
"{                                                            		\n"
"   // Fetch a texel from the texture                         		\n"
"   float4 XuiTexel = tex2D( XuiTexture, In.TexCoord0 );      		\n"
"                                                             		\n"
"   return XuiTexel * In.Diffuse;                             		\n"
"}                                                            		\n";

//

bool XuiLayer::CreateShaders(void)
{
    // Create vertex declaration
    if( NULL == mVertexDecl )
    {   
        D3DVERTEXELEMENT9 decl[] = 
        {
            { 0,  0, D3DDECLTYPE_FLOAT3,	D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
            { 0, 12, D3DDECLTYPE_FLOAT2,	D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
			{ 0, 20, D3DDECLTYPE_D3DCOLOR,	D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
            D3DDECL_END()
        };

        if( FAILED( g_pd3dDevice->CreateVertexDeclaration( decl, &mVertexDecl ) ) )
            return false;
    }
    else
    {
        mVertexDecl->AddRef();
    }

    // Create vertex shader
    ID3DXBuffer* pShaderCode;
    if( NULL == mVertexShader )
    {
		DWORD flags = 0;

	// HACK FOR SHADER DEBUGGING
		//flags = D3DXSHADER_DEBUG | D3DXSHADER_SKIPOPTIMIZATION;

		LPD3DXBUFFER pError;
        if( FAILED( D3DXCompileShader( g_strXuiShader, strlen(g_strXuiShader),
                                       NULL, NULL, "XuiVertexShader", "vs.2.0", flags,
                                       &pShaderCode, &pError, NULL ) ) )
		{
			DWORD pErrorSize = pError->GetBufferSize();
			char * pErrorBuffer = (char *) pError->GetBufferPointer();
            return false;
		}

		if( FAILED( ATG::g_pd3dDevice->CreateVertexShader( (DWORD*)pShaderCode->GetBufferPointer(),
                                                      &mVertexShader ) ) )
            return false;
            
        pShaderCode->Release();
    }
    else
    {
        mVertexShader->AddRef();
    }
    
    // Create pixel shader.
    if( NULL == mPixelShader )
    {
        if( FAILED( D3DXCompileShader( g_strXuiShader, strlen(g_strXuiShader),
                                       NULL, NULL, "XuiPixelShader", "ps.2.0", 0,
                                       &pShaderCode, NULL, NULL ) ) )
            return false;

		if( FAILED( ATG::g_pd3dDevice->CreatePixelShader( (DWORD*)pShaderCode->GetBufferPointer(),
                                                     &mPixelShader ) ) )
            return false;
            
        pShaderCode->Release();
    }
    else
    {
        mPixelShader->AddRef();
    }

	return true;
}

//

HRESULT XuiLayer::StartDocument() 
{
	return S_OK;
}

HRESULT XuiLayer::EndDocument() 
{
	return S_OK;
}


HRESULT XuiLayer::ElementBegin( CONST WCHAR* strName, UINT NameLen, 
                               CONST XMLAttribute *pAttributes, UINT NumAttributes )
{
	FileElement e;

	MakeString( e.m_name, strName, NameLen );

	for ( UINT i = 0; i < NumAttributes; i++ )
	{
		const XMLAttribute & a = pAttributes[i];

		std::pair< std::wstring, std::wstring > p;
		MakeString( p.first, a.strName, a.NameLen );
		MakeString( p.second, a.strValue, a.ValueLen );

		e.m_attributes.push_back( p );
	}

	if ( mFileHierarchy.empty() )
	{
		mFileElements.push_back( e );
		mFileHierarchy.push( &(mFileElements.back()) );
	}
	else
	{
		FileElement * parent = mFileHierarchy.top();
		parent->m_children.push_back( e );
		mFileHierarchy.push( &(parent->m_children.back() ) );
	}

	return S_OK;
}


HRESULT XuiLayer::ElementContent( CONST WCHAR *strData, UINT DataLen, BOOL More )
{
	FileElement * e = NULL;
	if ( mFileHierarchy.empty() )
	{
		e = &( mFileElements.back() );
	}
	else
	{
		e = mFileHierarchy.top();
	}

	MakeString( e->m_content, strData, DataLen );

	assert( !More );

	return S_OK;
}

HRESULT XuiLayer::ElementEnd( CONST WCHAR *strName, UINT NameLen )
{
	mFileHierarchy.pop();
	return S_OK;
}

HRESULT XuiLayer::CDATABegin( ) 
{
	return S_OK;
}
HRESULT XuiLayer::CDATAData( CONST WCHAR *strCDATA, UINT CDATALen, BOOL bMore ) 
{
	return S_OK;
}
HRESULT XuiLayer::CDATAEnd( ) 
{
	return S_OK;
}

VOID XuiLayer::Error( HRESULT hError, CONST CHAR *strMessage )
{
}

//

bool gLoadingVisuals = false;

//

XuiLayer::Visual * XuiLayer::ParseSkinFile( const char * fileName )
{
	char skinFileBase[_MAX_PATH];
	char skinExt[_MAX_PATH];
	_splitpath( fileName, NULL, NULL, skinFileBase, skinExt );

	std::string skinFileName( "UI\\" );
	skinFileName += skinFileBase;
	skinFileName += ".abu";

	Timer timer;
	timer.Start();

	XMLParser parser;
	parser.SetXOR();
	parser.RegisterSAXCallbackInterface( this );

	mCreatingProperties = 0;
	mCreatingTimelines = 0;

	float t0 = timer.GetElapsedTime();

	parser.ParseXMLFile(skinFileName.c_str());

	float t1 = timer.GetElapsedTime();

// make a copy
	gLoadingVisuals = true;

	mVisualFileElements = mFileElements;

	CreateVisuals( &mVisual, mVisualFileElements, NULL );

	float t2 = timer.GetElapsedTime();

	mFileElements.clear();

	gLoadingVisuals = false;

	return &mVisual;
}

//
//

void XuiLayer::CreateVisuals( Visual * dstSkin, const std::list<FileElement> & file, XuiElement * parent )
{	
	XuiElement * prevChild = NULL;

	std::list<FileElement>::const_iterator it = file.begin();
	for ( ; it != file.end(); ++it )
	{
		const FileElement & fe = *it;

		XuiElement * el = CreateXuiElement( fe );
		if ( el )
		{ 
			el->mParent = parent;
		}

		bool isPropsElement = fe.m_name.compare( L"Properties" ) == 0;
		if ( isPropsElement )
		{
			mCreatingProperties++;
			if ( mCreatingProperties == 1 )
			{
				mProperties.FileProperties::FileProperties();
			}
		}

		bool isTimelinesElement = fe.m_name.compare( L"Timelines" ) == 0;
		if ( isTimelinesElement )
		{
			mCreatingTimelines++;
			if ( mCreatingTimelines == 1 )
			{
				mTimelines.push( TimelineDesc() );
			}
		}

		if ( prevChild )
		{
			prevChild->mNext = el;
		}
		else if ( parent )
		{			
			parent->mChild = el;
		}
		else if ( el )
		{
			if ( dstSkin->mChild )
			{
				XuiElement * c = dstSkin->mChild;
				XuiElement * pc;
				while ( c )
				{
					pc = c;
					c = c->mNext;
				}

				pc->mNext = el;
			}
			else
			{
				dstSkin->mChild = el;
				el->mParent = dstSkin;
			}
		}

		if ( !fe.m_children.empty() )
		{
			CreateVisuals( dstSkin, fe.m_children, el );
		}

		if ( isPropsElement )
		{
			if ( parent )
			{
				ApplyProperties( parent );
			}
			mCreatingProperties--;
		}

		if ( isTimelinesElement )
		{
			if ( parent )
			{
				ApplyTimelines( mTimelines.top(), parent );
			}
			mTimelines.pop();
			mCreatingTimelines--;
		}

		prevChild = el;
	}
}

//

XuiLayer::Screen * XuiLayer::ParseFile( const char * fileName )
{
	char sceneFileBase[_MAX_PATH];
	char sceneExt[_MAX_PATH];
	_splitpath( fileName, NULL, NULL, sceneFileBase, sceneExt );

	std::string sceneFileName( "UI\\" );
	sceneFileName += sceneFileBase;
	sceneFileName += ".abu";

	XMLParser parser;
	parser.SetXOR();
	parser.RegisterSAXCallbackInterface( this );

	//mFileElements.clear();

	mCreatingProperties = 0;
	mCreatingTimelines = 0;

	Timer timer;
	timer.Start();

	float t0 = timer.GetElapsedTime();

	parser.ParseXMLFile(sceneFileName.c_str());

	float t1 = timer.GetElapsedTime();

// now build hierarchy of controls based on parsed structure
	Screen * newScreen = new Screen;
	newScreen->mPath = sceneFileName;

//	Debug::Print( "new screen %s\n", sceneFileName.c_str() );

	newScreen->mActive = true;
	newScreen->mVisible = true;

	float t2 = timer.GetElapsedTime();

	CreateElements( newScreen, mFileElements, NULL );

	float t3 = timer.GetElapsedTime();

// remove properties nodes, set up tab scenes, any other things that need to be
// done after the tree is built.
	ProcessElementTree( newScreen );

	float t4 = timer.GetElapsedTime();

//	Debug::Print( "parse %g, create %g, process %g secs\n", t1, t3, t4 );

	mScreens.push_back( newScreen );

	mFileElements.clear();

	return newScreen;
}

//

void XuiLayer::CreateElements( Screen * dstScreen, const std::list<FileElement> & file, XuiElement * parent )
{	
	XuiElement * prevChild = NULL;
	if ( parent )
	{
		prevChild = parent->mChild;
		while ( prevChild && prevChild->mNext )
		{
			prevChild = prevChild->mNext;
		}
	}

	std::list<FileElement>::const_iterator it = file.begin();
	for ( ; it != file.end(); ++it )
	{
		const FileElement & fe = *it;

		XuiElement * el = CreateXuiElement( fe );
		if ( el )
		{ 
			el->mParent = parent;
		}

		bool isPropsElement = fe.m_name.compare( L"Properties" ) == 0;
		if ( isPropsElement )
		{
			mCreatingProperties++;
			if ( mCreatingProperties == 1 )
			{
				mProperties.FileProperties::FileProperties();
			}
		}

		bool isTimelinesElement = fe.m_name.compare( L"Timelines" ) == 0;
		if ( isTimelinesElement )
		{
			mCreatingTimelines++;
			if ( mCreatingTimelines == 1 )
			{
				mTimelines.push( TimelineDesc() );
			}
		}

		if ( prevChild )
		{
			prevChild->mNext = el;
		}
		else if ( parent )
		{			
			parent->mChild = el;
		}
		else if ( el && dstScreen )
		{
			if ( dstScreen->mChild )
			{
				XuiElement * c = dstScreen->mChild;
				XuiElement * pc;
				while ( c )
				{
					pc = c;
					c = c->mNext;
				}

				pc->mNext = el;
			}
			else
			{
				dstScreen->mChild = el;
				el->mParent = dstScreen;
			}
		}

		if ( !fe.m_children.empty() )
		{
			CreateElements( dstScreen, fe.m_children, el );
		}

		if ( isPropsElement )
		{
			if ( parent )
			{
				ApplyProperties( parent );
			}
			mCreatingProperties--;
		}

		if ( isTimelinesElement )
		{
			if ( parent )
			{
				ApplyTimelines( mTimelines.top(), parent );
			}
			mTimelines.pop();
			mCreatingTimelines--;
		}

		if ( el )
		{
			prevChild = el;
		}
	}
}

//

template <class T> 
bool from_string(T& t, const std::string& s, std::ios_base& (*f)(std::ios_base&))
{
	std::istringstream iss(s);
	return !(iss >> f >> t).fail();
}

template <class T> 
bool from_wstring(T& t, const std::wstring& s, std::ios_base& (*f)(std::ios_base&))
{
	std::wistringstream iss(s);
	return !(iss >> f >> t).fail();
}

//

void XuiLayer::ParseFigurePointList( const std::wstring & str, std::vector<XuiLayer::XuiFigurePoint> & points )
{
	std::vector<float> values;

// split string by commas
	bool done = false;
	int lastComma = -1;

	do
	{
		std::wstring val;

		int comma = str.find( L",", lastComma+1 );
		if ( comma == std::wstring::npos )
		{
			val = str.substr( lastComma+1 );
			done = true;
		}
		else
		{
			val = str.substr( lastComma+1, comma-lastComma-1 );
		}

		float v = _wtof( val.c_str() );

		values.push_back( v );

		lastComma = comma;

	} while ( !done );

	int nPoints = (int) values[0];

	int vi = 1;
	for ( int i = 0; i < nPoints; i++ )
	{
		XuiFigurePoint fp;
		fp.mPoint.x = values[vi++];
		fp.mPoint.y = values[vi++];
		fp.mCtrl1.x = values[vi++];
		fp.mCtrl1.y = values[vi++];
		fp.mCtrl2.x = values[vi++];
		fp.mCtrl2.y = values[vi++];
		fp.mSmooth	= ( values[vi++] != 0.0f );

		points.push_back( fp );
	}
}

//

void XuiLayer::ParseVector( const std::wstring & str, Vector4 * vec )
{
// split string by commas
	float v[4] = { 0.0f, 0.0f, 0.0f };
	int lastComma = -1;

	bool done = false;

	int i = 0;
	while ( !done )
	{
		std::wstring val;

		int comma = str.find( L",", lastComma+1 );
		if ( comma == std::wstring::npos )
		{
			val = str.substr( lastComma+1 );
			done = true;
		}
		else
		{
			val = str.substr( lastComma+1, comma-lastComma-1 );
		}
		v[i++] = _wtof( val.c_str() );
		lastComma = comma;
	}

	vec->x = v[0];
	vec->y = v[1];
	vec->z = v[2];
	vec->w = v[3];
}

//

void XuiLayer::ProcessProperty( FileProperties & props, const FileElement & e )
{
	if ( e.m_name.compare( L"Id" ) == 0 )
	{
		props.mId = e.m_content;
	}
	else if ( e.m_name.compare( L"Width" ) == 0 )
	{
		props.mWidth = _wtof( e.m_content.c_str() );
	}
	else if ( e.m_name.compare( L"Height" ) == 0 )
	{
		props.mHeight = _wtof( e.m_content.c_str() );
	}
	else if ( e.m_name.compare( L"ClassOverride" ) == 0 )
	{
		props.mClassOverride = e.m_content;
	}
	else if ( e.m_name.compare( L"Visual" ) == 0 )
	{
		props.mVisual = e.m_content;
	}
	else if ( e.m_name.compare( L"DefaultFocus" ) == 0 )
	{
		props.mDefaultFocus = e.m_content;
	}
	else if ( e.m_name.compare( L"Position" ) == 0 )
	{
		Vector4 vec;
		ParseVector( e.m_content, &vec );
		props.mPosition = Vector3( vec.x, vec.y, vec.z );
	}
	else if ( e.m_name.compare( L"Anchor" ) == 0 )
	{
		props.mAnchor = _wtoi( e.m_content.c_str() );
	}
	else if ( e.m_name.compare( L"ImagePath" ) == 0 )
	{
		props.mImagePath = e.m_content;
	}
	else if ( e.m_name.compare( L"BlendMode" ) == 0 )
	{
		props.mBlendMode = _wtoi( e.m_content.c_str() );
	}
	else if ( e.m_name.compare( L"SizeMode" ) == 0 )
	{
		props.mSizeMode = _wtoi( e.m_content.c_str() );
	}
	else if ( e.m_name.compare( L"NavUp" ) == 0 )
	{
		props.mNavUp = e.m_content;
	}
	else if ( e.m_name.compare( L"NavDown" ) == 0 )
	{
		props.mNavDown = e.m_content;
	}
	else if ( e.m_name.compare( L"NavLeft" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"NavRight" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"UnfocusedInput" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"PressKey" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"Text" ) == 0 )
	{
		props.mText = e.m_content;
	}
	else if ( e.m_name.compare( L"PressPath" ) == 0 )
	{
		props.mPressPath = e.m_content;
	}
	else if ( e.m_name.compare( L"TextColor" ) == 0 )
	{
	// hex int
		from_wstring<unsigned int>( props.mTextColor, e.m_content, std::hex );
	}
	else if ( e.m_name.compare( L"DropShadowColor" ) == 0 )
	{
	// hex int
		from_wstring<unsigned int>( props.mDropShadowColor, e.m_content, std::hex );
	}
	else if ( e.m_name.compare( L"PointSize" ) == 0 )
	{
	// float
		props.mPointSize = _wtof( e.m_content.c_str() );
	}
	else if ( e.m_name.compare( L"TextStyle" ) == 0 )
	{
	// int 
		props.mTextStyle = _wtoi( e.m_content.c_str() );
	}
	else if ( e.m_name.compare( L"Stroke" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"StrokeColor" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"Fill" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"FillColor" ) == 0 )
	{
		from_wstring<unsigned int>( props.mFillColor, e.m_content, std::hex );
	}
	else if ( e.m_name.compare( L"FillType" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"Gradient" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"NumStops" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"StopColor" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"StopPos" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"TransformVersion" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"Closed" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"Points" ) == 0 )
	{
		XuiLayer::ParseFigurePointList( e.m_content, props.mFigurePoints );
	}
	else if ( e.m_name.compare( L"Properties" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"Show" ) == 0 )
	{
		from_wstring<bool>( props.mShow, e.m_content, std::boolalpha );
	}
	else if ( e.m_name.compare( L"Opacity" ) == 0 )
	{
		props.mOpacity = _wtof( e.m_content.c_str() );
	}
	else if ( e.m_name.compare( L"Pivot" ) == 0 )
	{
		Vector4 vec;
		ParseVector( e.m_content, &vec );
		props.mPivot = Vector3( vec.x, vec.y, vec.z );
	}
	else if ( e.m_name.compare( L"IgnorePresses" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"Radial" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"ClipChildren" ) == 0 )
	{
		from_wstring<bool>( props.mClipChildren, e.m_content, std::boolalpha );
	}		
	else if ( e.m_name.compare( L"ColorFactor" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"InterItemSpacing" ) == 0 )
	{
		Vector4 vec;
		ParseVector( e.m_content, &vec );
		props.mInterItemSpacing = Vector3( vec.x, vec.y, vec.z );
	}
	else if ( e.m_name.compare( L"Scale" ) == 0 )
	{
		Vector4 vec;
		ParseVector( e.m_content, &vec );
		props.mScale = Vector3( vec.x, vec.y, vec.z );
	}
	else if ( e.m_name.compare( L"StayVisible" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"Font" ) == 0 )
	{
		props.mFontName = e.m_content;
	}
	else if ( e.m_name.compare( L"Layout" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"TabCount" ) == 0 )
	{
		props.mTabCount = _wtoi( e.m_content.c_str() );
	}
	else if ( e.m_name.compare( L"Rotation" ) == 0 )
	{
		Vector4 vRot;
		ParseVector( e.m_content, &vRot );
		props.mRotation.x = vRot.x;
		props.mRotation.y = vRot.y;
		props.mRotation.z = vRot.z;
		props.mRotation.w = vRot.w;
	}
	else if ( e.m_name.compare( L"Wrap" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"StrokeWidth" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"DataAssociation" ) == 0 )
	{
		props.mDataAssociation = _wtoi( e.m_content.c_str() );
	}
	else if ( e.m_name.compare( L"Direction" ) == 0 )
	{
		props.mDirection = _wtoi( e.m_content.c_str() );
	}
	else if ( e.m_name.compare( L"Translation" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"ReadOnly" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"Multiline" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"Checkable" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"SoundBank" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"WaveBank" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"EnableEffects" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"ItemsText" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"ItemsImage" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"LineSpacingAdjust" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"DisableTimelineRecursion" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"DisableFocusRecursion" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"Enabled" ) == 0 )
	{
		from_wstring<bool>( props.mEnabled, e.m_content, std::boolalpha );
	}
	else if ( e.m_name.compare( L"Value" ) == 0 )
	{
		props.mValue = _wtoi(e.m_content.c_str());
	}
	else if ( e.m_name.compare( L"Step" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"RangeMin" ) == 0 )
	{
		props.mRangeMin = _wtoi(e.m_content.c_str());
	}
	else if ( e.m_name.compare( L"RangeMax" ) == 0 )
	{
		props.mRangeMax = _wtoi(e.m_content.c_str());
	}
	else if ( e.m_name.compare( L"State" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"Cue" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"Vertical" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"Volume" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"Finish" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"TextLimit" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"TextureFileName" ) == 0 )
	{
		props.mImagePath = e.m_content;
	}
	else if ( e.m_name.compare( L"LeftOffset" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"TopOffset" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"RightOffset" ) == 0 )
	{
	}
	else if ( e.m_name.compare( L"BottomOffset" ) == 0 )
	{
	}
	else
	{
		assert( 0 && "Xui Property not implemented" );
	}
}

//

XuiLayer::XuiElement * XuiLayer::CreateXuiElement( const FileElement & e )
{
	XuiElement * result = NULL;

	if ( mCreatingProperties )
	{
		ProcessProperty( mProperties, e );
	}
	else
	{
		if ( e.m_name.compare( L"XuiImage" ) == 0 )
		{
			XuiImage * image = new XuiImage;

			result = image;
		}
		else if ( e.m_name.compare( L"XuiButton" ) == 0 )
		{
			XuiButton * button = new XuiButton;
			result = button;
		}
		else if ( e.m_name.compare( L"XuiNavButton" ) == 0 )
		{
			XuiNavButton * button = new XuiNavButton;
			result = button;
		}
		else if ( e.m_name.compare( L"XuiBackButton" ) == 0 )
		{
			XuiButton * btn = new XuiButton;
			btn->mType = XET_BACKBUTTON;
			result = btn;
		}
		else if ( e.m_name.compare( L"XuiText" ) == 0 )
		{
			XuiText * text = new XuiText;
			result = text;
		}
		else if ( e.m_name.compare( L"XuiCanvas" ) == 0 )
		{
			XuiElement * canvas = new XuiElement;
			canvas->mType = XET_CANVAS;
			result = canvas;
		}
		else if ( e.m_name.compare( L"XuiScene" ) == 0 )
		{
			XuiElement * scene = new XuiElement;
			scene->mType = XET_SCENE;
			result = scene;
		}
		else if ( e.m_name.compare( L"XuiTabScene" ) == 0 )
		{
			XuiElement * scene = new XuiTabScene;
			result = scene;
		}
		else if ( e.m_name.compare( L"Properties" ) == 0 )
		{
			XuiElement * props = new XuiElement;
			props->mType = XET_PROPS;
			result = props;
		}
		else if ( e.m_name.compare( L"XuiGroup" ) == 0 )
		{
			XuiElement * group = new XuiElement;
			group->mType = XET_GROUP;
			result = group;
		}
		else if ( e.m_name.compare( L"XuiFigure" ) == 0 )
		{
			XuiElement * figure = new XuiFigure;
			result = figure;
		}
		else if ( e.m_name.compare( L"XuiList" ) == 0 )
		{
			XuiList * list = new XuiList;
			result = list;
		}
		else if ( e.m_name.compare( L"XuiListItem" ) == 0 )
		{
			if ( !mCreatingVisualElements )		// this screws us up - it doesn't actually add a list item, just describes the list item.
			{									// which sucks, because the list item probably already has its own visual associated.
				XuiElement * listItem = new XuiElement;
				listItem->mType = XET_LIST_ITEM;
				result = listItem;
			}
		}
		else if ( e.m_name.compare( L"XuiVisual" ) == 0 )
		{		
			XuiVisual * vis = new XuiVisual;
			vis->mFileElement = &e;
			result = vis;
		}
		else if ( e.m_name.compare( L"Timelines" ) == 0 )
		{
		}
		else if ( e.m_name.compare( L"NamedFrames" ) == 0 )
		{
		//  new set of NamedFrames
			mReadingFrames = NAMED_FRAMES;
		}
		else if ( e.m_name.compare( L"NamedFrame" ) == 0 )
		{
		// add NamedFrame to existing set
			mTimelines.top().mNamedFrames.push_back( NamedFrame() );
		}
		else if ( e.m_name.compare( L"Name" ) == 0 )
		{
			if ( mReadingFrames == NAMED_FRAMES )
			{
			//  Name of NamedFrame
				mTimelines.top().mNamedFrames.back().mName = e.m_content;
			}
		}
		else if ( e.m_name.compare( L"Time" ) == 0 )
		{
			if ( mReadingFrames == NAMED_FRAMES )
			{
			// time of NamedFrame
				mTimelines.top().mNamedFrames.back().mTime = _wtoi( e.m_content.c_str() );
			}
			else if ( mReadingFrames == KEYFRAMES )
			{
				mTimelines.top().mTimelines.back().mKeyFrames.back().mTime = _wtoi( e.m_content.c_str() );
			}
		}
		else if ( e.m_name.compare( L"Command" ) == 0 )
		{
			if ( mReadingFrames == NAMED_FRAMES )
			{
			// Command of NamedFrame
				mTimelines.top().mNamedFrames.back().mCommand = e.m_content;
			}
		}
		else if ( e.m_name.compare( L"CommandParams" ) == 0 )
		{
			if ( mReadingFrames == NAMED_FRAMES )
			{
				mTimelines.top().mNamedFrames.back().mCommandParams = e.m_content;
			}
		}
		else if ( e.m_name.compare( L"Timeline" ) == 0 )
		{
			mTimelines.top().mTimelines.push_back( Timeline() );

		// start new timeline descriptor...
			mTimelines.top().mTimelines.back().mId.clear();
			mTimelines.top().mTimelines.back().mKeyFrames.clear();

		// TODO: add to group of Timelines
		}
		else if ( e.m_name.compare( L"Id" ) == 0 )
		{
			mTimelines.top().mTimelines.back().mId = e.m_content;
		// TODO: gotta read index attribute
		}
		else if ( e.m_name.compare( L"KeyFrame" ) == 0 )
		{
			mReadingFrames = KEYFRAMES;
			mTimelines.top().mTimelines.back().mKeyFrames.push_back( KeyFrameDesc() );
		}
		else if ( e.m_name.compare( L"TimelineProp" ) == 0 )
		{
			mTimelines.top().mTimelines.back().mProp.push_back( e.m_content );
		}
		else if ( e.m_name.compare( L"Interpolation" ) == 0 )
		{
			if ( mReadingFrames == KEYFRAMES )
			{
				mTimelines.top().mTimelines.back().mKeyFrames.back().mInterpolation = _wtoi( e.m_content.c_str() );
			}
		}
		else if ( e.m_name.compare( L"Prop" ) == 0 )
		{
			if ( mReadingFrames == KEYFRAMES )
			{
				mTimelines.top().mTimelines.back().mKeyFrames.back().mProp.push_back( e.m_content );
			}
		}
		else if ( e.m_name.compare( L"EaseIn" ) == 0 )
		{
		}
		else if ( e.m_name.compare( L"EaseOut" ) == 0 )
		{
		}
		else if ( e.m_name.compare( L"EaseScale" ) == 0 )
		{
		}
		else if ( e.m_name.compare( L"XuiRecolorEffect" ) == 0 )
		{
		}
		else if ( e.m_name.compare( L"XuiCaret" ) == 0 )
		{
		}
		else if ( e.m_name.compare( L"XuiSoundXACT" ) == 0 )
		{
			XuiElement * el = new XuiElement;
			el->mType = XET_SOUNDXACT;
			result = el;
		}
		else if ( e.m_name.compare( L"XuiControl" ) == 0 )
		{
			XuiElement * el = new XuiElement;
			el->mType = XET_CONTROL;
			result = el;
		}
		else if ( e.m_name.compare( L"XuiSlider" ) == 0 )
		{
			XuiElement * el = new XuiSlider;
			result = el;
		}
		else if ( e.m_name.compare( L"XuiCommonList" ) == 0 )
		{
			XuiCommonList * list = new XuiCommonList;
			result = list;
		}
		else if ( e.m_name.compare( L"XuiTextPresenter" ) == 0 )
		{
			XuiElement * el = new XuiElement;
			el->mType = XET_TEXTPRESENTER;
			result = el;
		}
		else if ( e.m_name.compare( L"XuiImagePresenter" ) == 0 )
		{
			XuiElement * el = new XuiElement;
			el->mType = XET_IMAGEPRESENTER;
			result = el;
		}
		else if ( e.m_name.compare( L"XuiScrollEnd" ) == 0 )
		{
			XuiElement * el = new XuiElement;
			el->mType = XET_SCROLLEND;
			result = el;
		}
		else if ( e.m_name.compare( L"XuiEdit" ) == 0 )
		{
			XuiElement * el = new XuiEdit;
			el->mType = XET_EDIT;
			result = el;
		}
		else if ( e.m_name.compare( L"XuiCheckbox" ) == 0 )
		{
			XuiElement * el = new XuiCheckbox;
			result = el;
		}
		else if ( e.m_name.compare( L"XuiNineGrid" ) == 0 )
		{
			XuiElement * el = new XuiElement;
			result = el;
		}
		else if ( e.m_name.compare( L"XuiLabel" ) == 0 )
		{
			XuiElement * el = new XuiElement;
			el->mType = XET_LABEL;
			result = el;
		}
		else
		{
			assert( 0 && "Xui element not implemented..." );
		}
	}

	return result;
}

//
// TODO: MOST OF THESE TEXTURE ARE LOADED BY Global.GetResources()
//
LPDIRECT3DTEXTURE9 XuiLayer::GetTexture( std::wstring& texturePath )
{
	LPDIRECT3DTEXTURE9 texture = NULL;
	if ( texturePath.size() > 0 )
	{
		std::string s( texturePath.begin(), texturePath.end() );
		texture = Global.GetResources().GetTexture( s.c_str() );
		if ( !texture )
		{
			int dummy = 1;
		}
	}

	return texture;
}
//

void XuiLayer::ApplyProperties( XuiElement * el )
{
	el->mProperties = new FileProperties;
	*(el->mProperties) = mProperties;

	if ( el->mProperties->mImagePath.size() != 0 )
	{
		el->mTexture = GetTexture( el->mProperties->mImagePath );
		if ( el->mTexture )
		{
			el->mTexture->AddRef();
		}
	}

// TODO: avoid duplication?
	el->mPosition	= mProperties.mPosition;
	el->mWidth		= mProperties.mWidth;
	el->mHeight		= mProperties.mHeight;
	el->mId			= mProperties.mId;
	el->mShow		= mProperties.mShow;
	el->mText		= mProperties.mText;
	el->mTextColor	= mProperties.mTextColor;
	el->mEnabled	= mProperties.mEnabled;

	el->mRotation	= mProperties.mRotation;

	if ( el->mWidth == 0 && el->mTexture )
	{
		//el->mWidth = el->mTexture->Width;
		D3DSURFACE_DESC desc;
		el->mTexture->GetLevelDesc( 0, &desc );
		el->mWidth = desc.Width;
	}

	if ( el->mType == XET_FIGURE )
	{
		XuiFigure * fig = (XuiFigure *) el;
		fig->mPoints = mProperties.mFigurePoints;
		int dummy = 1;
	}
	else if ( el->mType == XET_TABSCENE )
	{
		XuiTabScene * ts = (XuiTabScene *) el;
		ts->mNumTabs = mProperties.mTabCount;
	}
	else if ( el->mType == XET_SLIDER )
	{
		XuiSlider *xs = (XuiSlider *) el;
		int pcnt = xs->CalculatePositionFromValue();
	}
	else if ( el->mType == XET_VISUAL && (int)el->mId.size() > 0 )
	{
		DWORD visualID = StringID::HashString( el->mId.c_str() );
		std::pair<DWORD, XuiVisual *> vme( visualID, (XuiVisual*)el );
		mVisual.mVisuals.insert( vme );
	}
}

//

typedef std::pair< std::wstring, XUI_ELEMENT_PROPERTY_TYPE > XuiPropLookup;

static XuiPropLookup PropertyType[] = 
{
	XuiPropLookup( L"Position",					XUI_EPT_VECTOR ),
	XuiPropLookup( L"Rotation",					XUI_EPT_QUATERNION ),
	XuiPropLookup( L"Pivot",					XUI_EPT_VECTOR ),
	XuiPropLookup( L"Scale",					XUI_EPT_VECTOR ),
	XuiPropLookup( L"Show",						XUI_EPT_BOOL ),
	XuiPropLookup( L"Opacity",					XUI_EPT_FLOAT ),
	XuiPropLookup( L"Width",					XUI_EPT_FLOAT ),
	XuiPropLookup( L"Height",					XUI_EPT_FLOAT ),
	XuiPropLookup( L"TextColor",				XUI_EPT_COLOR ),
	XuiPropLookup( L"Fill.FillType",			XUI_EPT_INTEGER ),
	XuiPropLookup( L"Fill.FillColor",			XUI_EPT_COLOR ),
	XuiPropLookup( L"Fill.Gradient.StopColor",	XUI_EPT_COLOR ),
	XuiPropLookup( L"Fill.Gradient.StopPos",	XUI_EPT_FLOAT ),
	XuiPropLookup( L"Fill.Translation",			XUI_EPT_VECTOR ),
	XuiPropLookup( L"Fill.Scale",				XUI_EPT_VECTOR ),
	XuiPropLookup( L"Fill.Rotation",			XUI_EPT_FLOAT ),
	XuiPropLookup( L"Stroke.StrokeColor",		XUI_EPT_COLOR ),
	XuiPropLookup( L"Stroke.StrokeWidth",		XUI_EPT_FLOAT ),
	XuiPropLookup( L"Font",						XUI_EPT_STRING ),
	XuiPropLookup( L"ImagePath",				XUI_EPT_STRING ),
	XuiPropLookup( L"Cue",						XUI_EPT_STRING ),
	XuiPropLookup( L"Volume",					XUI_EPT_FLOAT ),
	XuiPropLookup( L"State",					XUI_EPT_INTEGER ),
	XuiPropLookup( L"DropShadowColor",			XUI_EPT_COLOR ),
	XuiPropLookup( L"Text",						XUI_EPT_STRING ),
	XuiPropLookup( L"Anchor",					XUI_EPT_INTEGER ),
	XuiPropLookup( L"SizeMode",					XUI_EPT_INTEGER ),
	XuiPropLookup( L"Direction",				XUI_EPT_INTEGER ),
	XuiPropLookup( L"",							XUI_EPT_EMPTY )

};

//

XuiLayer::XuiElement * XuiLayer::FindChildElementRecursive( XuiElement * start, const std::wstring & searchID ) const
{
	XuiElement * result = NULL;

	std::stack< XuiElement * > elStack;
	elStack.push( start );

	while ( !elStack.empty() && !result )
	{
		XuiElement * el = elStack.top();
		elStack.pop();

		while ( el && !result )
		{
			if ( el->mId.compare( searchID ) == 0 )
			{
				result = el;
			}

			if ( el->mChild )
			{
				elStack.push( el->mChild );
			}

			el = el->mNext;
		}
	}

	return result;
}

void SetPropertyPointer( void** propPtr, HXUIOBJ obj, LPCWSTR propName )
{
	XuiLayer::XuiElement * el = (XuiLayer::XuiElement *) obj;

	if ( wcscmp( propName, L"Position" ) == 0 )
	{
		*propPtr = &(el->mPosition);
	}
	else if ( wcscmp( propName, L"Rotation" ) == 0 )
	{
		*propPtr = &(el->mRotation);
	}
	else if ( wcscmp( L"Pivot", propName ) == 0 )
	{
		*propPtr = &(el->mProperties->mPivot);
	}
	else if ( wcscmp( L"Scale", propName ) == 0 )
	{
		*propPtr = &(el->mProperties->mScale);
	}
	else if ( wcscmp( L"Show", propName ) == 0 )
	{
		*propPtr = &(el->mShow);
	}
	else if ( wcscmp( L"Opacity", propName ) == 0 )
	{
		*propPtr = &(el->mProperties->mOpacity);
	}
	else if ( wcscmp( L"Width", propName ) == 0 )
	{
		*propPtr = &(el->mWidth);
	}
	else if ( wcscmp( L"Height", propName ) == 0 )
	{
		*propPtr = &(el->mHeight);
	}
	else if ( wcscmp( L"TextColor", propName ) == 0 )
	{
		*propPtr = &(el->mTextColor);
	}
	else if ( wcscmp( L"Fill.FillType", propName ) == 0 )
	{
		*propPtr = NULL;
	}
	else if ( wcscmp( L"Fill.FillColor", propName ) == 0 )
	{
		*propPtr = &(el->mProperties->mFillColor);
	}
	else if ( wcscmp( L"Fill.Gradient.StopColor", propName ) == 0 )
	{
		*propPtr = NULL;
	}
	else if ( wcscmp( L"Fill.Gradient.StopPos", propName ) == 0 )
	{
		*propPtr = NULL;
	}
	else if ( wcscmp( L"Fill.Translation", propName ) == 0 )
	{
		*propPtr = NULL;
	}
	else if ( wcscmp( L"Fill.Scale", propName ) == 0 )
	{
		*propPtr = NULL;
	}
	else if ( wcscmp( L"Fill.Rotation", propName ) == 0 )
	{
		*propPtr = NULL;
	}
	else if ( wcscmp( L"Stroke.StrokeColor", propName ) == 0 )
	{
		*propPtr = NULL;
	}
	else if ( wcscmp( L"Stroke.StrokeWidth", propName ) == 0 )
	{
		*propPtr = NULL;
	}
	else if ( wcscmp( L"Font", propName ) == 0 )
	{
		*propPtr = &(el->mProperties->mFontName);
	}
	else if ( wcscmp( L"ImagePath", propName ) == 0 )
	{
		*propPtr = &(el->mProperties->mImagePath);
	}
	else if ( wcscmp( L"Cue", propName ) == 0 )
	{
		*propPtr = NULL;
	}
	else if ( wcscmp( L"Volume", propName ) == 0 )
	{
		*propPtr = NULL;
	}
	else if ( wcscmp( L"State", propName ) == 0 )
	{
		*propPtr = NULL;
	}
	else if ( wcscmp( L"DropShadowColor", propName ) == 0 )
	{
		*propPtr = &(el->mProperties->mDropShadowColor);
	}
	else if ( wcscmp( L"Text", propName ) == 0 )
	{
		*propPtr = &(el->mText);
	}
	else if ( wcscmp( L"Anchor", propName ) == 0 )
	{
		*propPtr = &(el->mProperties->mAnchor);
	}
	else if ( wcscmp( L"SizeMode", propName ) == 0 )
	{
		*propPtr = &(el->mProperties->mSizeMode);
	}
	else if ( wcscmp( L"Direction", propName ) == 0 )
	{
		*propPtr = NULL;
	}
}

//

void XuiLayer::ApplyTimelines( const TimelineDesc & tl, XuiElement * el )
{
	XUITimeline * xt = new XUITimeline;
	el->mTimeline = xt;
	el->mTimeline->m_hObj = (HXUIOBJ) el;

	if ( !tl.mNamedFrames.empty() )
	{
		xt->m_nLastFrame = -1;

		xt->m_nNumNamedFrames = tl.mNamedFrames.size();
		xt->m_pNamedFrames = new XUINamedFrame[xt->m_nNumNamedFrames];

		XUINamedFrame * dst = xt->m_pNamedFrames;
		for ( int i = 0; i < xt->m_nNumNamedFrames; i++, dst++ )
		{
			const NamedFrame & src = tl.mNamedFrames[i];
			dst->m_dwFrame	= src.mTime;
			dst->m_szName	= wcsdup( src.mName.c_str() );	// XXX THIS LEAKS!!!
			if ( !src.mCommand.empty() )
			{
				if ( src.mCommand.compare( L"stop" ) == 0 )
				{
					dst->m_nCommand	= XUI_COMMAND_STOP;
					dst->m_nTargetFrame = -1;
				}
				else if ( src.mCommand.compare( L"play" ) == 0 )
				{
					dst->m_nCommand = XUI_COMMAND_PLAY;
					dst->m_nTargetFrame = -1;
				}
				else if ( src.mCommand.compare( L"gotoandplay" ) == 0 )
				{
					dst->m_nCommand = XUI_COMMAND_GOTOANDPLAY;
				}
				else if ( src.mCommand.compare( L"goto" ) == 0 )
				{
					dst->m_nCommand = XUI_COMMAND_GOTO;
				}
				else if ( src.mCommand.compare( L"gotoandstop" ) == 0 )
				{
					dst->m_nCommand = XUI_COMMAND_GOTOANDSTOP;
				}
				else
				{
					ASSERT( 0 );
				}

			// fixup command target, which references a named frame by name
				switch ( dst->m_nCommand )
				{
				case XUI_COMMAND_GOTO:
				case XUI_COMMAND_GOTOANDPLAY:
				case XUI_COMMAND_GOTOANDSTOP:
					{
						int cnt = 0;
						NamedFramesList::const_iterator it = tl.mNamedFrames.begin();
						for ( ; it != tl.mNamedFrames.end(); ++it, cnt++ )
						{
							const NamedFrame & nf = *it;
							if ( src.mCommandParams.compare( nf.mName ) == 0 )
							{
								dst->m_nTargetFrame = cnt;
								break;
							}
						}
						if ( it == tl.mNamedFrames.end() )
						{
							int dummy = 1;
						}
					}
					break;
				}
			}
			else
			{
				dst->m_nCommand = XUI_COMMAND_PLAY;
				dst->m_nTargetFrame	 = -1;
			}			
		}
	}

	if ( tl.mTimelines.empty() )
	{
		if ( !LoadingVisuals )
		{
			int dummy = 1;
		}
	}
	else
	{
		el->mTimeline->m_nNumTimelines = tl.mTimelines.size();
		el->mTimeline->m_pTimelines = new XUISubtimeline[el->mTimeline->m_nNumTimelines];

		el->mTimeline->m_nAnimLength = tl.mTimelines[0].mKeyFrames.back().mTime;

		XUISubtimeline * dst = el->mTimeline->m_pTimelines;
		std::vector<Timeline>::const_iterator it = tl.mTimelines.begin();
		for ( ; it != tl.mTimelines.end(); ++it, dst++ )
		{
			const Timeline & src = *it;

		// find the object - first search in local hierarchy only
			XuiElement * topParent = el;
			dst->m_hObj = FindChildElementRecursive( topParent, src.mId );
			// should never be NULL, but sometimes it is...
			if ( dst->m_hObj == NULL )
			{
			// didn't find it - search entire scene? not sure if this is correct.
				topParent = el;
				while ( topParent->mParent )
				{
					topParent = topParent->mParent;
				}
				dst->m_hObj = FindChildElementRecursive( topParent, src.mId );

				int dummy = 1;
			}

			dst->m_nNumKeyFrames		= src.mKeyFrames.size();
			dst->m_pKeyFrames			= new XUIKeyFrame[dst->m_nNumKeyFrames];

			dst->m_nNumProps			= src.mProp.size();
			dst->m_pProps				= new XUISubtimelineProp[dst->m_nNumProps];

			// src.mProp.mId specifies the name of the object that this timeline affects.

			int pi = 0;
			std::list<std::wstring>::const_iterator pt = src.mProp.begin();
			for ( ; pt != src.mProp.end(); ++pt, pi++ )
			{
				const std::wstring & prop	= *pt;

			// look up the property type by name
				int propLookupIndex = 0;
				const XuiPropLookup * propLookup = PropertyType + propLookupIndex++;
				while ( propLookup->first.size() > 0 )
				{
					if ( propLookup->first.compare( prop ) == 0 )
					{
						break;
					}
					propLookup = PropertyType + propLookupIndex++;
				}

				if ( propLookup->second == XUI_EPT_EMPTY )
				{
					continue;
				}

				XUIElementPropDef * propDef = new XUIElementPropDef;
				memset( propDef, 0, sizeof( *propDef ) );
				propDef->dwId		= 0;			
				propDef->szPropName = wcsdup( prop.c_str() );		// XXX LEAKS!!!
				propDef->dwOffset	= pi;
				propDef->Type		= propLookup->second;

				SetPropertyPointer( &propDef->propPtr, dst->m_hObj, propDef->szPropName );

				dst->m_pProps[pi].m_nIndex			= pi;
				dst->m_pProps[pi].m_pObj			= NULL;
				dst->m_pProps[pi].m_pPropDef		= propDef;
			}

		// copy keyframes
			XUIKeyFrame * kdst = dst->m_pKeyFrames;
			std::list<KeyFrameDesc>::const_iterator jt = src.mKeyFrames.begin();
			for ( ; jt != src.mKeyFrames.end(); ++jt, kdst++ )
			{
				const KeyFrameDesc & ksrc = *jt;
				kdst->m_dwFrame = ksrc.mTime;
				kdst->m_pPropVals = new XUIElementPropVal[dst->m_nNumProps];				

				int pi = 0;
				std::list<std::wstring>::const_iterator kpt = ksrc.mProp.begin();
				for ( ; kpt != ksrc.mProp.end(); ++kpt, pi++ )
				{
					const std::wstring & prop = *kpt;

					XUIElementPropVal * propVal = kdst->m_pPropVals + pi;

					propVal->type = dst->m_pProps[pi].m_pPropDef->Type;

					Vector4 vec;
					switch ( propVal->type )
					{
						case XUI_EPT_BOOL:
							{
								bool bval;
								from_wstring<bool>( bval, prop, std::boolalpha );
								propVal->bVal = bval;
							}
							break;
						case XUI_EPT_INTEGER:
							from_wstring<int>( propVal->nVal, prop, std::dec );
							break;
						case XUI_EPT_UNSIGNED:
							from_wstring<unsigned int>( propVal->uVal, prop, std::dec );
							break;
						case XUI_EPT_FLOAT:
							ParseVector( prop, &vec );
							propVal->fVal = vec.x;
							break;
						case XUI_EPT_STRING:
							propVal->szVal = wcsdup( prop.c_str() );
							break;
						case XUI_EPT_COLOR:						
							from_wstring<unsigned int>( propVal->uVal, prop, std::hex );
							break;
						case XUI_EPT_VECTOR:
							ParseVector( prop, &vec );
							propVal->vecVal.x = vec.x;
							propVal->vecVal.y = vec.y;
							propVal->vecVal.z = vec.z;
							break;
						case XUI_EPT_QUATERNION:
							ParseVector( prop, &vec );
							propVal->quatVal.x = vec.x;
							propVal->quatVal.y = vec.y;
							propVal->quatVal.z = vec.z;
							propVal->quatVal.w = vec.w;
							break;
						case XUI_EPT_OBJECT:
						case XUI_EPT_CUSTOM:
#ifdef _DEBUG
							__asm int 3;
#endif
							break;
	
					}
				}
			}

			dst->m_nInitialFrameOffset	= 0;
			dst->m_state;
		}
	}

	bool isSlider = false;
	XuiElement * parent = el;
	while ( parent && !isSlider )
	{
		if ( parent->mType == XET_SLIDER )
		{
			isSlider = true;
		}
		parent = parent->mParent;
	}

	if ( xt && !gLoadingVisuals && !isSlider )
	{
	// first check for standard named frames. otherwise, start at frame 0.
		HXUIOBJ hObj = (HXUIOBJ) el;

		XUINamedFrame * nf0;
		XUINamedFrame * nf1;
		if ( el->mType == XET_CHECKBOX && XuiCheckboxIsChecked( hObj ) )
		{
			nf0 = XUITimeline_FindNamedFrame( xt, L"NormalCheck" );
			nf1 = XUITimeline_FindNamedFrame( xt, L"EndNormalCheck" );
		}
		else if ( el->mEnabled )
		{
			nf0 = XUITimeline_FindNamedFrame( xt, L"Normal" );
			nf1 = XUITimeline_FindNamedFrame( xt, L"EndNormal" );
		}
		else
		{
			nf0 = XUITimeline_FindNamedFrame( xt, L"NormalDisable" );
			nf1 = XUITimeline_FindNamedFrame( xt, L"EndNormalDisable" );
		}
		if ( nf0 && nf1 )
		{
			XuiElementPlayTimeline( hObj, nf0->m_dwFrame, nf0->m_dwFrame, nf1->m_dwFrame, false, false );
		}
		else
		{
			XUITimeline_GotoFrame( xt, 0 );
			if ( xt->m_state.m_nState )
			{
				xt->m_state.m_nRangeStart = 0;
				if ( xt->m_nNumTimelines )
				{
					xt->m_state.m_nRangeEnd = xt->m_nAnimLength;
				}
				AddTimeline( xt );
			}
		}
	}
}

//

void XuiLayer::ProcessElementTree( Screen * screen )
{
	std::stack<XuiElement *> elementStack;
	elementStack.push( screen );

	while ( !elementStack.empty()  )
	{
		XuiElement * xe = elementStack.top();
		elementStack.pop();

		while ( xe )
		{
			if ( xe->mType == XET_TABSCENE )
			{
			// setup tabs
				XuiTabScene * ts = (XuiTabScene *) xe;
				for ( int i = 0; i < ts->mNumTabs; i++ )
				{
					wchar_t tabName[16];
					swprintf( tabName, L"Tab%d", i+1 );

					XuiElement * c = xe->mChild;
					while ( c )
					{
						if ( ( c->mType == XET_SCENE ) && ( c->mId.compare( tabName) == 0 ) )
						{
							ts->mTabs.push_back( c );
							c->mShow = ( i == 0 );
							break;
						}
						c = c->mNext;
					}
				}
			}

			// make visual ids
			CreateVisualID( xe );

			// make fonts
			CreateFonts( xe );

			if ( xe->mVisualID )
			{
				XuiVisual * xuiVis = mVisual.mVisuals[ xe->mVisualID ];
				if ( xuiVis )
				{
				// XuiSceneBlank is interfering with other things - not sure how default visual timelines are supposed
				// to interact with element timelines...
					if ( xuiVis->mId.compare( L"XuiSceneBlank" ) != 0 )
					{
						std::list<FileElement> elementList;
						std::list<FileElement>::const_iterator it = xuiVis->mFileElement->m_children.begin();
						++it;	// skip visual properties
						for ( ; it != xuiVis->mFileElement->m_children.end(); ++it )
						{
							elementList.push_back( *it );
						}
						mCreatingVisualElements = true;
						CreateElements( NULL, elementList, xe );
						mCreatingVisualElements = false;

						XuiElement * c = xe->mChild;
						while ( c )
						{
							if ( c->mType == XET_TEXTPRESENTER )
							{
								xe->mTextPresenter = c;
								break;
							}
							c = c->mNext;
						}

					}
				}
			}

			if ( xe->mChild )
			{
				elementStack.push( xe->mChild );
			}

			xe = xe->mNext;
		}
	}

// prune properties nodes
	elementStack.push( screen );
	while ( !elementStack.empty() )
	{
		XuiElement * xe = elementStack.top();
		elementStack.pop();

		XuiElement * prev = NULL;

		while ( xe )
		{
			XuiElement * parent = xe->mParent;
			XuiElement * next	= xe->mNext;
			XuiElement * child	= xe->mChild;

			if ( xe->mType == XET_PROPS )
			{
			// unlink properties node from the tree
				if ( child )
				{
					int dummy = 1;
				}

				if ( prev )
				{
					prev->mNext = next;
				}

				if ( parent && ( parent->mChild == xe ) )
				{
					parent->mChild = next;
				}
				
			//  now delete it
				delete xe;
				xe = NULL;
			}

			if ( child )
			{
				elementStack.push( child );
			}

			prev	= xe;
			xe		= next;
		}
	}

// adjust common list
	elementStack.push( screen );
	while ( !elementStack.empty() )
	{
		XuiElement * xe = elementStack.top();
		elementStack.pop();

		XuiElement * prev = NULL;

		while ( xe )
		{
			if ( xe->mProperties && xe->mProperties->mAnchor != 0 )
			{
			// store off anchor offsets here
				xe->mAnchorRightOffset	= (int) xe->mParent->mWidth - int( xe->mWidth );
				xe->mAnchorBottomOffset = (int) xe->mParent->mHeight - int( xe->mHeight );
			}

			if ( xe->mType == XET_COMMON_LIST )
			{
			// reposition list items.
				std::vector<XuiElement *> items;

				XuiElement * c = xe->mChild;
				while ( c )
				{
					if ( c->mType == XET_LIST_ITEM )
					{
						items.push_back( c );
					}

					c = c->mNext;
				}

				float cx = xe->mWidth * 0.5f;
				float cy = xe->mHeight * 0.5f;

				items[0]->mPosition.y = cy - items[0]->mHeight * 0.5f;

				int nItems = items.size();
				for ( int i = 1; i < nItems; i++ )
				{
					XuiElement * item = items[i];
					XuiElement * prevItem = items[i-1];
					item->mPosition.x += prevItem->mPosition.x + prevItem->mWidth + prevItem->mProperties->mInterItemSpacing.x;

					item->mPosition.y = cy - item->mHeight * 0.5f;
				}
			}

			if ( xe->mType == XET_LIST )
			{

			// reposition list items.
				std::vector<XuiElement *> items;

				XuiElement * c = xe->mChild;
				while ( c )
				{
					if ( c->mType == XET_LIST_ITEM )
					{
						items.push_back( c );
					}

					c = c->mNext;
				}


				float cx = 0.0f;//xe->mWidth * 0.5f;
				float cy = 0.0f;//xe->mHeight * 0.5f;

				int nItems = items.size();

				if ( nItems )
				{
					items[0]->mPosition.x = cx;
					items[0]->mPosition.y = cy;
				}
				for ( int i = 1; i < nItems; i++ )
				{
					XuiElement * item = items[i];
					XuiElement * prevItem = items[i-1];
					item->mPosition.x = cx;

					item->mPosition.y += prevItem->mPosition.y + prevItem->mHeight + prevItem->mProperties->mInterItemSpacing.y;
				}
			}
			else if ( xe->mType == XET_FIGURE )
			{
				XuiFigure * xf = (XuiFigure*) xe;

				float xMin = FLT_MAX;
				float xMax = FLT_MIN;
				float yMin = FLT_MAX;
				float yMax = FLT_MIN;
				for ( int i = 0; i < xf->mPoints.size(); i++ )
				{
					xMin = __min( xMin, xf->mPoints[i].mPoint.x );
					xMax = __max( xMax, xf->mPoints[i].mPoint.x );
					yMin = __min( yMin, xf->mPoints[i].mPoint.y );
					yMax = __max( yMax, xf->mPoints[i].mPoint.y );
				}

				xf->mPointsWidth = xMax - xMin;
				xf->mPointsHeight = yMax - yMin;
			}

			if ( xe->mChild )
			{
				elementStack.push( xe->mChild );
			}

			prev	= xe;
			xe		= xe->mNext;
		}
	}
}

//
void XuiLayer::CreateVisualID( XuiElement *el )
{
	if ( el->mProperties && (int)el->mProperties->mVisual.size() > 0 )
	{
		el->mVisualID = StringID::HashString( el->mProperties->mVisual.c_str() );
	}
}

//

void XuiLayer::FixupTimelines( void )
{
	std::list<XuiElement*>::iterator it = mFixupElements.begin();
	for ( ; it != mFixupElements.end(); ++it )
	{
		XuiElement * el = *it;

		XuiElement * topParent = el;
		while ( topParent->mParent )
		{
			topParent = topParent->mParent;
		}

		if ( el->mTimeline )	// should always be true
		{
			el->mTimeline->m_hObj;	// do we ever assign this?

			XUISubtimeline * sub = el->mTimeline->m_pTimelines;
			for ( int i = 0; i < el->mTimeline->m_nNumTimelines; i++, sub++ )
			{
//				sub->m_hObj = FindChildElementRecursive( topParent, src.mId );			
			}
		}
	}
}

//

void XuiLayer::CloneChildren( XuiLayer::XuiElement * dst, XuiLayer::XuiElement * src )
{
	XuiElement * c = src->mChild;
	while ( c )
	{
		XuiElement * clone = c->Clone();
		clone->mParent	= dst;
		clone->mNext	= NULL;

		if ( dst->mChild )
		{
			XuiElement * pc = dst->mChild;
			while ( pc->mNext )
			{
				pc = pc->mNext;
			}
			pc->mNext = clone;
		}
		else
		{
			dst->mChild = clone;
		}

		if ( c->mChild )
		{
			CloneChildren( clone, c );
		}

		c = c->mNext;
	}
}

//

void XuiLayer::CreateFonts( XuiElement *el )
{
	std::wstring fontName;
	float fontPointSize;
	unsigned int textColor;

	// are we overriding a font in a visual?
	// I believe a visual's text presenter is overridden if
	// there is a fontname specified in the XuiElement's data
	if ( el && el->mProperties && (int)el->mProperties->mFontName.size() > 0 )
	{
		fontName = el->mProperties->mFontName;
		fontPointSize = el->mProperties->mPointSize;

		// probably need to check and make sure textcolor has been initialized
		textColor = el->mProperties->mTextColor;
	}
	else if ( el && el->mVisualID )
	{
		XuiVisual * xuiVis = mVisual.mVisuals[ el->mVisualID ];
		if ( xuiVis )
		{
		// find a text presenter if one exists
		// It may be that the various XuiElements need to keep pointers to
		// there Visuals, but for now use a map and element visual id.
			XuiElement *child = xuiVis->mChild;
			while( child )
			{
				if ( child->mType == XET_TEXTPRESENTER )
				{
					// it is possible that mFontName is not specified in the XET_TEXTPRESENTER
					// but that a pointsize is
					// if mFontName = "" 
					// when the fontName is null, the fontID for the element is 0 and
					// the layer's GetFont( XuiElement* el ) will return the default font
					// which is stored in layer.mFont
					fontName = child->mProperties->mFontName;
					fontPointSize = child->mProperties->mPointSize;
					textColor = child->mProperties->mTextColor;
					break;
				}
				child = child->mNext;
			}
		}
	}
	
	if ( el && el->mProperties && fontName.size() > 0 )
	{
		//	const char* fontFileName = "Fonts\\Arial_12";

		std::wstring filename( L"Fonts\\" );
		filename += fontName;

		int pointSize = fontPointSize > 0.0f ? (int)fontPointSize : 12;

		WCHAR v[10];
		_itow( pointSize, v, 10 );

		filename += L"_";
		filename += v;

		// need to remove ( ... ) from fontName
		int first = filename.find_first_of('(');
		int second = filename.find_first_of(')');
		
		if ( first >= 0 && second >= 0 )
		{
			// make filename
			std::wstring f1 = filename.substr( 0, first );
			std::wstring f2 = filename.substr( second + 1, (int)filename.size() - second );

			filename.clear();

			int pos = f1.size() - 1;
			WCHAR sp = f1.c_str()[ pos ];
			while ( sp == ' ' )
			{
				pos--;
				sp = f1.c_str()[ pos ];
			}

			std::wstring f1a = f1.substr( 0, pos+1 );
			int f1asize = f1a.size();
			int f2size = f2.size();

			filename = f1a;
			filename += f2;
		}

		DWORD hashID= StringID::HashString( filename.c_str() );

		std::map< DWORD, ATG::Font *>::const_iterator it;
		it = mFontMap.find( hashID );	

		// if font doesn't exist, create a font and add to map
		if ( it == mFontMap.end() )
		{
			typedef std::pair < DWORD, ATG::Font *> FONT_PAIR;

			ATG::Font *font = new Font();

			CHAR s[256];
			//int max = (int)filename.size() > 80 ? 80 : (int)filename.size(); 
			int nbytes = wcstombs( s, filename.c_str(), 256 );

			if ( font->Create( s ) == S_OK )
			{
				// if created successfully 
				el->mFontID = hashID;
				mFontMap.insert( FONT_PAIR( hashID, font ) );
				el->mTextColor = textColor;
			}
			else
			{
				Debug::Print( "no FONT %s\n", s );
			}
		}
		else
		{
			el->mFontID = hashID;
			el->mTextColor = textColor;
		}
	}
}

//

void XuiLayer::Notify( XUINotify * pNotify, XUIObjectMethods & methods, XuiElement * xe, HXUIOBJ hObjSource )
{
	HXUIOBJ hObj = (HXUIOBJ) xe;

	XUIMessage xuiMsg;
	XuiMessage( &xuiMsg, XM_NOTIFY );

	XUINotify outerNotify;
	XuiNotify( &xuiMsg, &outerNotify, pNotify->dwNotify, hObjSource );

	outerNotify.pvData = pNotify;

	methods.ObjectProc( hObj, &xuiMsg, xe->mCustomClass );

}

//

HRESULT	XuiLayer::SendMessage( HXUIOBJ obj, XUIMessage * msg )
{
	HRESULT result;

	switch ( msg->dwMessage )
	{
	case XM_RENDER:
		result = S_OK;
		break;
	default:
		{
			XuiElement * xe = (XuiElement*) obj;
			if ( xe )
			{
				Message( msg, xe );
				result = S_OK;
			}
			else
			{
				result = E_FAIL;
			}
		}
	}

	return result;
}

//

bool XuiLayer::Message( XUIMessage * msg, XuiElement * xe )
{
	HXUIOBJ hObj = (HXUIOBJ) xe;

	if ( xe->mTimeline )
	{
		int startFrame = -1;
		int endFrame = -1;

		switch ( msg->dwMessage )
		{
		case XM_SET_FOCUS:
			{
				XUINamedFrame * nf0( NULL );
				XUINamedFrame * nf1( NULL );

				if ( xe->mType == XET_CHECKBOX && XuiCheckboxIsChecked( hObj ) )
				{
					nf0 = XUITimeline_FindNamedFrame( xe->mTimeline, L"FocusCheck" );
					nf1 = XUITimeline_FindNamedFrame( xe->mTimeline, L"EndFocusCheck" );
				}
				else if ( xe->mEnabled )
				{
					nf0 = XUITimeline_FindNamedFrame( xe->mTimeline, L"Focus" );
					nf1 = XUITimeline_FindNamedFrame( xe->mTimeline, L"EndFocus" );
				}
				else
				{
					nf0 = XUITimeline_FindNamedFrame( xe->mTimeline, L"FocusDisable" );
					nf1 = XUITimeline_FindNamedFrame( xe->mTimeline, L"EndFocusDisable" );
				}
				
				if ( nf0 && nf1 )
				{
					startFrame = nf0->m_dwFrame;
					endFrame = nf1->m_dwFrame;
				}
			}
			break;
		case XM_KILL_FOCUS:
			{
				XUINamedFrame * nf0 = XUITimeline_FindNamedFrame( xe->mTimeline, L"KillFocus" );
				XUINamedFrame * nf1 = XUITimeline_FindNamedFrame( xe->mTimeline, L"EndKillFocus" );
				if ( !nf0 || !nf1 )
				{
					if ( xe->mType == XET_CHECKBOX && XuiCheckboxIsChecked( hObj ) )
					{
						nf0 = XUITimeline_FindNamedFrame( xe->mTimeline, L"NormalCheck" );
						nf1 = XUITimeline_FindNamedFrame( xe->mTimeline, L"EndNormalCheck" );
					}
					else if ( xe->mEnabled )
					{
						nf0 = XUITimeline_FindNamedFrame( xe->mTimeline, L"Normal" );
						nf1 = XUITimeline_FindNamedFrame( xe->mTimeline, L"EndNormal" );
					}
					else
					{
						nf0 = XUITimeline_FindNamedFrame( xe->mTimeline, L"NormalDisable" );
						nf1 = XUITimeline_FindNamedFrame( xe->mTimeline, L"EndNormalDisable" );
					}
				}

				if ( nf0 && nf1 )
				{
					startFrame = nf0->m_dwFrame;
					endFrame = nf1->m_dwFrame;
				}
			}
			break;
		}

		if ( startFrame != -1 && endFrame != -1 )
		{
			XuiElementPlayTimeline( hObj, startFrame, startFrame, endFrame, false, false );
		}
	}

	bool done = false;
	while ( xe && !done )
	{	
		if ( xe->mXuiClass )
		{
			done = xe->mXuiClass->Methods.ObjectProc( (HXUIOBJ) xe, msg, xe->mCustomClass );
		}

		xe = xe->mParent;
	}
		
	return ( msg->bHandled != 0 );
}

bool XuiLayer::Message( WORD msg, XUIObjectMethods & methods, XuiElement * xe, void * data )
{
	bool result = false;

	HXUIOBJ hObj = (HXUIOBJ) xe;

	XUIMessage xmsg;
	xmsg.dwMessage	= msg;
	xmsg.bHandled	= FALSE;
	xmsg.pvData		= NULL;

	switch ( msg )
	{
		case XM_SET_FOCUS:
		{
			XUIMessageSetFocus subMsg;
			xmsg.pvData = &subMsg;
			methods.ObjectProc( hObj, &xmsg, xe->mCustomClass );
			result = xmsg.bHandled != 0;
			break;
		}
		case XM_KILL_FOCUS:
		{
			XUIMessageKillFocus subMsg;
			xmsg.pvData = &subMsg;
			methods.ObjectProc( hObj, &xmsg, xe->mCustomClass );
			result = xmsg.bHandled != 0;
			break;
		}
		case XM_CONTROL_NAVIGATE:
			//Debug::Print("XM_CONTROL_NAVIGATE\n");
			break;

		case XM_NAV_RETURN:
		{
			XUIMessageNavReturn subMsg;
			xmsg.pvData = &subMsg;
			methods.ObjectProc( hObj, &xmsg, xe->mCustomClass );
			result = xmsg.bHandled != 0;
			break;
		}

		case XM_INIT:
		{
			XUIMessageInit subMsg;
			subMsg.pvInitData	= data;
			xmsg.pvData = &subMsg;

			methods.ObjectProc( hObj, &xmsg, xe->mCustomClass );
			result = xmsg.bHandled != 0;
			break;
		}
		case XM_DESTROY:
		{
			methods.ObjectProc( hObj, &xmsg, xe->mCustomClass );	
			result = xmsg.bHandled != 0;
			break;
		}
		case XM_RENDER:
		{
			methods.ObjectProc( hObj, &xmsg, xe->mCustomClass );
			result = xmsg.bHandled != 0;
			break;
		}
		case XM_GET_SOURCE_TEXT:
		{
			XUIMessageGetSourceText subMsg;
			subMsg.iData = 0;
			xmsg.pvData = &subMsg;
			methods.ObjectProc( hObj, &xmsg, xe->mCustomClass );
			result = xmsg.bHandled != 0;
			break;
		}
		case XM_GET_ITEMCOUNT:
		{
			XUIMessageGetItemCount subMsg;
			xmsg.pvData = &subMsg;
			methods.ObjectProc( hObj, &xmsg, xe->mCustomClass );
			result = xmsg.bHandled != 0;
			break;
		}

		case XM_KEYDOWN:
		{
			XUIMessageInput subMsg;
			xmsg.pvData = &subMsg;
			methods.ObjectProc( hObj, &xmsg, xe->mCustomClass );
			result = xmsg.bHandled != 0;
			break;
		}

	default:
#ifdef _DEBUG
		__asm int 3;
#endif
		break;
	}

	return result;
}

//

HXUIOBJ XuiLayer::CreateCustomClasses( Screen * screen, void * init )
{
// walk scene elements, creating custom classes as necessary
	HXUIOBJ result = NULL;

	std::stack<XuiElement *> classOverrideStack;
	std::stack<XuiElement *> elementStack;
	elementStack.push( screen );

	while ( !elementStack.empty()  )
	{
		XuiElement * xe = elementStack.top();
		elementStack.pop();

		while ( xe )
		{
			if ( xe->mType == XET_SCENE )
			{
				if ( result == NULL )
				{
					result = xe;
				}
			}

			if ( xe->mProperties && !xe->mProperties->mClassOverride.empty() )
			{
				classOverrideStack.push( xe );
			}
			else if ( xe->mType == XET_COMMON_LIST )
			{
			// gotta provide our own class override implementatino for XuiCommonList
				xe->mProperties->mClassOverride = L"CommonList";
				classOverrideStack.push( xe );
			}

			if ( xe->mChild )
			{
				elementStack.push( xe->mChild );
			}

			xe = xe->mNext;
		}
	}

	while ( !classOverrideStack.empty() )
	{
		XuiElement * xe = classOverrideStack.top();
		classOverrideStack.pop();

		InstantiateCustomClass( screen, init, xe );
	}

	return result;
}

//
void	XuiLayer::InstantiateCustomClass( Screen * screen, void * init, XuiElement * xe )
{
	IntXuiClassMap::iterator it = mClassMap.find( xe->mProperties->mClassOverride );
	if ( it != mClassMap.end() )
	{
		IntXuiClassMap::value_type & element = *it;
		xe->mHClass = (HXUICLASS) &element;
		if ( xe->mHClass == 0 )
		{
#ifdef _DEBUG
			__asm int 3;
#endif
		}

		xe->mXuiClass = it->second;

		HXUIOBJ hObj = (HXUIOBJ) xe;

		it->second->Methods.CreateInstance( hObj, (void **) &(xe->mCustomClass) );

		if ( xe->mCustomClass )
		{
			Message( XM_INIT, xe->mXuiClass->Methods, xe, init );
		}
	}
	else
	{
//		Debug::Print( "XuiLayer: Can't find class override '%ls'.\n", xe->mProperties->mClassOverride.c_str() );
	}
}

//
void	XuiLayer::Reset()
{
	if ( mMouseOverElement )
	{
		// kill whatever object has focus
		ElementSetFocus( 0 );

		//XUIMessage killMsg;
		//killMsg.dwMessage = XM_KILL_FOCUS;
		//killMsg.pvData = (HXUIOBJ)mMouseOverElement;
		//Message( &killMsg, mMouseOverElement );
	}

	mLastPressedElement = NULL;
	mMouseOverElement = NULL;
}


HXUIOBJ XuiLayer::CreateSceneFromFile( const char * scenepath, void * init )
{
	Screen * screen = ParseFile( scenepath );

	CreateCustomClasses( screen, init );

// need to return root-level scene? i.e., first child of canvas
	XuiElement * rootScene = NULL;

	std::stack<XuiElement *> elStack;
	elStack.push( screen->mChild );

	while ( !elStack.empty() && !rootScene )
	{
		XuiElement * c = elStack.top();
		elStack.pop();

		while ( c )
		{
			if ( c->mType == XET_SCENE )
			{
				rootScene = c;
				break;
			}

			if ( c->mChild )
			{
				elStack.push( c->mChild );
			}

			c = c->mNext;
		}
	}

//	Debug::Print( "XUI scene created: %s\n", scenepath );
	return (HXUIOBJ) rootScene;
	//return (HXUIOBJ) screen;
}

//


HRESULT XuiLayer::CreateSkinFromFile( const char * skinpath )
{
	LoadingVisuals = true;

	Visual * visual = ParseSkinFile( skinpath );

	LoadingVisuals = false;

	return S_OK;
}
//

HRESULT XuiLayer::ElementSetOpacity( HXUIOBJ obj, float opacity )
{
	HRESULT result;
	XuiElement * xe = (XuiElement *) obj;
	if ( xe->mProperties )
	{
		xe->mProperties->mOpacity = opacity;
		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}
	return result;
}

//

HRESULT XuiLayer::ElementSetShow( HXUIOBJ obj, bool visible )
{
	HRESULT result = E_FAIL;
	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		xe->mShow = visible;
		result = S_OK;
	}
	return result;
}

//

HRESULT	XuiLayer::TextElementObscureText( HXUIOBJ obj, WCHAR c )
{
	HRESULT result = E_FAIL;
	XuiElement * xe = (XuiElement*) obj;
	if ( xe )
	{
		xe->mTextHideCharacter = c;

		result = S_OK;
	}
	return result;
}

//

HRESULT	XuiLayer::TextElementSetMaxTextLength( HXUIOBJ obj, int maxLen )
{
	HRESULT result = S_OK;

	XuiElement * xe = (XuiElement*) obj;
	if ( xe && xe->mType == XET_EDIT )
	{
		XuiEdit * edit = (XuiEdit*) xe;
		edit->mMaxTextLen = maxLen;
	}

	return result;
}

//

HRESULT	XuiLayer::TextElementMeasureText( HXUIOBJ obj, const WCHAR * text, XUIRect * rect )
{
	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		float w, h;
		mFont->GetTextExtent( text, &w, &h, 0 );

		Vector3 pos = xe->mPosition;
		XuiElement * parent = xe->mParent;
		while ( parent )
		{
			pos += parent->mPosition;
			parent = parent->mParent;
		}

		float cx = pos.x + w * 0.5f;
		float cy = pos.y + h * 0.5f;

		float drawX = cx - w * 0.5f;
		float drawY = cy - h * 0.5f;

		rect->left = drawX;
		rect->bottom = drawY;
		rect->right = drawX + w;
		rect->top = rect->bottom - h;
	}
	return S_OK;
}

HRESULT XuiLayer::TextElementSetText( HXUIOBJ obj, const WCHAR * text )
{
	HRESULT result = E_FAIL;
	XuiText * xe = (XuiText *) obj;
	if ( xe )
	{
		xe->mText = text;

		if ( xe->mTextHideCharacter )
		{
			xe->mHiddenText.clear();
			for ( int i = 0; i < xe->mText.length(); i++ )
			{
				xe->mHiddenText.push_back( xe->mTextHideCharacter );
			}
		}

		// it's possible that this is an edit control and if that is 
		// the case, we currently don't want to split the text in the 
		// edit control into lines
		if ( xe->mType == XET_TEXT )
		{
			xe->SplitTextIntoLines( *this );
		}

		result = S_OK;
	}
	return result;
}

//

LPCWSTR XuiLayer::TextElementGetText( HXUIOBJ obj )
{
	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		return xe->mText.c_str();
	}

	return NULL;
}
//

void XuiLayer::ImageElementSetImagePath( HXUIOBJ obj, const WCHAR * path )
{
	XuiElement * el = (XuiElement *) obj;
	if ( el )
	{
		assert( el->mProperties );

		if ( path == NULL )
		{
			el->mProperties->mImagePath.clear();
			if ( el->mTexture )
			{
				el->mTexture->Release();
				el->mTexture = NULL;
			}
		}
		else if ( el->mProperties->mImagePath.compare( path ) != 0 )
		{
			if ( el->mTexture )
			{
				el->mTexture->Release();
				el->mTexture = NULL;
			}

			el->mProperties->mImagePath = path;

			el->mTexture = GetTexture( el->mProperties->mImagePath );
			if ( el->mTexture )
			{
				el->mTexture->AddRef();
			}
		}
	}
}

//

HRESULT XuiLayer::DestroyObject( HXUIOBJ obj )
{
	XuiElement * el = (XuiElement * ) obj;
	if ( el )
	{
		if ( el->mZeroIfValid != 0 )
		{
			return S_OK;
		}

		XuiElement * pp = mPressingElement;

		while ( pp )
		{
			if ( el == pp )
			{
				mPressingElement = NULL;
				break;
			}
			pp = pp->mParent;
		}

		XuiElement * mo = mMouseOverElement;
		while ( mo )
		{
			if ( el == mo )
			{
				mMouseOverElement = NULL;
				break;
			}
			mo = mo->mParent;
		}

		XuiElement* fe = (XuiElement*) mFocusObj;
		while ( fe )
		{
			if ( el == fe )
			{
				mFocusObj = NULL;
				break;
			}
			fe = fe->mParent;
		}
		
		if ( el->mType == XET_SCREEN )
		{
			Screen * screen = (Screen *) el;
			RemoveScreen( screen );
			delete screen;
		}
		else if ( el->mType == XET_SCENE )
		{
			if ( el->mParent && el->mParent->mType == XET_CANVAS )
			{
				Screen * screen = GetScreenFromElement( el );
				RemoveScreen( screen );
				delete screen;
			}
		}
		else
		{
		// remove element & it's children from tree

			XuiElement * parent = el->mParent;
			if ( parent )
			{
				if ( parent->mChild == el )
				{
					parent->mChild = el->mNext;
					if ( parent->mChild )
					{
						parent->mChild->mParent = parent;
					}
				}
				else
				{
					XuiElement * prev = parent->mChild;
					while ( prev->mNext != el )
					{
						prev = prev->mNext;
					}

					prev->mNext = el->mNext;
				}
			}
			delete el;
		}
	}

	return S_OK;
}

//
void	XuiLayer::RemoveScreen( Screen* screen )
{
	std::list<Screen*>::iterator it = mScreens.begin();
	while ( it != mScreens.end() )
	{
		if ( (*it)->mNavBack == screen )
		{
			RemoveScreen( (*it) );
			it = mScreens.begin();
		}
		it++;
	}

//	Debug::Print( "removing screen %s\n", screen->mPath.c_str() );

	mScreens.remove( screen );
}
//

XuiLayer * gXuiLayer = NULL;

//
void	XuiLayer::XuiCheckbox::HandlePress( XuiLayer& layer, int mouseX, int mouseY )
{
	if ( !mCanOnlyTurnOn )
	{
		mChecked = !mChecked;
	}
	else	// can only turn on
	{
		mChecked = true;
	}

	if ( mTimeline )
	{
		if ( mChecked )
		{
			XUINamedFrame *nf0 = mTimeline->FindNamedFrame( L"FocusCheck" );
			if ( nf0 )
			{
				mTimeline->GotoFrame( nf0->m_dwFrame );
			}
		}
		else
		{
			XUINamedFrame *nf0 = mTimeline->FindNamedFrame( L"Focus" );
			if ( nf0 )
			{
				mTimeline->GotoFrame( nf0->m_dwFrame );
			}
		}
	}
}

//
void	XuiLayer::XuiSlider::HandlePress( XuiLayer& layer, int mouseX, int mouseY )
{
	float minRange = (float)mProperties->mRangeMin;
	float maxRange = (float)mProperties->mRangeMax;

	if ( IsOverMarker( mouseX, mouseY ) )
	{
//		Debug::Print( "SliderPress: %d %d\n", mouseX, mouseY );
		mPressed = true;

		mSX = mouseX;
		mSY = mouseY;
	}
}

void	XuiLayer::XuiSlider::MouseOver( XuiLayer& layer, int mouseX, int mouseY )
{
	if ( mPressed && IsOverMarker( mouseX, mouseY ) )
	{
		float dx = (float)mouseX - mSX;
		float dy = (float)mouseY - mSY;

		// currently only handle horizontal sliders
		mSX += dx;
		//mSY += dy;

		mX += dx;
		//mY += dy;


		mX = mX < mHalfWidth ? mHalfWidth : mX;
		mX = mX > (float)mProperties->mWidth - mHalfWidth ? (float)mProperties->mWidth - mHalfWidth : mX;


		int pcnt = CalculateValueFromPosition();
		//Debug::Print( "pcnt: %d  mX  %f\n", pcnt, mX );

		if ( mChild && mChild->mTimeline )
		{
			mChild->mTimeline->GotoFrame( pcnt );
		}
	}
}

void	XuiLayer::XuiSlider::HandleRelease( XuiLayer& layer, int mouseX, int mouseY )
{
	mPressed = false;

	CalculateValueFromPosition();
	int pcnt = CalculatePositionFromValue();
	if ( mChild && mChild->mTimeline )
	{
		mChild->mTimeline->GotoFrame( pcnt );
	}
	//layer.SliderSetValue( (HXUIOBJ)this, mProperties->mValue );
}

//
bool	XuiLayer::XuiSlider::IsOverMarker( int mouseX, int mouseY )
{
	if ( (mouseX >= ( mX - mHalfWidth )) && (mouseX <= ( mX + mHalfWidth )) &&
		(mouseY >= ( mY - mHalfHeight )) && (mouseY <= ( mY + mHalfHeight)) )
	//if ( (mouseX >= mX ) && (mouseX <= ( mX + 2*mHalfWidth )) &&
	//	(mouseY >= mY ) && (mouseY <= ( mY + 2*mHalfHeight )) )
	{
		return true;
	}

	return false;
}
//
int		XuiLayer::XuiSlider::CalculateValueFromPosition()
{
	//calculate slider value based on position of slider
	// once more, only handle horizontal sliders
	float w = (float)(mProperties->mRangeMax - mProperties->mRangeMin);
	float pcnt = (mX - mHalfWidth)/ ((float)mProperties->mWidth - 2*mHalfWidth);
	mProperties->mValue = (int)(w * pcnt) + mProperties->mRangeMin;

	return (int)(pcnt * 100.0f);
}

//
int		XuiLayer::XuiSlider::CalculatePositionFromValue()
{
	// calculate slider position based on value of slider;
	// once more, only handle horizontal sliders
	float w = (float)(mProperties->mRangeMax - mProperties->mRangeMin);
	mPcnt = w > 0.0f ? ((float)mProperties->mValue - (float)mProperties->mRangeMin )/ w : 0.0f;
	mX = ( mPcnt * ((float)mProperties->mWidth - 2*mHalfWidth) );
	mX += mHalfWidth;

	return (int)( mPcnt * 100.0f );
}

//
void	XuiLayer::XuiList::HandlePress( XuiLayer& layer, int mouseX, int mouseY )
{
	mLastMouseX = mouseX;
	mLastMouseY = mouseY;

	// if mouse doesn't intersect scrollbar or scrollend's then select an item in the list
	if ( !ScrollItems( layer, mouseX, mouseY ) )
	{
		int item = FindItem( layer, mouseX, mouseY );
		layer.ListSetCurSel( (HXUIOBJ) this, item );
	}

	mPressTime = 1.0f;
}

//
void	XuiLayer::XuiList::MouseOver( XuiLayer& layer, int mouseX, int mouseY )
{
	mLastMouseX = mouseX;
	mLastMouseY = mouseY;

	// if mouse doesn't intersect scrollbar or scrollend's then select an item in the list
	if ( mScrolling )
	{
		ScrollItems( layer, mouseX, mouseY );

		if ( mDragging )
		{
			mOldScrollbarYPos = mScrollbarYPos;

			float dx = (float)mouseX - mSX;
			float dy = (float)mouseY - mSY;

			// currently only handle vertical lists
			mSY += dy;
			mScrollbarYPos += dy;

			int scrollbarHeight = GetScrollbarHeight( layer );
			int arrowHeight = (int)GetArrowHeight();

			mScrollbarYPos = mScrollbarYPos < arrowHeight ? arrowHeight : mScrollbarYPos;
			if ( mScrollbarYPos + scrollbarHeight > ( mProperties->mHeight - arrowHeight ) )
			{
				mScrollbarYPos = ( mProperties->mHeight - arrowHeight ) - scrollbarHeight;
			}

			DragList( layer );
		}
	}
	else
	{
		int nItems = layer.ListGetItemCount( (HXUIOBJ) this );

		int item = FindItem( layer, mouseX, mouseY );
		if ( item < nItems )
		{
			layer.ListSetCurSel( (HXUIOBJ) this, item );
		}
	}
}

//

int		XuiLayer::XuiList::FindItem( XuiLayer& layer, int mouseX, int mouseY )
{

		int topItem = layer.ListGetTopItem( (HXUIOBJ) this );
		HXUIOBJ ti = layer.ListGetItemControl( (HXUIOBJ) this, topItem );
		
		int item = -1;
		XuiElement *el = (XuiElement *)ti;
		XuiElement *child = el;

		int itemHeight = GetListItemHeight();
		int childCnt = 0;
		while ( child )
		{
			// currently only deal with a vertical list

			int y = child->mPosition.y + ( mListOffset - ( mFirstVisibleItem * itemHeight ));
			int x = child->mPosition.x;

			if ( child->mType == XET_LIST_ITEM )
			{
				if ( mouseY >= y && mouseY <= y + child->mHeight &&
					mouseX >= x && mouseX <= x + child->mWidth )
				{
					item = childCnt;
				}
			}

			child = child->mNext;
			childCnt++;
		}


		return item;
}

//
void	XuiLayer::XuiList::HandleRelease( XuiLayer& layer, int mouseX, int mouseY )
{

	// if mouse doesn't intersect scrollbar or scrollend's then select an item in the list
	mScrolling = false;
	mDragging = false;
}

// are we over up/down arrows or pressing the scrollbar
bool	XuiLayer::XuiList::ScrollItems( XuiLayer& layer, int x, int y )
{

	if ( !mHasScrollbar )
	{
		return false;
	}


	float arrowWidth = GetArrowWidth();
	float arrowHeight = GetArrowHeight();

	bool result = false;

	if ( !mDragging )
	{
		//up arrow
		if ( x > mWidth - arrowWidth && x < mWidth &&
			y > 0.0f && y < arrowHeight )
		{
			if ( TimeExpired( 0.1f ) )
			{
				ScrollUp( layer );
			}
			result = true;
		}

		// down arrow 
		if ( x > mWidth - arrowWidth && x < mWidth &&
			y > mHeight - arrowHeight && y < mHeight )
		{
			if ( TimeExpired( 0.1f ) )
			{
				ScrollDown( layer );
			}
			result = true;
		}
	}
	
	if ( result )
	{
		mScrolling = true;
	}

	return result;
}

//
void	XuiLayer::XuiList::ScrollUp( XuiLayer& layer )
{
	int nItems = layer.ListGetItemCount( (HXUIOBJ) this );
	float listItemHeight = GetListItemHeight();
	
	if ( mFirstVisibleItem > 0 )
	{
		//mListOffset += mArrowScrollSpeed;
		mListOffset += listItemHeight;
		if ( mListOffset > 0 )
		{
			mListOffset -= listItemHeight;
			mFirstVisibleItem--;
		}
	}
	else if ( mListOffset < 0 )
	{
		//mListOffset += mArrowScrollSpeed;
		mListOffset += listItemHeight;
		mListOffset = __min( mListOffset, 0 );
	}

	ScrollScrollbar( layer );
}

// 
void	XuiLayer::XuiList::ScrollDown( XuiLayer& layer )
{
	int nItems = layer.ListGetItemCount( (HXUIOBJ) this );
	int nvItems = GetNumVisibleItems( layer );

	if ( (nItems - mFirstVisibleItem ) > nvItems )
	{
		float listItemHeight = GetListItemHeight();

		//mListOffset -= mArrowScrollSpeed;
		mListOffset -= listItemHeight;
		if ( mListOffset < -listItemHeight )
		{
			mListOffset += listItemHeight;
			mFirstVisibleItem++;
		}
	}

	ScrollScrollbar( layer );
}

//
void	XuiLayer::XuiList::ScrollScrollbar( XuiLayer& layer )
{
	//this means re-calculate mScrollbarYPos

	float heightOfListElement = GetListItemHeight();
	int nItems = layer.ListGetItemCount( (HXUIOBJ) this );
	int nvItems = GetNumVisibleItems( layer );

	float denom = ((float)(nItems - nvItems)) * heightOfListElement;
	float pcnt = (((float)mFirstVisibleItem * heightOfListElement) - mListOffset) / denom;

	float arrowHeight = GetArrowHeight();

	float scrollbarDist = mProperties->mHeight - (2 * arrowHeight ) - (float)GetScrollbarHeight( layer ); //23 is height of upArrow and downArrow
	mScrollbarYPos = (int)arrowHeight + (int)(pcnt * scrollbarDist);	//23 is the height of upArrow
}

//
void	XuiLayer::XuiList::DragList( XuiLayer& layer )
{
	float heightOfListElement = (float)GetListItemHeight();
	int nItems = layer.ListGetItemCount( (HXUIOBJ) this );
	int nvItems = GetNumVisibleItems( layer );


	int sbdiff = mScrollbarYPos - mOldScrollbarYPos;

	float scrollbarDist = mProperties->mHeight - (2 * GetArrowHeight()) - (float)GetScrollbarHeight( layer ); //23 is height of upArrow and downArrow
	if ( scrollbarDist > 0.0f )
	{
		float pcnt = (float)sbdiff / scrollbarDist;

		float itemPixelDist = ((float)(nItems - nvItems)) * heightOfListElement;
		float numListPixelsMoved = pcnt * itemPixelDist;

		mListOffset -= numListPixelsMoved;

		float	listOffsetAbs = fabs( mListOffset );
		float numListItemsMoved = mListOffset / heightOfListElement;
		
		mFirstVisibleItem -= (int)numListItemsMoved;
		mListOffset -= (((float)(int)numListItemsMoved) * heightOfListElement);

//		Debug::Print( "dragList %d %f\n", mFirstVisibleItem, mListOffset );
	}
}

//
int		XuiLayer::XuiList::GetNumVisibleItems( XuiLayer& layer )
{
	// assume that the list is a vertical list, not a horizontal list
	int nItems = layer.ListGetItemCount( (HXUIOBJ) this );

	if ( 1 )
	{
		int height = 0;

		// need to change this to start with the first visible item

		mNumVisibleItems = 0;

		XuiElement * child = mChild;
		while ( child && child->mType == XET_LIST_ITEM && height <= mHeight )
		{
			height += child->mHeight;
			mNumVisibleItems++;
			child = child->mNext;
		}
	}

	return mNumVisibleItems;
}

//

void	XuiLayer::XuiList::Resize( XuiLayer& layer )
{
	XuiElement * child = mChild;

	int itemWidth = 0;
	int	itemHeight = 0;
	int itemCount = 0;

	while ( child )
	{
		if ( child->mType == XET_LIST_ITEM )
		{
			itemWidth = child->mWidth;
			itemHeight += child->mHeight + child->mProperties->mInterItemSpacing.y;
			itemCount++;
		}
		else if ( child->mType == XET_SCROLLEND )
		{
			// hopefully these names are used consistently 
			if ( child->mProperties->mDirection == 0 )			// scrollup
			{
				mUpArrow = child;
			}
			else if ( child->mProperties->mDirection == 1 )		// scrolldown
			{
				mDnArrow = child;
			}
		}

		child = child->mNext;
	}


	mListItemHeight = (float)itemHeight / (float)itemCount;

	// add scrollbars
	// once more, only handling the vertical case
	if ( mHeight < itemHeight )
	{
		if ( !mHasScrollbar )
		{
			mHasScrollbar = true;


			int upWidth = 0;
			int upHeight = 0;
			int dnWidth = 0;
			int dnHeight = 0;

			//find width of up arrow
			if ( mUpArrow )
			{
				FindElementWidthHeight( layer, mUpArrow, upWidth, upHeight );
			}

			// find width of dn arrow
			if ( mDnArrow )
			{
				FindElementWidthHeight( layer, mDnArrow, dnWidth, dnHeight );
			}


			mWidth = itemWidth + __max( upWidth, dnWidth );

			if ( mUpArrow && mDnArrow )
			{
				mUpArrow->mPosition.x = mWidth - upWidth;
				mUpArrow->mPosition.y = 0;

				mDnArrow->mPosition.x = mWidth - dnWidth;
				mDnArrow->mPosition.y = mHeight - dnHeight;


				ShowChildElements( layer, mUpArrow, true );
				ShowChildElements( layer, mDnArrow, true );

				mArrowWidth = __max( upWidth, dnWidth );
				mArrowHeight = __max( upHeight, dnHeight );
			}

		}

	}
	else
	{
		mWidth = itemWidth;
	}



	if ( !mHasScrollbar )
	{
		mUpArrow = NULL;
		mDnArrow = NULL;
	}
}

//
void		XuiLayer::XuiList::FindElementWidthHeight( XuiLayer& layer, XuiElement* el, int& width, int& height )
{
	width = el->mWidth;
	height = el->mHeight;

	XuiElement * child = el->mChild;

	while ( child && child->mType == XET_IMAGE )
	{
		width = __max( width, child->mWidth );
		height = __max( height, child->mHeight );
	
		child = child->mNext;
	}
}

//
void	XuiLayer::XuiList::ShowChildElements( XuiLayer& layer, XuiElement* el, bool show )
{
	el->mShow = show;

	XuiElement * child = el->mChild;

	while( child )
	{
		child->mProperties->mShow = show;
		child->mShow = show;	

		child = child->mNext;
	}
}

//
int		XuiLayer::XuiList::GetScrollbarHeight( XuiLayer& layer )
{
	int result = 0;

	int numVisibleItems = GetNumVisibleItems( layer );
	int itemCount = layer.ListGetItemCount( (HXUIOBJ) this );

	if ( itemCount > 0 )
	{
		float pcntHeight = (float)numVisibleItems / (float)itemCount;

		//height of scrolllist box - (height of upArrow) - (height of downArrow) 
		int height = (int)((mProperties->mHeight - (2.0f * GetArrowHeight() )) * pcntHeight);
		result = height;
	}

	return result;
}

//
int XuiLayer::XuiList::GetListItemHeight()
{
	// add code here to calculate the height of list items based on font
	// currently this is 23, but will change when fonts are fixed
	return mListItemHeight;
}

//
float XuiLayer::XuiList::GetArrowHeight()
{
	// calculate this based on graphic and scale of the XuiList
	// for now, 23, sounds good
	return (float)mArrowHeight;
}

//
float XuiLayer::XuiList::GetArrowWidth()
{
	// calculate this based on graphic and scale of the XuiList
	// for now, 23, sounds good
	return (float)mArrowWidth;
}

//
bool XuiLayer::XuiList::TimeExpired( float time )
{
	mPressTime += Global.GetDT();

	if ( mPressTime > time )
	{
		mPressTime = 0.0f;
		return true;
	}

	return false;
}


//
// move the cursor position to the end of the current text string
void	XuiLayer::XuiEdit::Select()
{
	mCursorPos = mText.size();
	mDrawCursor = true;

	mCursorOn = true;

	mTime = Global.GetTime();

	// add code to keep box highlighting unless return key or rolled off
}

//
void	XuiLayer::XuiEdit::UnSelect()
{
	mDrawCursor = false;
}

//

void	XuiLayer::XuiEdit::ProcessChar( WCHAR key )
{
// TODO: SPECIFY FILTER PER DIALOG

// from Gamespy docs: valid nickname characters
//	In ASCII codes the range is 34 to 126, excluding 44 (comma) and 92 (backslash) and 39 (apostrophe). 
	if ( key >= 34 && key <= 126 || key == ' ' )
	{
		switch ( key )
		{
		case 44:
		case 92:
		case 39:
			break;
		default:
			AddCharacterAtCursor( key );
			break;
		}
	}
}

//

void	XuiLayer::XuiEdit::ProcessKeyCode( WORD keycode )
{
// ASCII keys will get processed in ProcessChar()

	switch ( keycode )
	{
	case VK_LEFT:
		MoveCursorLeft();
		break;

	case VK_RIGHT:
		MoveCursorRight();
		break;

	case VK_BACK:
		RemovePreviousCharacter();
		break;

	case VK_RETURN:
		UnSelect();
		break;

	case VK_DELETE:
		RemoveCurrentCharacter();
		break;
	}
}

//
void	XuiLayer::XuiEdit::AddCharacterAtCursor( WORD keycode )
{
	if ( mText.size() < mMaxTextLen )
	{
		mText.insert( mCursorPos, (WCHAR *)&keycode, 1 );
		if ( mTextHideCharacter )
		{
			mHiddenText.insert( mCursorPos, &mTextHideCharacter, 1 );
		}
		MoveCursorRight();
	}
}

//
void	XuiLayer::XuiEdit::MoveCursorLeft()
{
	mCursorPos--;
	mCursorPos = mCursorPos < 0 ? 0 : mCursorPos;
}

//

void	XuiLayer::XuiEdit::RemoveCurrentCharacter()
{
	mText.erase( mCursorPos, 1 );
	if ( mTextHideCharacter )
	{
		mHiddenText.erase( mCursorPos, 1 );
	}
}

//

void	XuiLayer::XuiEdit::RemovePreviousCharacter()
{
	MoveCursorLeft();
	mText.erase( mCursorPos, 1 );
	if ( mTextHideCharacter )
	{
		mHiddenText.erase( mCursorPos, 1 );
	}
}

//
void	XuiLayer::XuiEdit::MoveCursorRight()
{	
	mCursorPos++;
	mCursorPos = mCursorPos > mText.size() ? mText.size() : mCursorPos;
}

//

struct VertexPositionTextureColor
{
	Vector3		Position;
	Vector2		TexCoord;
	D3DCOLOR	Color;

	static D3DVERTEXELEMENT9* Elements()
	{
		static D3DVERTEXELEMENT9 decl[] = 
		{
			{ 0,  0, D3DDECLTYPE_FLOAT3,	D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION,	0 },
			{ 0, 12, D3DDECLTYPE_FLOAT2,	D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD,	0 },
			{ 0, 20, D3DDECLTYPE_D3DCOLOR,	D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR,		0 },
			D3DDECL_END()
		};
		return decl;
	}
};

//

void DrawOutline( const D3DXMATRIX & xform, float w, float h, DWORD color = 0xffffffff )
{
	unsigned short indices[] = { 0, 1, 1, 2, 2, 3, 3, 0 };
	VertexPositionTextureColor verts[4];
	verts[0].Position	= Vector3::Zero;
	verts[0].TexCoord.x = 0.0f;
	verts[0].TexCoord.y = 0.0f;
	verts[0].Color		= color;

	verts[1].Position.x = w;
	verts[1].Position.y = 0.0f;
	verts[1].Position.z = 0.0f;
	verts[1].TexCoord.x = 1.0f;
	verts[1].TexCoord.y = 0.0f;
	verts[1].Color		= color;

	verts[2].Position.x = w;
	verts[2].Position.y = h;
	verts[2].Position.z = 0.0f;
	verts[2].TexCoord.x = 1.0f;
	verts[2].TexCoord.y = 1.0f;
	verts[2].Color		= color;

	verts[3].Position.x = 0.0f;
	verts[3].Position.y = h;
	verts[3].Position.z = 0.0f;
	verts[3].TexCoord.x = 0.0f;
	verts[3].TexCoord.y = 1.0f;
	verts[3].Color		= color;

	D3DXMATRIX matFinal;
	D3DXMatrixTranspose( &matFinal, &xform );
	ATG::g_pd3dDevice->SetVertexShaderConstantF( 4, (const float *) &matFinal, 4 );

	ATG::g_pd3dDevice->DrawIndexedPrimitiveUP( D3DPT_LINELIST, 0, 4, 4, indices, D3DFMT_INDEX16, verts, sizeof( verts[0] ) );
}

void DrawOutline( const Vector3 & vec, float w, float h, DWORD color = 0xffffffff )
{
	unsigned short indices[] = { 0, 1, 1, 2, 2, 3, 3, 0 };
	VertexPositionTextureColor verts[4];
	verts[0].Position	= vec;
	verts[0].TexCoord.x = 0.0f;
	verts[0].TexCoord.y = 0.0f;
	verts[0].Color		= color;

	verts[1].Position.x = vec.x + w;
	verts[1].Position.y = vec.y;
	verts[1].Position.z = vec.z;
	verts[1].TexCoord.x = 1.0f;
	verts[1].TexCoord.y = 0.0f;
	verts[1].Color		= color;

	verts[2].Position.x = vec.x + w;
	verts[2].Position.y = vec.y + h;
	verts[2].Position.z = vec.z;
	verts[2].TexCoord.x = 1.0f;
	verts[2].TexCoord.y = 1.0f;
	verts[2].Color		= color;

	verts[3].Position.x = vec.x;
	verts[3].Position.y = vec.y + h;
	verts[3].Position.z = vec.z;
	verts[3].TexCoord.x = 0.0f;
	verts[3].TexCoord.y = 1.0f;
	verts[3].Color		= color;

	D3DXMATRIX matFinal;
	D3DXMatrixIdentity( &matFinal );
	ATG::g_pd3dDevice->SetVertexShaderConstantF( 4, (const float *) &matFinal, 4 );

	ATG::g_pd3dDevice->DrawIndexedPrimitiveUP( D3DPT_LINELIST, 0, 4, 4, indices, D3DFMT_INDEX16, verts, sizeof( verts[0] ) );
}

//

void	XuiLayer::XuiEdit::Draw( XuiLayer & layer, const Matrix & xform, float opacity )
{
	XuiLayer::XuiElement::Draw( layer, xform, opacity );

	float curTime = Global.GetTime();
	if ( curTime - mTime > 0.099f )
	{
		mCursorOn = !mCursorOn;
		mTime = curTime;
	}

	if ( mDrawCursor )
	{
		//probably need to only do the offset calculations and width / height
		// calculations once in XuiElement::Draw

		std::wstring useText = ( mTextHideCharacter ) ? mHiddenText : mText;

		std::wstring text( useText.substr( 0, mCursorPos ) );
		float w, h = 0.0f, sw, sh;

		Font * font = layer.GetFont( this );
		assert( font );

		font->GetTextExtent( useText.c_str(), &w, &h );
		font->GetTextExtent( text.c_str(), &sw, &sh );

		if (h == 0.0f)
		{
			h = font->GetFontHeight();
		}
		Vector3 xoffset = mTransform.GetTranslation();

		float cx = xoffset.x + mWidth * 0.5f;
		float cy = xoffset.y + mHeight * 0.5f;

		float drawX;
		if ( mProperties->mTextStyle & XUI_FONT_STYLE_RIGHT_ALIGN )
		{
			drawX = xoffset.x + mWidth - w;
		}
		else if ( mProperties->mTextStyle & XUI_FONT_STYLE_CENTER_ALIGN )
		{
			drawX = cx + (w * 0.5f) - ( w - sw );
		}
		else //if ( mProperties->mTextStyle & XUI_FONT_STYLE_LEFT_ALIGN )
		{
			drawX = xoffset.x + sw;
		}

		float drawY = cy - h * 0.5f;

		unsigned int drawColor;
		float fAlpha = mProperties->mOpacity * opacity;
		int iAlpha = (int) ( fAlpha * 255 );
		drawColor = ( iAlpha<<24 ) | ( mTextColor & 0x00ffffff );

		if ( mCursorOn )
		{
			font->DrawTextA( drawX, drawY, drawColor, L"_", 0, 0.0f );
			layer.mRenderStateSetup = RS_TEXT;
		}
	}
}

//
void	XuiLayer::XuiSlider::Draw( XuiLayer & layer, const Matrix & xform, float opacity )
{
// NO NEED FOR SEPARATE SLIDER DRAW.
	WCHAR strTemp[32];
	_itow_s( mProperties->mValue, strTemp, 10 );

	// HACK
	// first, make sure that the slider's mTextPresenter points to the child textPresenter
	// with id "text_Label"
	XuiElement * c = mChild;
	while ( c )
	{
		if ( c->mType == XET_TEXTPRESENTER )
		{
			if ( c->mId == L"text_Label" )
			{
				mTextPresenter = c;
			}
			else if ( c->mId == L"Text_Slider" )
			{
				c->mText = strTemp;
			}
		}
		c = c->mNext;
	}





	XuiElement::Draw( layer, xform, opacity );
	return;

}
//
void	XuiLayer::XuiText::Draw( XuiLayer & layer, const Matrix & xform, float opacity )
{
	if ( !mShow )
	{
		return;
	}
		// if we haven't broken text up into lines, do so now
	if ( !mSplitIntoLines )
	{
		SplitTextIntoLines( layer );
		mSplitIntoLines = true;
	}

	XuiLayer::XuiElement::Draw( layer, xform, mProperties->mOpacity * opacity );

	//Vector3 xoffset = xform.GetTranslation();
	//xoffset += mPosition;
	Vector3 xoffset = mTransform.GetTranslation();

	Vector3 scale;
	if ( mProperties )
	{
		scale = mProperties->mScale;
	}
	else
	{
		scale = Vector3( 1.0f, 1.0f, 1.0f );
	}

	int width = mWidth * scale.x;
	int height = mHeight * scale.y;

	Font * font = layer.GetFont( this );
	assert( font );

	unsigned int drawColor;
	float fAlpha = mProperties->mOpacity * opacity;
	int iAlpha = (int) ( fAlpha * 255 );
	drawColor = ( iAlpha<<24 ) | ( mTextColor & 0x00ffffff );

	for ( int i = 0; i < mLineStart.size() - 1; i++ )
	{
		std::wstring text = mText.substr( mLineStart[i], mLineStart[i+1] - mLineStart[i] );

		float w, h;
		font->GetTextExtent( text.c_str(), &w, &h );

		float cx = xoffset.x + width * 0.5f;

		float drawX;
		if ( mProperties->mTextStyle & XUI_FONT_STYLE_RIGHT_ALIGN )
		{
			drawX = xoffset.x + width - w;
		}
		else if ( mProperties->mTextStyle & XUI_FONT_STYLE_CENTER_ALIGN )
		{
			drawX = cx - w * 0.5f;
		}
		else //if ( mProperties->mTextStyle & XUI_FONT_STYLE_LEFT_ALIGN )
		{
			drawX = xoffset.x;
		}
		
		// really only want to center line if there is only a single line
		float cy;
		float drawY;

		if ( mLineStart.size() > 2 )
		{
			cy = xoffset.y;
			drawY = cy;
		}
		else	// center
		{
			cy = xoffset.y + height * 0.5f;
			drawY = cy - h * 0.5f;
		}

		if ( drawX >= 0.0f && drawY >= 0.0f )
		{
			font->DrawTextA( drawX, drawY, drawColor, text.c_str(), 0, 0.0f );
			layer.mRenderStateSetup = RS_TEXT;
		}		
		xoffset.y += (font->GetFontHeight() + 4);
	}
}

//
void	XuiLayer::XuiText::SplitTextIntoLines( XuiLayer & layer )
{
	mLineStart.clear();
	mLineStart.push_back(0);

	std::wstring line;
	std::wstring tmpString;
	
	float w = 0.0f;
	float h = 0.0f;

	int cnt = 0;
	int lastSpace = 0;

	Font * font = layer.GetFont( this );
	assert( font );


	while ( cnt < mText.size() )
	{
		if ( w < mProperties->mWidth )
		{
			if ( mText.c_str()[cnt] == ' ' )
			{
				lastSpace = cnt;
			}

			line += mText.c_str()[cnt];
			font->GetTextExtent( line.c_str(), &w, &h );

			cnt++;
		}
		else
		{
			mLineStart.push_back( lastSpace + 1 );
			cnt = lastSpace + 1;

			line.clear();

			w = 0.0f;
			h = 0.0f;

			//tmpString = mText.substr( mLineStart[ mLineStart.size() - 2 ], mLineStart[ mLineStart.size() - 1 ] );
		}
	}

	mLineStart.push_back( mText.size() );
	//tmpString = mText.substr( mLineStart[ mLineStart.size() - 2 ], mLineStart[ mLineStart.size() - 1 ] );
}

//
void	XuiLayer::XuiCheckbox::Draw( XuiLayer & layer, const Matrix & xform, float opacity )
{
	if ( !mShow )
	{
		return;
	}

	/*
	Vector3 pos = xform.GetTranslation();
	pos += mPosition;
	

	// for now, hardcode in names for the slider background and the slider bar
	// eventually width and height will come from the visual
	
	LPDIRECT3DTEXTURE9 texture = layer.GetTexture( std::wstring(L"CheckBoxEmpty.png") );

	if ( mChecked )
	{
		texture = layer.GetTexture( std::wstring(L"CheckBoxFull.png") );
	}
	
	//XXX
	// hardcode in width and height
	layer.DrawTexture( texture, xform, opacity, 32, 32 );
	*/

	XuiLayer::XuiElement::Draw( layer, xform, mProperties->mOpacity * opacity );
}

// example in DefaultSkin is PlunderParchmentButton
void    XuiLayer::XuiButton::Draw( XuiLayer & layer, const Matrix & xform, float opacity )
{
	// figure out what texture we are drawing
	// see XuiButton::ProcessVisual()

	// setup the texture with the correct texture based on the position
	// in the timeline
	//mTexture;
	XuiLayer::XuiElement::Draw( layer, xform, mProperties->mOpacity * opacity );
}

void	XuiLayer::XuiButton::ProcessVisual()
{
	// find timelines, timelines start at 0
	// named frames use names that represent button states

	//Normal

	//EndNormal

	//Focus

	//FocusLoop

	//EndFocus
}

//

HRESULT	XuiSceneCreate( const char * basepath, const char * scenepath, void* init, HXUIOBJ* scene )
{
	Timer timer;
	timer.Start();

	*scene = gXuiLayer->CreateSceneFromFile( scenepath, init );

	float dt = timer.GetElapsedTime();
//	Debug::Print( "SceneCreate %s %g seconds\n", scenepath, dt );

	return S_OK;
}

//

HRESULT XuiDestroyObject( HXUIOBJ obj )
{
	return gXuiLayer->DestroyObject( obj );
}

//
// copy constructor
//
XuiLayer::XuiElement::XuiElement( const XuiElement & el )
{
// memberwise-copy
	*this = el;

	if ( mTexture )
	{
		mTexture->AddRef();
	}

// now go back & fix up pointers, etc.
	if ( el.mProperties )
	{
		mProperties = new FileProperties;
		*mProperties = *(el.mProperties );
	}

// someone else has to fill these in...
	mNext = mChild = mParent = NULL;

	if ( el.mTimeline )
	{
	// store this as an element whose timelines need to be fixed up after hierarchy is built
		gXuiLayer->mFixupElements.push_back( this );

		mTimeline = new XUITimeline;
		*mTimeline = *(el.mTimeline);

	// now allocate & copy 
		mTimeline->m_pNamedFrames = new XUINamedFrame[mTimeline->m_nNumNamedFrames];
		{
			XUINamedFrame * src = el.mTimeline->m_pNamedFrames;
			XUINamedFrame * dst = mTimeline->m_pNamedFrames;
			for ( int i = 0; i < mTimeline->m_nNumNamedFrames; i++, src++, dst++ )
			{
				*dst = *src;
			}
		}

		mTimeline->m_pTimelines = new XUISubtimeline[mTimeline->m_nNumTimelines];
		{
			mTimeline->m_hObj = el.mTimeline->m_hObj;	// fix up later

			XUISubtimeline* src = el.mTimeline->m_pTimelines;
			XUISubtimeline* dst = mTimeline->m_pTimelines;
			for ( int i = 0; i < mTimeline->m_nNumTimelines; i++, src++, dst++ )
			{
				*dst = *src;

				dst->m_hObj = NULL;		// GOTTA FIX THIS UP LATER

				dst->m_pKeyFrames = new XUIKeyFrame[dst->m_nNumKeyFrames];
				XUIKeyFrame * kfSrc = src->m_pKeyFrames;
				XUIKeyFrame * kfDst = dst->m_pKeyFrames;
				for ( int j = 0; j < dst->m_nNumKeyFrames; j++, kfSrc++, kfDst++ )
				{
					*kfDst = *kfSrc;
					kfDst->m_pPropVals = new XUIElementPropVal[dst->m_nNumProps];
					for ( int k = 0; k < dst->m_nNumProps; k++ )
					{
						kfDst->m_pPropVals[k] = kfSrc->m_pPropVals[k];
					}
				}

				dst->m_pProps = new XUISubtimelineProp[dst->m_nNumProps];
				XUISubtimelineProp * pSrc = src->m_pProps;
				XUISubtimelineProp * pDst = dst->m_pProps;
				for ( int j = 0; j < dst->m_nNumProps; j++, pSrc++, pDst++ )
				{
					pDst->m_nIndex	= pSrc->m_nIndex;
					pDst->m_pObj	= pSrc->m_pObj;			// FIX UP
					pDst->m_pPropDef = new XUIElementPropDef;

					XUIElementPropDef * propDef = new XUIElementPropDef;
					*propDef = *(pSrc->m_pPropDef);
					propDef->propPtr = NULL;		// FIX UP;
					pDst->m_pPropDef = propDef;
				}
			}
		}
	}
}

//

XuiLayer::XuiElement * XuiLayer::XuiElement::Clone( void )
{
	return new XuiElement( *this );
}

XuiLayer::XuiElement * XuiLayer::XuiText::Clone( void )
{
	return new XuiText( *this );
}

XuiLayer::XuiElement * XuiLayer::XuiEdit::Clone( void )
{
	return new XuiEdit( *this );
}

XuiLayer::XuiElement * XuiLayer::XuiSlider::Clone( void )
{
	return new XuiSlider( *this );
}

XuiLayer::XuiElement * XuiLayer::XuiList::Clone( void )
{
	return new XuiList( *this );
}

XuiLayer::XuiElement * XuiLayer::XuiFigure::Clone( void )
{
	return new XuiFigure( *this );
}

XuiLayer::XuiElement * XuiLayer::XuiTabScene::Clone( void )
{
	return new XuiTabScene( *this );
}

XuiLayer::XuiElement * XuiLayer::XuiCheckbox::Clone( void )
{
	return (XuiLayer::XuiElement*) new XuiCheckbox( *this );
}

//

XuiLayer::XuiElement::~XuiElement(void)
{
	mZeroIfValid = 0xffffffff;

	if ( mTexture )
	{
		mTexture->Release();
		mTexture = NULL;
	}

	if ( mProperties )
	{
		delete mProperties;
		mProperties = NULL;
	}

	if ( mCustomClass )
	{
		gXuiLayer->Message( XM_DESTROY, mXuiClass->Methods, this, NULL );
		(mXuiClass->Methods.DestroyInstance)( mCustomClass );
	}

	if ( mTimeline )
	{
		delete mTimeline;
		mTimeline = NULL;
	}

	XuiElement * c = mChild;
	while ( c )
	{
		XuiElement * next = c->mNext;

		delete c;

		c = next;
	}
}

//

struct VertexPositionColor
{
	Vector3 Position;
	DWORD	Color;

	static D3DVERTEXELEMENT9 * Elements()
	{
		static D3DVERTEXELEMENT9 decl[] =
		{
			{ 0,  0, D3DDECLTYPE_FLOAT3,	D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
			{ 0, 12, D3DDECLTYPE_D3DCOLOR,	D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0 },
			D3DDECL_END()
		};
		return decl;
	}
};
struct VertexPositionTexture
{
	Vector3 Position;
	Vector2 TexCoord;

	static D3DVERTEXELEMENT9* Elements()
	{
		static D3DVERTEXELEMENT9 decl[] = 
		{
			{ 0,  0, D3DDECLTYPE_FLOAT3, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0 },
			{ 0, 12, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0 },
			D3DDECL_END()
		};
		return decl;
	}
};


//

void XuiLayer::DrawTexture( LPDIRECT3DTEXTURE9 texture, const Matrix & xform, float opacity, float pixelWidth, float pixelHeight )
{
	if ( texture )
	{
		if ( mRenderStateSetup != RS_IMAGE )
		{
			ATG::g_pd3dDevice->SetSamplerState( 0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP );
			ATG::g_pd3dDevice->SetSamplerState( 0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP );

			ATG::g_pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE );
			ATG::g_pd3dDevice->SetRenderState( D3DRS_SRCBLEND, D3DBLEND_SRCALPHA );
			ATG::g_pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA );
			ATG::g_pd3dDevice->SetRenderState( D3DRS_STENCILENABLE, FALSE );
			ATG::g_pd3dDevice->SetRenderState( D3DRS_ZENABLE, FALSE );
			ATG::g_pd3dDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_NONE );

			ATG::g_pd3dDevice->SetVertexDeclaration( mVertexDecl );
			ATG::g_pd3dDevice->SetVertexShader( mVertexShader );
			ATG::g_pd3dDevice->SetPixelShader( mPixelShader );

			mRenderStateSetup = RS_IMAGE;
		}

		unsigned int alpha = (unsigned int) ( opacity * 255.0f );
		DWORD dwColor = ( alpha << 24 ) | 0x00ffffff;

		FLOAT vColor[4];
		vColor[0] = ((dwColor&0x00ff0000)>>16L)/255.0f;
		vColor[1] = ((dwColor&0x0000ff00)>> 8L)/255.0f;
		vColor[2] = ((dwColor&0x000000ff)>> 0L)/255.0f;
		vColor[3] = opacity;

		ATG::g_pd3dDevice->SetVertexShaderConstantF( 1, vColor, 1 );

		vColor[0] = 1.0f;
		vColor[1] = 1.0;
		vColor[2] = 0.0f;
		vColor[3] = 0.0f;
		ATG::g_pd3dDevice->SetVertexShaderConstantF( 2, vColor, 1 );

		D3DVIEWPORT9 vp;
		ATG::g_pd3dDevice->GetViewport( &vp );
		FLOAT vpDim[4] = { vp.Width, vp.Height, 0.0f, 0.0f };
		ATG::g_pd3dDevice->SetVertexShaderConstantF( 3, vpDim, 1 );

		static bool setScale = false;
		if ( setScale )
		{
			// Set the texture scaling factor as a vertex shader constant
			D3DSURFACE_DESC TextureDesc;
			texture->GetLevelDesc( 0, &TextureDesc );
			FLOAT vTexScale[4];
			vTexScale[0] = 1.0f/TextureDesc.Width;
			vTexScale[1] = 1.0f/TextureDesc.Height;
			vTexScale[2] = 0.0f;
			vTexScale[3] = 0.0f;
			g_pd3dDevice->SetVertexShaderConstantF( 2, vTexScale, 1 );
		}

		if ( texture )
		{
			ATG::g_pd3dDevice->SetTexture( 0, texture );

			unsigned short indices[6] = { 0, 1, 2, 0, 2, 3 };
			VertexPositionTextureColor verts[4];
			verts[0].Position	= Vector3::Zero;
			verts[0].TexCoord.x = 0.0f;
			verts[0].TexCoord.y = 0.0f;
			verts[0].Color		= dwColor;

			verts[1].Position.x = pixelWidth;
			verts[1].Position.y = 0.0f;
			verts[1].Position.z = 0.0f;
			verts[1].Position.z = 0.0f;
			verts[1].TexCoord.x = 1.0f;
			verts[1].TexCoord.y = 0.0f;
			verts[1].Color		= dwColor;

			verts[2].Position.x = pixelWidth;
			verts[2].Position.y = pixelHeight;
			verts[2].Position.z = 0.0f;
			verts[2].Position.z = 0.0f;
			verts[2].TexCoord.x = 1.0f;
			verts[2].TexCoord.y = 1.0f;
			verts[2].Color		= dwColor;

			verts[3].Position.x = 0.0f;
			verts[3].Position.y = pixelHeight;
			verts[3].Position.z = 0.0f;
			verts[3].Position.z = 0.0f;
			verts[3].TexCoord.x = 0.0f;
			verts[3].TexCoord.y = 1.0f;
			verts[3].Color		= dwColor;

			D3DXMATRIX matFinal;
			D3DXMatrixTranspose( &matFinal, &xform );
			ATG::g_pd3dDevice->SetVertexShaderConstantF( 4, (const float *) &matFinal, 4 );

			ATG::g_pd3dDevice->DrawIndexedPrimitiveUP( D3DPT_TRIANGLELIST, 0, 4, 2, indices, D3DFMT_INDEX16, verts, sizeof( verts[0] ) );

			D3DXMatrixIdentity( &matFinal );
			ATG::g_pd3dDevice->SetVertexShaderConstantF( 4, (const float *) &matFinal, 4 );
		}
	}
}

//

void XuiLayer::XuiElement::ComputeTransform( const Matrix & parentTransform )
{
	Matrix local;

	const Vector3 & pivot = mProperties ? mProperties->mPivot : Vector3::Zero;
	const Vector3 & scale = mProperties ? mProperties->mScale : Vector3::One;
	D3DXMatrixTransformation( &local, &pivot, NULL, &scale, &pivot, &mRotation, &mPosition );

	D3DXMatrixMultiply( &mTransform, &local, &parentTransform );
}

//

void XuiLayer::XuiElement::Draw( XuiLayer & layer, const Matrix& xform, float opacity )
{

if ( mId.compare( L"CargoBase" ) == 0 )
{
	int dummy = 1;
}
	if ( !mShow )
	{
		return;
	}

	if ( mProperties && mProperties->mOpacity == 0.0f )
	{
		return;
	}

	ComputeTransform( xform );

	if ( mCustomClass )
	{
		if ( gXuiLayer->Message( XM_RENDER, mXuiClass->Methods, this, NULL ) )
		{
			layer.mRenderStateSetup = RS_UNKNOWN;
			return;
		}
	}

	Font * font = layer.GetFont( this );
	assert( font );

	if ( 1 ) //mTexture || mType == XET_FIGURE )
	{
		if ( layer.mRenderStateSetup != RS_IMAGE )
		{
			ATG::g_pd3dDevice->SetSamplerState( 0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP );
			ATG::g_pd3dDevice->SetSamplerState( 0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP );

			ATG::g_pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE );
			ATG::g_pd3dDevice->SetRenderState( D3DRS_SRCBLEND, D3DBLEND_SRCALPHA );
			ATG::g_pd3dDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA );
			ATG::g_pd3dDevice->SetRenderState( D3DRS_STENCILENABLE, FALSE );
			ATG::g_pd3dDevice->SetRenderState( D3DRS_ZENABLE, FALSE );
			ATG::g_pd3dDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_NONE );

			ATG::g_pd3dDevice->SetVertexDeclaration( layer.mVertexDecl );
			ATG::g_pd3dDevice->SetVertexShader( layer.mVertexShader );
			ATG::g_pd3dDevice->SetPixelShader( layer.mPixelShader );

			layer.mRenderStateSetup = RS_IMAGE;
		}

		DWORD dwColor = 0xffffffff;

		FLOAT vColor[4];
		vColor[0] = ((dwColor&0x00ff0000)>>16L)/255.0f;
		vColor[1] = ((dwColor&0x0000ff00)>> 8L)/255.0f;
		vColor[2] = ((dwColor&0x000000ff)>> 0L)/255.0f;

		vColor[3] = ( mProperties ) ? mProperties->mOpacity : 1.0f;
		vColor[3] *= opacity;	// parent's opacity

		ATG::g_pd3dDevice->SetVertexShaderConstantF( 1, vColor, 1 );

		D3DVIEWPORT9 vp;
		ATG::g_pd3dDevice->GetViewport( &vp );
		FLOAT vpDim[4] = { vp.Width, vp.Height, 0.0f, 0.0f };
		ATG::g_pd3dDevice->SetVertexShaderConstantF( 3, vpDim, 1 );

		static bool setScale = false;
		if ( setScale )
		{
			// Set the texture scaling factor as a vertex shader constant
			D3DSURFACE_DESC TextureDesc;
			mTexture->GetLevelDesc( 0, &TextureDesc );
			FLOAT vTexScale[4];
			vTexScale[0] = 1.0f/TextureDesc.Width;
			vTexScale[1] = 1.0f/TextureDesc.Height;
			vTexScale[2] = 0.0f;
			vTexScale[3] = 0.0f;
			g_pd3dDevice->SetVertexShaderConstantF( 2, vTexScale, 1 );
		}
		else
		{
			float vTS[4] = { 1.0f, 1.0f, 0.0f, 0.0f };
			g_pd3dDevice->SetVertexShaderConstantF( 2, vTS, 1 );
		}

		float fAlpha = ( mProperties ) ? mProperties->mOpacity : 1.0f;
		fAlpha *= opacity;
		unsigned int alpha = (unsigned int) ( fAlpha * 255.0f );
		dwColor = ( alpha << 24 ) | 0x00ffffff;
		if ( mTexture )
		{
			float ww = 1.0f, hh = 1.0f;
			if ( mProperties )
			{
				switch ( mProperties->mSizeMode )
				{
				case XUI_IMAGE_PRESENTER_MODE_NORMAL:
					{
						D3DSURFACE_DESC TextureDesc;
						mTexture->GetLevelDesc( 0, &TextureDesc );

						float tw = TextureDesc.Width;
						float th = TextureDesc.Height;

						float sw = mWidth;
						float sh = mHeight;

						ww = sw / tw;
						hh = sh / th;

						break;
					}
				case XUI_IMAGE_PRESENTER_MODE_AUTOSIZE:
				case XUI_IMAGE_PRESENTER_MODE_CENTER:
				case XUI_IMAGE_PRESENTER_MODE_STRETCH_CENTER_MAINTAIN_ASPECT:
				case XUI_IMAGE_PRESENTER_MODE_STRETCH:
					ww = 1.0f;
					hh = 1.0f;
					break;

				case XUI_IMAGE_PRESENTER_MODE_STRETCH_MAINTAIN_ASPECT:
					{
						D3DSURFACE_DESC TextureDesc;
						mTexture->GetLevelDesc( 0, &TextureDesc );

						float tw = TextureDesc.Width;
						float th = TextureDesc.Height;

						float sw = mWidth;
						float sh = mHeight;

						float tAspect = tw / th;

					// if we use the element's width, how high is the texture?
						float testHeight = sw / tAspect;

						if ( testHeight > sh )
						{
						// height is the limiting factor, so we have to reduce width so that height fits
							hh = 1.0f;

							float newWidth = sh * tAspect;

							ww = sw / newWidth;
						}
						else
						{
						// if we use the element's height, how wide is the texture?
							float testWidth = sh * tAspect;
							if ( testWidth > sw )
							{
							// width is the limiting factor, so we have to reduce height so that width fits.
								ww = 1.0f;

								float newHeight = sw / tAspect;

								hh = sh / newHeight;
							}
							else
							{
							// exact match
							}
						}

						break;
					}
				}
			}

			float width, height;
			if ( mProperties->mAnchor & XUI_ANCHOR_RIGHT )
			{
				width = mParent->mWidth - mAnchorRightOffset;
			}
			else
			{
				width = mWidth;
			}
			if ( mProperties->mAnchor & XUI_ANCHOR_BOTTOM )
			{
				height = mParent->mHeight - mAnchorBottomOffset;
			}
			else
			{
				height = mHeight;
			}

			unsigned short indices[6] = { 0, 1, 2, 0, 2, 3 };
			VertexPositionTextureColor verts[4];
			verts[0].Position.x	= 0.0f;
			verts[0].Position.y	= 0.0f;
			verts[0].Position.z = 0.0f;
			verts[0].TexCoord.x = 0.0f;
			verts[0].TexCoord.y = 0.0f;
			verts[0].Color		= dwColor;

			verts[1].Position.x = width;
			verts[1].Position.y = 0.0f;
			verts[1].Position.z = 0.0f;
			verts[1].TexCoord.x = ww;//1.0f;
			verts[1].TexCoord.y = 0.0f;
			verts[1].Color		= dwColor;

			verts[2].Position.x = width;
			verts[2].Position.y = height;
			verts[2].Position.z = 0.0f;
			verts[2].TexCoord.x = ww;//1.0f;
			verts[2].TexCoord.y = hh;//1.0f;
			verts[2].Color		= dwColor;

			verts[3].Position.x = 0.0f;
			verts[3].Position.y = height;
			verts[3].Position.z = 0.0f;
			verts[3].TexCoord.x = 0.0f;
			verts[3].TexCoord.y = hh;//1.0f;
			verts[3].Color		= dwColor;

			D3DXMATRIX matFinal;
			D3DXMatrixTranspose( &matFinal, &mTransform );
			ATG::g_pd3dDevice->SetVertexShaderConstantF( 4, (const float *) &matFinal, 4 );
		
			ATG::g_pd3dDevice->SetTexture( 0, mTexture );

			ATG::g_pd3dDevice->DrawIndexedPrimitiveUP( D3DPT_TRIANGLELIST, 0, 4, 2, indices, D3DFMT_INDEX16, verts, sizeof( verts[0] ) );

		// TODO: restore every time for now, but every element should be responsible for its own transform..
			D3DXMatrixIdentity( &matFinal );
			ATG::g_pd3dDevice->SetVertexShaderConstantF( 4, (const float *) &matFinal, 4 );
		}
#ifdef _DEBUG
		bool drawOutline;
		switch ( mType )
		{
		case XET_SCENE:
		case XET_TEXT:
		case XET_IMAGE:
		case XET_GROUP:
		case XET_SLIDER:
		case XET_SCROLLEND:
			drawOutline = false;
			break;
		case XET_EDIT:
		case XET_LIST_ITEM:
			drawOutline = true;
			break;
		default:
			drawOutline = ( this == layer.mMouseOverElement );
			break;
		}
		if ( 0 && drawOutline )
		{
			if ( layer.mWhiteTexture == NULL )
			{
				layer.mWhiteTexture = Global.GetResources().GetTexture( "White" );
			}

			g_pd3dDevice->SetTexture( 0, layer.mWhiteTexture );

			DrawOutline( mTransform, mWidth, mHeight );
		}
#endif
	}

	if ( mType == XET_EDIT )
	{
		if ( layer.mWhiteTexture == NULL )
		{
			layer.mWhiteTexture = Global.GetResources().GetTexture( "White" );
		}

		g_pd3dDevice->SetTexture( 0, layer.mWhiteTexture );

		DrawOutline( mTransform, mWidth, mHeight, 0xff000000 );
	}

	if ( mType != XET_LIST && mType != XET_TEXT && mText.size() > 0 )
	{
		float w, h;
		font->GetTextExtent( mText.c_str(), &w, &h );

		Vector3 xoffset = mTransform.GetTranslation();

		if ( mTextPresenter )
		{
			xoffset.x += mTextPresenter->mPosition.x;
			xoffset.y += mTextPresenter->mPosition.y;

			mTextColor = mTextPresenter->mTextColor;
			mProperties->mOpacity = mTextPresenter->mProperties->mOpacity;
		}

		unsigned int drawColor;
		float fAlpha = mProperties->mOpacity * opacity;
		int iAlpha = (int) ( fAlpha * 255 );
		drawColor = ( iAlpha<<24 ) | ( mTextColor & 0x00ffffff );

		float cx = xoffset.x + mWidth * 0.5f;
		float cy = xoffset.y + mHeight * 0.5f;

		float drawX;

		if ( mProperties->mTextStyle & XUI_FONT_STYLE_RIGHT_ALIGN )
		{
			drawX = xoffset.x + mWidth - w;
		}
		else if ( mProperties->mTextStyle & XUI_FONT_STYLE_CENTER_ALIGN )
		{
			drawX = cx - w * 0.5f;
		}
		else //if ( mProperties->mTextStyle & XUI_FONT_STYLE_LEFT_ALIGN )
		{
			drawX = xoffset.x;
		}

		float drawY = cy - h * 0.5f;

		if ( mTextHideCharacter != 0 )
		{
			font->DrawTextA( drawX, drawY, drawColor, mHiddenText.c_str(), 0, 0.0f );
		}
		else
		{
			font->DrawTextA( drawX, drawY, drawColor, mText.c_str(), 0, 0.0f );
		}
		layer.mRenderStateSetup = RS_TEXT;
	}

	RECT savedScissors;
	DWORD savedScissorEnable;

	if ( mProperties && mProperties->mClipChildren )
	{		
		ATG::g_pd3dDevice->GetScissorRect( &savedScissors );
		ATG::g_pd3dDevice->GetRenderState( D3DRS_SCISSORTESTENABLE, &savedScissorEnable );

		Vector4 corner[2];
		corner[0] = Matrix::Transform( Vector3::Zero, mTransform );
		corner[1] = Matrix::Transform( Vector3( mWidth, mHeight, 0 ), mTransform );

		RECT scissors;
		scissors.left	= corner[0].x;
		scissors.top	= corner[0].y;
		scissors.right	= corner[1].x;
		scissors.bottom	= corner[1].y;
	
		scissors.left	= __max( 0.0f, scissors.left);
		scissors.right	= __max( scissors.left+1, scissors.right );
		scissors.top	= __max( 0.0f, scissors.top );
		scissors.bottom	= __max( scissors.top+1, scissors.bottom );
	
	// D3D doesn't like it if the scissor rect is outside the render target surface
		scissors.right	= __min( scissors.right, g_BackBufferWidth - 1 );
		scissors.bottom = __min( scissors.bottom, g_BackBufferHeight - 1);

		ATG::g_pd3dDevice->SetRenderState( D3DRS_SCISSORTESTENABLE, TRUE );
		ATG::g_pd3dDevice->SetScissorRect( &scissors );
	}

	XuiElement * child = mChild;
	while ( child )
	{
		child->Draw( layer, mTransform, mProperties->mOpacity * opacity );
		child = child->mNext;
	}

	if ( mProperties && mProperties->mClipChildren )
	{
		ATG::g_pd3dDevice->SetRenderState( D3DRS_SCISSORTESTENABLE, savedScissorEnable );
		ATG::g_pd3dDevice->SetScissorRect( &savedScissors );
	}
}

//

void XuiLayer::XuiList::Draw( XuiLayer & layer, const Matrix& xform, float opacity )
{
	
	ComputeTransform( xform );


#ifdef _DEBUG
	{
		g_pd3dDevice->SetTexture( 0, layer.mWhiteTexture );
		g_pd3dDevice->SetVertexDeclaration( layer.mVertexDecl );
		g_pd3dDevice->SetVertexShader( layer.mVertexShader );
		g_pd3dDevice->SetPixelShader( layer.mPixelShader );

		DrawOutline( mTransform, mWidth, mHeight );
	}
#endif

	// for now, draw scrollbar outline whether debug or not
	RECT savedScissors;
	DWORD savedScissorEnable;



	if ( mHasScrollbar )
	{
		float arrowWidth = GetArrowWidth();
		float arrowHeight = GetArrowHeight();

		// draw scrollbar region
		Vector3 xoffset( mTransform.GetTranslation() );

		DrawOutline( Vector3( xoffset.x + mWidth - arrowWidth, xoffset.y, 0.0f ),  arrowWidth, mHeight );

		// draw upArrow
		DrawOutline( Vector3( xoffset.x + mWidth - arrowWidth , xoffset.y, 0.0f ), arrowWidth, arrowHeight );

		// draw downArrow
		DrawOutline( Vector3( xoffset.x + mWidth - arrowWidth, xoffset.y + mHeight - arrowHeight, 0.0f ), arrowWidth, arrowHeight );


		if ( mProperties && mProperties->mClipChildren )
		{		
			ATG::g_pd3dDevice->GetScissorRect( &savedScissors );
			ATG::g_pd3dDevice->GetRenderState( D3DRS_SCISSORTESTENABLE, &savedScissorEnable );

			Vector4 corner[2];
			corner[0] = Matrix::Transform( Vector3::Zero, mTransform );
			corner[1] = Matrix::Transform( Vector3( mWidth, mHeight, 0 ), mTransform );

			RECT scissors;
			scissors.left	= corner[0].x;
			scissors.top	= corner[0].y;
			scissors.right	= corner[1].x;
			scissors.bottom	= corner[1].y;
		
			scissors.left	= __max( 0.0f, scissors.left);
			scissors.right	= __max( scissors.left+1, scissors.right );
			scissors.top	= __max( 0.0f, scissors.top );
			scissors.bottom	= __max( scissors.top+1, scissors.bottom );
		
		// D3D doesn't like it if the scissor rect is outside the render target surface
			scissors.right	= __min( scissors.right, g_BackBufferWidth - 1 );
			scissors.bottom = __min( scissors.bottom, g_BackBufferHeight - 1);

			ATG::g_pd3dDevice->SetRenderState( D3DRS_SCISSORTESTENABLE, TRUE );
			ATG::g_pd3dDevice->SetScissorRect( &scissors );
		}
	}

	// put list update code here since elements don't really get an update
	MouseOver( layer, mLastMouseX, mLastMouseY );

	Matrix mtx( mTransform );
	Vector4 tx = mtx.GetTranslation();
	tx.y += ( mListOffset - ( mFirstVisibleItem * GetListItemHeight() ) );
	mtx.SetTranslation( tx.x, tx.y, tx.z );

	//int items = layer.ListGetItemCount( (HXUIOBJ) this );
	int items = __min( layer.ListGetItemCount( (HXUIOBJ) this ), layer.ListGetVisibleItemCount( (HXUIOBJ) this ) );

	int childIndex = 0;
	XuiElement* child = mChild;
	while ( child && ( childIndex < items + mFirstVisibleItem ))
	{
		child->mShow = false;
		if ( childIndex >= mFirstVisibleItem && childIndex < items + mFirstVisibleItem )
		{
			child->mShow = true;
		}


		// iterate through the children of the child, 
		// for every item with a dataAssociation > -1
		// need to call layer.ListGetText, layer.ListGetImagePath
		// with the appropriate data association
		if ( child->mChild )
		{
			XuiElement* vc = child->mChild;
			while ( vc )
			{
				int dataAssociation = vc->mProperties->mDataAssociation;
				if ( dataAssociation > -1 )
				{
					// if we have a text object
					if ( vc->mType == XET_TEXTPRESENTER )
					{
						LPCWSTR text = layer.ListGetText( (HXUIOBJ) this, childIndex, dataAssociation );
						vc->mText = text;
					}

					// if we have an image object
					if ( vc->mType == XET_IMAGEPRESENTER )
					{
						LPCWSTR path = layer.ListGetImagePath( (HXUIOBJ) this, childIndex, dataAssociation );
						if ( path )
						{
							vc->mProperties->mImagePath = path;
							vc->mTexture = layer.GetTexture( vc->mProperties->mImagePath );

							if ( vc->mTexture )
							{
								vc->mTexture->AddRef();
							}
						}
						else if ( vc->mTexture )
						{
							vc->mTexture->Release();
							vc->mTexture = NULL;
						}
					}
				}

				vc = vc->mNext;
			}


		}
		else
		{
			LPCWSTR text = layer.ListGetText( (HXUIOBJ) this, childIndex );
			LPCWSTR path = layer.ListGetImagePath( (HXUIOBJ) this, childIndex );

			child->mText = text;
			if ( path )
			{
				int da = child->mProperties->mDataAssociation;


				child->mProperties->mImagePath = path;
				child->mTexture = layer.GetTexture( child->mProperties->mImagePath );
			}

			if ( child->mTexture )
			{
				child->mTexture->AddRef();
			}
		}


		child->Draw( layer, mtx, opacity );
		
		childIndex++;
		child = child->mNext;
	}

	if ( mUpArrow && mDnArrow )
	{
		ShowChildElements( layer, mUpArrow, true );
		ShowChildElements( layer, mDnArrow, true );

		mUpArrow->Draw( layer, mTransform, opacity );
		mDnArrow->Draw( layer, mTransform, opacity );
	}

	if ( mHasScrollbar && mProperties && mProperties->mClipChildren )
	{
		ATG::g_pd3dDevice->SetRenderState( D3DRS_SCISSORTESTENABLE, savedScissorEnable );
		ATG::g_pd3dDevice->SetScissorRect( &savedScissors );
	}

}

//

void XuiLayer::XuiCommonList::Draw( XuiLayer & layer, const Matrix& xform, float opacity )
{
	ComputeTransform( xform );

#ifdef _DEBUG
	{
		g_pd3dDevice->SetTexture( 0, layer.mWhiteTexture );
		g_pd3dDevice->SetVertexDeclaration( layer.mVertexDecl );
		g_pd3dDevice->SetVertexShader( layer.mVertexShader );
		g_pd3dDevice->SetPixelShader( layer.mPixelShader );

		DrawOutline( mTransform, mWidth, mHeight );
	}
#endif

	int items = layer.ListGetItemCount( (HXUIOBJ) this );

	int childIndex = 0;
	XuiElement* child = mChild;
	while ( child && ( childIndex < items ))
	{
		child->mShow = true;	// HACK?

		LPCWSTR text = layer.ListGetText( (HXUIOBJ) this, childIndex );
		LPCWSTR path = layer.ListGetImagePath( (HXUIOBJ) this, childIndex );

		child->mText = text;
		child->mProperties->mImagePath = path;
		child->mTexture = layer.GetTexture( child->mProperties->mImagePath );
		if ( child->mTexture )
		{
			child->mTexture->AddRef();
		}

		child->Draw( layer, mTransform, opacity );

		childIndex++;
		child = child->mNext;
	}
}

//

void XuiLayer::XuiFigure::Draw( XuiLayer & layer, const Matrix& xform, float opacity )
{
	if ( !mShow )
	{
		return;
	}

	ComputeTransform( xform );

	int width, height;
	if ( mProperties->mAnchor & XUI_ANCHOR_RIGHT )
	{
		width = mParent->mWidth - mAnchorRightOffset;
	}
	else
	{
		width = mWidth;
	}
	if ( mProperties->mAnchor & XUI_ANCHOR_BOTTOM )
	{
		height = mParent->mHeight - mAnchorBottomOffset;
	}
	else
	{
		height = mHeight;
	}

	if ( layer.mRenderStateSetup != RS_IMAGE )
	{
		g_pd3dDevice->SetVertexDeclaration(  layer.mVertexDecl );
		g_pd3dDevice->SetVertexShader( layer.mVertexShader );
		g_pd3dDevice->SetPixelShader( layer.mPixelShader );
		layer.mRenderStateSetup = RS_IMAGE;
	}

// draw figure points...
	g_pd3dDevice->SetTexture( 0, layer.mWhiteTexture );

	VertexPositionTextureColor verts[64];	// enough?
	int nVerts = mPoints.size();

	float sx = width / mPointsWidth;
	float sy = height / mPointsHeight;

	for ( int i = 0; i < nVerts; i++ )
	{
		verts[i].Position.x = mPoints[i].mPoint.x * sx;//__min( width, mPoints[i].mPoint.x );
		verts[i].Position.y = mPoints[i].mPoint.y * sy;//__min( height, mPoints[i].mPoint.y );
		verts[i].Position.z = 0.0f;
		verts[i].TexCoord	= Vector2::Zero;
		verts[i].Color		= mProperties->mFillColor;
	}

	D3DXMATRIX matFinal;
	D3DXMatrixTranspose( &matFinal, &mTransform );
	ATG::g_pd3dDevice->SetVertexShaderConstantF( 4, (const float *) &matFinal, 4 );

	ATG::g_pd3dDevice->DrawPrimitiveUP( D3DPT_TRIANGLEFAN, nVerts-2, verts, sizeof( verts[0] ) );

	XuiLayer::XuiElement::Draw( layer, xform, mProperties->mOpacity * opacity );
}

//

void XuiLayer::Update( float deltaTimeSecs )
{
}

//
int gDoDraw = 1;
void XuiLayer::Draw( void )
{
	if (!gDoDraw ) return;
	mRenderStateSetup = RS_UNKNOWN;

	if ( mWhiteTexture == NULL )
	{
		mWhiteTexture = Global.GetResources().GetTexture( "White" );
		if ( mWhiteTexture )
		{
			mWhiteTexture->AddRef();
		}
	}

	DWORD saveAlpha, saveStencil, saveZ, saveCull;

	ATG::g_pd3dDevice->GetRenderState( D3DRS_ALPHABLENDENABLE,		&saveAlpha );
	ATG::g_pd3dDevice->GetRenderState( D3DRS_STENCILENABLE,			&saveStencil );
	ATG::g_pd3dDevice->GetRenderState( D3DRS_ZENABLE,				&saveZ );
	ATG::g_pd3dDevice->GetRenderState( D3DRS_CULLMODE,				&saveCull );

	ATG::g_pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE,	TRUE );
	ATG::g_pd3dDevice->SetRenderState( D3DRS_SRCBLEND,			D3DBLEND_SRCALPHA );
	ATG::g_pd3dDevice->SetRenderState( D3DRS_DESTBLEND,			D3DBLEND_INVSRCALPHA );
	ATG::g_pd3dDevice->SetRenderState( D3DRS_STENCILENABLE, FALSE );
	ATG::g_pd3dDevice->SetRenderState( D3DRS_ZENABLE, FALSE );
	ATG::g_pd3dDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_NONE );

	Matrix xform;
	D3DXMatrixIdentity( &xform );
	
	Vector4 pos;
	pos.x = ((float)ATG::g_BackBufferWidth - 1280.0f) * 0.5f;
	pos.y = ((float)ATG::g_BackBufferHeight - 720.0f) * 0.5f;
	pos.z = 0.0f;

	std::list<Screen *>::iterator it = mScreens.begin();
	for ( ; it != mScreens.end(); ++it )
	{
		Screen * scr = *it;
		if ( scr->mVisible )
		{
			//offset = scr->mPosition;
			xform.SetTranslation( pos.x + scr->mPosition.x, pos.y + scr->mPosition.y, pos.z + scr->mPosition.z );

		// first child is always the Canvas
			XuiElement * c = scr->mChild->mChild;
			while ( c )
			{
			// ignore non-scene elements at the root level
				if ( c->mType == XET_SCENE )
				{
					c->Draw( *this, xform, 1.0f );
				}
				c = c->mNext;
			}
		}
	}

	ATG::g_pd3dDevice->SetRenderState( D3DRS_ALPHABLENDENABLE,	saveAlpha );
	ATG::g_pd3dDevice->SetRenderState( D3DRS_STENCILENABLE,		saveStencil );
	ATG::g_pd3dDevice->SetRenderState( D3DRS_ZENABLE,			saveZ );
	ATG::g_pd3dDevice->SetRenderState( D3DRS_CULLMODE,			saveCull );
}

//

HRESULT	XuiLayer::RegisterClass( XUIClass* xuiClass, HXUICLASS* hxuiClass )
{
// gotta make a copy
	XUIClass * theXuiClass = new XUIClass;
	*theXuiClass = *xuiClass;

	IntXuiClassMap::value_type v( std::wstring(xuiClass->szClassName), theXuiClass );

	std::pair<IntXuiClassMap::iterator, bool> result = mClassMap.insert( v );

	IntXuiClassMap::iterator & it = result.first;

	IntXuiClassMap::value_type & element = *it;

	*hxuiClass = (HXUICLASS) &element;

	return S_OK; 
}

//

HXUICLASS XuiLayer::GetObjectClass( HXUIOBJ hObj )
{
	IntXuiObj * obj = (IntXuiObj *) hObj;

	return obj->mHClass;
}

//

HRESULT XuiLayer::ElementGetFirstChild( HXUIOBJ parent, HXUIOBJ* child )
{
	if ( parent == mCanvas )
	{
		*child = mScreens.front();
	}
	else
	{
		XuiElement * xe = (XuiElement *) parent;
		if ( xe )
		{
			*child = xe->mChild;
		}
		else
		{
			*child = NULL;
		}
	}
	return S_OK;
}

//

HRESULT	XuiLayer::ElementGetId( HXUIOBJ obj, LPCWSTR* name )
{
	XuiElement * xe = (XuiElement *) obj;
	*name = xe->mId.c_str();
	return S_OK;
}

//

HRESULT XuiLayer::ElementGetNext( HXUIOBJ obj, HXUIOBJ* next )
{
	XuiElement * xe = (XuiElement*) obj;
	if ( xe->mType == XET_SCREEN )
	{
		*next = NULL;

		std::list<Screen*>::iterator it = mScreens.begin();
		for ( ; it != mScreens.end(); ++it )
		{
			if ( *it == xe )
			{
				++it;
				if ( it != mScreens.end() )
				{
					*next = *it;
				}
				break;
			}
		}
	}
	else
	{
		XuiElement * xe = (XuiElement *) obj;
		*next = xe->mNext;
	}
	return S_OK;
}

//

HRESULT	XuiLayer::ElementGetPivot( HXUIOBJ obj, D3DXVECTOR3 * pos )
{
	HRESULT result;
	XuiElement * xe = (XuiElement *) obj;

	if ( xe->mProperties )
	{
		*pos = xe->mProperties->mPivot;
		result = S_OK;
	}
	else
	{
		*pos = Vector3::Zero;
		result = E_FAIL;
	}

	return result;
}

//

HRESULT	XuiLayer::ElementGetPosition( HXUIOBJ obj, D3DXVECTOR3 * pos )
{
	HRESULT result;

	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		*pos = xe->mPosition;
		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}

	return result;
}

//

HRESULT XuiLayer::ElementSetPosition( HXUIOBJ obj, const D3DXVECTOR3 * pos )
{
	HRESULT result;

	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		xe->mPosition = *pos;
		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}
	return result;
}

//

HRESULT XuiLayer::ElementSetRotation( HXUIOBJ obj, const D3DXQUATERNION * rot )
{
	HRESULT result;
	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		xe->mRotation = *rot;
		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}
	return result;
}

//

HRESULT XuiLayer::ElementSyncVisual( HXUIOBJ obj )
{
	HRESULT result;

	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		//SliderBody
		if ( xe->mChild )
		{
			Vector3 sp = xe->mChild->mPosition;

			Vector3 xep = xe->mPosition;
			xe->mPosition += sp;

			xe->mChild->mPosition.x = 0.0f;
			xe->mChild->mPosition.y = 0.0f;

			xe->mWidth = xe->mChild->mWidth;
			xe->mHeight = xe->mChild->mHeight;

			xe->mProperties->mWidth = xe->mChild->mWidth;
			xe->mProperties->mHeight = xe->mChild->mHeight;

		}
		
		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}

	return result;
}
//

XuiLayer::XuiElement * XuiLayer::FindElementAtPoint( int x, int y )
{
	XuiElement * result = NULL;

	std::stack<XuiElement *> elStack;
	std::stack<Vector3> offsetStack;

	Vector3 resOffset;
	resOffset.x = ((float)ATG::g_BackBufferWidth - 1280.0f) * 0.5f;
	resOffset.y = ((float)ATG::g_BackBufferHeight - 720.0f) * 0.5f;
	resOffset.z = 0.0f;

	//std::list<Screen *>::iterator it = mScreens.begin();
	//for ( ; it != mScreens.end(); ++it )

	std::list<Screen *>::reverse_iterator it = mScreens.rbegin();
	for ( ; it != mScreens.rend(); ++it )
	{
		Screen * scr = *it;
		if ( scr->mActive )
		{
			XuiElement * c = scr->mChild;
			while ( c )
			{
				elStack.push( c );
				offsetStack.push( resOffset + scr->mPosition + c->mPosition );
				c = c->mNext;
			}
		}
	}

// breadth-first search - whichever IsPointInside returns true last, wins.

	while ( ! elStack.empty() )
	{
		XuiElement * el = elStack.top();
		elStack.pop();

		Vector3 offset = offsetStack.top();
		offsetStack.pop();

		while ( el ) 
		{
			if ( el->mShow )
			{
				Vector3 pos( offset + el->mPosition );

				{
					Vector3 cumOffset = el->mPosition;
					XuiElement * p = el->mParent;
					while ( p )
					{
						cumOffset += el->mParent->mPosition;
						p = p->mParent;
					}

					int dummy = 1;
				}

				if ( el->IsPointInside( x - pos.x, y - pos.y ) )
				{
					switch ( el->mType )
					{
					case XET_BUTTON:
					case XET_NAVBUTTON:
					case XET_BACKBUTTON:
					case XET_LIST:
					case XET_EDIT:
					case XET_SLIDER:
					case XET_CHECKBOX:
					case XET_COMMON_LIST:
						result = el;
						break;
					}
				// Don't stop...keep going deeper
				}

				if ( el->mChild )
				{
					elStack.push( el->mChild );

					offsetStack.push( pos );
				}
			}
			el = el->mNext;
		}
	}

	return result;
}

//

HRESULT XuiLayer::ElementGetScale( HXUIOBJ obj, D3DXVECTOR3* scale )
{
	HRESULT result;

	XuiElement * el = (XuiElement *) obj;
	if ( el )
	{
		*scale = el->mProperties->mScale;
		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}

	return result;
}

//

HRESULT	XuiLayer::ElementGetFullXForm( HXUIOBJ hObj, D3DXMATRIX* xui_xform )
{
	HRESULT result;
	XuiElement * xe = (XuiElement *) hObj;
	if ( xe )
	{
		D3DXMATRIX mat;
		D3DXMatrixIdentity( &mat );

		D3DXQUATERNION qI;
		D3DXQuaternionIdentity( &qI );

		XuiElement * el = xe;
		while ( el )
		{
			D3DXVECTOR3 * trans = &(el->mPosition);
			D3DXVECTOR3 * scale = (el->mProperties) ? &(el->mProperties->mScale) : (D3DXVECTOR3*) &Vector3::One;
			D3DXQUATERNION * rot = &(el->mRotation);
			D3DXVECTOR3* pivot = (el->mProperties ) ? &(el->mProperties->mPivot) : (D3DXVECTOR3*) &Vector3::Zero;

			D3DXMATRIX elMat;
			D3DXMatrixTransformation( &elMat, pivot, &qI, scale, pivot, rot, trans );

			D3DXMatrixMultiply( &mat, &mat, &elMat );

			el = el->mParent;
		}

		*xui_xform = mat;

		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}

	return result;
}

//

void XuiLayer::MouseEvent( UINT msg, int x, int y )
{
	switch ( msg )
	{
	case WM_LBUTTONDOWN:
		{
			XuiElement * el = FindElementAtPoint( x, y );
			
			if ( el && el->mEnabled )
			{
			// find screen containing element
				XuiElement * p = el->mParent;
				while ( p && p->mType != XET_SCREEN )
				{
					p = p->mParent;
				}

				Screen * parentScreen = ( p ) ? (Screen *) p : NULL;

				if ( el->mType == XET_NAVBUTTON )
				{
				//  navigate to new scene, el->mPressPath
					char s[_MAX_PATH];
					int i;
					for ( i = 0; i < el->mProperties->mPressPath.size(); i++ )
					{
						s[i] = (char) el->mProperties->mPressPath[i];
					}
					s[i] = 0;

					if ( strlen( s ) > 0 )
					{
						HXUIOBJ newScene;
						XuiSceneCreate( NULL, s, NULL, &newScene );
						XuiSceneNavigateForward( parentScreen, true, newScene, 0 );
					}
				}
				else if ( el->mType == XET_LIST )
				{
					ListHandleMousePress( (HXUIOBJ) el, mMouseX, mMouseY );
				}
				else if ( el->mType == XET_SLIDER )
				{
					SliderHandleMousePress( (HXUIOBJ) el, mMouseX, mMouseY );
				}
				else if ( el->mType == XET_CHECKBOX )
				{
					CheckboxHandleMousePress( (HXUIOBJ) el, mMouseX, mMouseY );
				}

				switch ( el->mType )
				{
				case XET_BUTTON:
				case XET_NAVBUTTON:
				case XET_LIST:
				case XET_COMMON_LIST:
				case XET_LIST_ITEM:
				case XET_CHECKBOX:

					if ( Audio.Instance.Enable )
					{
						Audio.Instance.PlayCue( AudioCue::UIButtonPress );
					}

				// play press anim if it has one
					if ( el->mTimeline )
					{
						XUINamedFrame * nf = XUITimeline_FindNamedFrame( el->mTimeline, L"Press" );
						if ( nf )
						{
							XUITimeline_GotoFrame( el->mTimeline, nf->m_dwFrame );
							if ( el->mTimeline->m_state.m_nState )
							{
								AddTimeline( el->mTimeline );
							}
						}
					}

				default:
					break;
				}

				std::list<std::pair<XUIObjectMethods *, XuiElement * > > methodsToCall;

				mPressingElement = el;

				XuiElement * parent = el->mParent;
				while ( parent )
				{
					if ( parent->mXuiClass )
					{
						methodsToCall.push_back( std::pair<XUIObjectMethods *,XuiElement*>( &(parent->mXuiClass->Methods), parent ) );
					}
					parent = parent->mParent;
				}

				std::list<std::pair<XUIObjectMethods *, XuiElement * > >::iterator it = methodsToCall.begin();
				for ( ; it != methodsToCall.end(); ++it )
				{
					XUINotifyPressing xmsg;
					xmsg.dwNotify = XN_PRESSING;
					xmsg.UserIndex = 0;
					Notify( &xmsg, *(it->first), it->second, el );
				}

				if ( el->mType == XET_BACKBUTTON && parentScreen != NULL && parentScreen->mNavBack != NULL )
				{
					XuiSceneNavigateBack( parentScreen, parentScreen->mNavBack, 0 );
				}
			}
		}
		break;
	case WM_LBUTTONUP:
		{
			bool bSkipNotify = false;

			if ( mLastPressedElement && mLastPressedElement->mType == XET_EDIT )
			{
				((XuiEdit *)mLastPressedElement)->UnSelect();
			}

			if ( mPressingElement )
			{
				if ( mPressingElement->mType == XET_SLIDER )
				{
					SliderHandleMouseRelease( mPressingElement, mMouseX, mMouseY );
				}
				else if ( mPressingElement->mType == XET_LIST )
				{
					XuiList *xl = (XuiList *)mPressingElement;
					bSkipNotify = xl->mScrolling;

					ListHandleMouseRelease( mPressingElement, mMouseX, mMouseY );
				}


				XuiElement * parent = mPressingElement;
				while ( parent && mPressingElement )
				{
					if ( parent->mXuiClass && !bSkipNotify )
					{
						XUINotifyPress xmsg;
						xmsg.dwNotify = XN_PRESS;
						xmsg.UserIndex = 0;

						Notify( &xmsg, parent->mXuiClass->Methods, parent, mPressingElement );
						//parent->mCustomClass->HandlePress( mPressingElement, 0 );
					}
					parent = parent->mParent;
				}

				mLastPressedElement = mPressingElement;
				
				if ( mLastPressedElement && mLastPressedElement->mType == XET_EDIT )
				{
					((XuiEdit *)mLastPressedElement)->Select();
				}
				mPressingElement = NULL;
			}
		}
		break;
	case WM_MOUSEMOVE:
		{
			mMouseX = x;
			mMouseY = y;

			XuiElement * el = FindElementAtPoint( x, y );
			if ( el != mMouseOverElement )
			{
				if ( el )
				{
					char id[64];
					int i;
					for ( i = 0; i < el->mId.length(); i++ )
					{
						id[i] = el->mId[i];
					}
					id[i] = 0;
					//Debug::Print( "MO: %s %s\n", XuiElementTypeNames[el->mType], id );

				}
				else
				{
					//Debug::Print( "MO: null\n" );
				}



				/*
				if ( mMouseOverElement )
				{
					XUIMessage killMsg;
					killMsg.dwMessage = XM_KILL_FOCUS;
					killMsg.pvData = (HXUIOBJ)mMouseOverElement;
					Message( &killMsg, mMouseOverElement );
				}

				mMouseOverElement = el;

				if ( mMouseOverElement )
				{
					XUIMessage setMsg;
					setMsg.dwMessage = XM_SET_FOCUS;
					setMsg.pvData = (HXUIOBJ) mMouseOverElement;
					Message( &setMsg, mMouseOverElement );
				}
				*/

				// send a notifyKillFocus
				XuiElement * parent = mMouseOverElement;
				while ( parent && mMouseOverElement )
				{
					if ( parent->mXuiClass )
					{
						XUINotifyFocus xmsg;
						xmsg.dwNotify = XN_KILL_FOCUS;
						xmsg.hObjSource = 0;

						Notify( &xmsg, parent->mXuiClass->Methods, parent, mMouseOverElement );
					}
					parent = parent->mParent;
				}

				mMouseOverElement = el;
				
				//move above functionality into ElementSetFocus
				ElementSetFocus( (HXUIOBJ)mMouseOverElement );

/*
				XuiElement * parent = mMouseOverElement;
				while ( parent && mMouseOverElement )
				{
					if ( parent->mXuiClass )
					{
						XUIMessage xmsg;
						xmsg.dwMessage = XM_KILL_FOCUS;
						xmsg.pvData = (HXUIOBJ)mMouseOverElement;
						Message( &xmsg, mMouseOverElement );
					}
					parent = parent->mParent;
				}

				mMouseOverElement = el;
				parent = mMouseOverElement;
				while ( parent && mMouseOverElement )
				{
					if ( parent->mXuiClass )
					{
						XUIMessage xmsg;
						xmsg.dwMessage = XM_SET_FOCUS;
						xmsg.pvData = (HXUIOBJ) mMouseOverElement;
						Message( &xmsg, mMouseOverElement );
					}
					parent = parent->mParent;
				}
*/
			}


			// send a notifySetFocus
			XuiElement * parent = mMouseOverElement;
			while ( parent && mMouseOverElement )
			{
				if ( parent->mXuiClass )
				{
					XUINotifyFocus xmsg;
					xmsg.dwNotify = XN_SET_FOCUS;
					xmsg.hObjSource = 0;

					Notify( &xmsg, parent->mXuiClass->Methods, parent, mMouseOverElement );
				}
				parent = parent->mParent;
			}

			if ( el )
			{
				if ( el->mType == XET_SLIDER )
				{
					SliderHandleMouseOver( (HXUIOBJ) el, mMouseX, mMouseY );
				}
				else if ( el->mType == XET_LIST )
				{
					ListHandleMouseOver( (HXUIOBJ) el, mMouseX, mMouseY );
				}
			}
		}
		break;
	}
}

//
void XuiLayer::CharEvent( WCHAR character )
{
	if ( mLastPressedElement && mLastPressedElement->mType == XET_EDIT )
	{
		XuiEdit* edit = (XuiEdit *)mLastPressedElement;

		if ( edit->mDrawCursor )
		{
			edit->ProcessChar( character );
		}
	}
}

//
void XuiLayer::KeyUpEvent( WORD keycode )
{
	if ( mLastPressedElement && mLastPressedElement->mType == XET_EDIT )
	{
		XuiEdit* edit = (XuiEdit *)mLastPressedElement;

		if ( edit->mDrawCursor )
		{
			edit->ProcessKeyCode( keycode );
		}

	}
}

XuiLayer::Screen * XuiLayer::GetScreenFromElement( XuiLayer::XuiElement * el )
{
	XuiElement * xe = el;
	while ( xe && ( xe->mType != XET_SCREEN ) )
	{
		xe = xe->mParent;
	}

	return ( xe && ( xe->mType == XET_SCREEN )  ) ? (Screen *) xe : NULL;
}

//

HXUIOBJ XuiLayer::SceneGetBackScene( HXUIOBJ obj )
{
	Screen * screen = GetScreenFromElement( (XuiElement *) obj );
	return screen ? screen->mNavBack : NULL;
}

//

HRESULT	XuiLayer::SceneNavigateBack( HXUIOBJ cur, HXUIOBJ back, BYTE user )
{
	// need to possibly reset some values in XuiLayer
	Reset();


	Screen * curScreen = GetScreenFromElement( (XuiElement *) cur );
	Screen * backScreen = GetScreenFromElement( (XuiElement *) back );

	if ( curScreen->mNavBack == back )
	{
		backScreen->mActive		= true;
		backScreen->mVisible	= true;
		backScreen->mNavForward = NULL;

		curScreen->mActive		= false;
		curScreen->mVisible		= false;

		if ( mPressingElement )
		{
			Screen * s = GetScreenFromElement( mPressingElement );
			if ( s == curScreen )
			{
				mPressingElement = NULL;
			}
		}

		DestroyObject( curScreen );



		// we may want to make a SetFocus call if we are moving back to a screen
		// that was previously created
		// want to call SetFocus on the first child that is of type XET_SCREEN?
		// or do we want to find the first child that has an mXuiClass member?

		XuiElement *child = (XuiElement *) backScreen;
		while ( child && child->mType != XET_SCENE )
		{
			child = child->mChild;
		}


		if ( child )
		{
			XUINotifyFocus xmsg;
			xmsg.dwNotify = XN_SET_FOCUS;
			xmsg.hObjSource = 0;

			if ( child->mXuiClass )
			{
				Notify( &xmsg, child->mXuiClass->Methods, child, (HXUIOBJ)child );
			}
		}
	}
	else
	{
#ifdef _DEBUG
		__asm int 3;
#endif
	}

	return S_OK;
}

//

HRESULT	XuiLayer::SceneNavigateBackToFirst( HXUIOBJ obj, BYTE user )
{
	Screen * cur = GetScreenFromElement( (XuiElement *) obj );
	Screen * prev = cur;
	while ( cur && cur->mNavBack )
	{
		prev = cur;
		cur = cur->mNavBack;
		if ( cur )
		{
			DestroyObject( prev );
			prev = NULL;
		}
	}

	if ( cur )
	{
		cur->mActive = true;
		cur->mVisible = true;
		cur->mNavForward = NULL;
	}
	else
	{
	// no active scene?
	}

	return S_OK;
}

//

HRESULT	XuiLayer::SceneNavigateFirst( HXUIOBJ obj1, HXUIOBJ obj2, BYTE user )
{
	// need to possibly reset some values in XuiLayer
	Reset();


	Screen * screen		= GetScreenFromElement( (XuiElement *) obj2 );
	screen->mNavBack	= NULL;
	screen->mNavForward = NULL;


	// obj1 is supposed to be the parent object of obj2
	// unfortunately, it seems that in the xbox version of Xui,
	// this function actually "creates" this relationship
	// therefore, in our code, we need to also "create" this relationship
	// instead of making obj2 an actual child of obj1, make it simply appear
	// in the screens list, immediately after obj1

	// also see SceneNavigateForward as it appears to need to do the same thing


	Screen * s1 = GetScreenFromElement( (XuiElement *) obj1 );
	if ( s1 && screen )
	{
		// remove screen from the list
		mScreens.remove( screen );


		std::list<Screen*>::iterator it = mScreens.begin();
		while ( (*it) != s1 && it != mScreens.end() )
		{
			it++;
		}

		if ( it != mScreens.end() )
		{
			it++;
		}
		// 
		mScreens.insert( it, screen );
	}

// we're ending up with other active screens here. probably need to
// delete screens that aren't part of the newly active navigation chain.

// we can have multiple active screens...
/*
	std::list< Screen *>::iterator it = mScreens.begin();
	for ( ; it != mScreens.end(); ++it )
	{
		Screen * s = *it;
		if ( s != screen && s->mActive )
		{
			s->mActive = false;
		}
	}
*/
	return S_OK;
}

//

HRESULT	XuiLayer::SceneNavigateForward( HXUIOBJ obj, bool stayVisible, HXUIOBJ fwd, BYTE user )
{
	// need to possibly reset some values in XuiLayer
	Reset();


	Screen * back	= GetScreenFromElement( (XuiElement *) obj );
	Screen * screen	= GetScreenFromElement( (XuiElement *) fwd );

	screen->mNavBack	= back;
	screen->mNavForward	= NULL;

	back->mActive	= false;
	back->mVisible	= stayVisible;
	screen->mActive = true;



	if ( back && screen )
	{
		// remove screen from the list
		mScreens.remove( screen );


		std::list<Screen*>::iterator it = mScreens.begin();
		while ( (*it) != back && it != mScreens.end() )
		{
			it++;
		}

		if ( it != mScreens.end() )
		{
			it++;
		}
		// 
		mScreens.insert( it, screen );
	}



	return S_OK;
}

//

HRESULT XuiLayer::SceneResetCurrent()
{
	Reset();

	return S_OK;
}

//

HRESULT	XuiLayer::ElementSetBounds( HXUIOBJ obj, float width, float height )
{
	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		xe->mWidth = width;
		xe->mHeight = height;
	}

	return S_OK;
}

//

HRESULT XuiLayer::ElementGetBounds( HXUIOBJ obj, float * width, float * height )
{
	HRESULT result = E_FAIL;
	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		*width = xe->mWidth;
		*height = xe->mHeight;
		result = S_OK;
	}
	else
	{
		*width = *height = 0.0f;
	}
	return result;
}

//

bool XuiLayer::HandleIsValid( HXUIOBJ obj )
{
	XuiElement * xe = (XuiElement *) obj;

	bool result = ( xe && ( xe->mZeroIfValid == 0 ) );

	return result;
}

//

HRESULT	XuiLayer::ElementGetParent( const HXUIOBJ obj, HXUIOBJ* parent )
{
	HRESULT result;
	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		*parent = xe->mParent;
		result = S_OK;
	}
	else
	{
		*parent = NULL;
		result = E_FAIL;
	}
	return result;
}

//

HRESULT	XuiLayer::SliderGetValue( HXUIOBJ obj, int * value )
{
	HRESULT result;
	XuiSlider * xs = (XuiSlider *) obj;
	if ( xs )
	{
		*value = xs->mProperties->mValue;
		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}

	return result;
}

//

HRESULT XuiLayer::SliderSetValue( HXUIOBJ obj, int value )
{
	XuiSlider * xs = (XuiSlider *) obj;
	if ( xs )
	{
		int val = value;
		
		val = __max( xs->mProperties->mRangeMin, val );
		val = __min( xs->mProperties->mRangeMax, val );

		xs->mProperties->mValue = val;
		int pcnt = xs->CalculatePositionFromValue();

		if ( xs->mChild && xs->mChild->mTimeline )
		{
			xs->mChild->mTimeline->GotoFrame( pcnt/*value*/ );
		}
		return S_OK;
	}
	return E_FAIL;
}

//

void XuiLayer::SliderSetRange( HXUIOBJ obj, int minRange, int maxRange )
{
	XuiSlider * xs = (XuiSlider *) obj;

	if ( xs )
	{
		xs->mProperties->mRangeMin = minRange;
		xs->mProperties->mRangeMax = maxRange;
		xs->CalculatePositionFromValue();
	}
}

//

HRESULT XuiLayer::SliderGetRange( HXUIOBJ obj, int * minRange, int * maxRange )
{
	HRESULT result;
	XuiSlider * xs = (XuiSlider *) obj;
	if ( xs )
	{
		*minRange = xs->mProperties->mRangeMin;
		*maxRange = xs->mProperties->mRangeMax;

		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}

	return result;
}

//
void	XuiLayer::SliderHandleMousePress( HXUIOBJ obj, int mouseX, int mouseY )
{
	XuiSlider *xe = (XuiSlider *)obj;

	Vector3 pos( xe->mPosition );
	XuiElement * parent = xe->mParent;
	while ( parent )
	{
		pos += parent->mPosition;
		parent = parent->mParent;
	}

	int dx = mouseX - pos.x;
	int dy = mouseY - pos.y;

	xe->HandlePress( *this, dx, dy );
}

//
void	XuiLayer::SliderHandleMouseRelease( HXUIOBJ obj, int mouseX, int mouseY )
{
	XuiSlider *xe = (XuiSlider *)obj;

	Vector3 pos( xe->mPosition );
	XuiElement * parent = xe->mParent;
	while ( parent )
	{
		pos += parent->mPosition;
		parent = parent->mParent;
	}

	int dx = mouseX - pos.x;
	int dy = mouseY - pos.y;

	xe->HandleRelease( *this, dx, dy );
}

//
void	XuiLayer::SliderHandleMouseOver( HXUIOBJ obj, int mouseX, int mouseY )
{
	// need to generate an XN_VALUE_CHANGED message
	std::list<std::pair<XUIObjectMethods *, XuiElement * > > methodsToCall;

	XuiSlider *xe = (XuiSlider *)obj;

	Vector3 pos( xe->mPosition );
	XuiElement * parent = xe->mParent;
	while ( parent )
	{

		if ( parent->mXuiClass )
		{
			methodsToCall.push_back( std::pair<XUIObjectMethods *,XuiElement*>( &(parent->mXuiClass->Methods), parent ) );
		}

		pos += parent->mPosition;
		parent = parent->mParent;
	}

	int dx = mouseX - pos.x;
	int dy = mouseY - pos.y;

	xe->MouseOver( *this, dx, dy );

	// now send XN_VALUE_CHANGED message
	std::list<std::pair<XUIObjectMethods *, XuiElement * > >::iterator it = methodsToCall.begin();
	for ( ; it != methodsToCall.end(); ++it )
	{
		XUINotifyValueChanged xmsg;
		xmsg.dwNotify = XN_VALUE_CHANGED;
		XuiSliderGetValue( obj, &xmsg.nValue );
		
		Notify( &xmsg, *(it->first), it->second, xe );
	}
}

//
void	XuiLayer::CheckboxHandleMousePress( HXUIOBJ obj, int mouseX, int mouseY )
{
	XuiCheckbox *xe = (XuiCheckbox *)obj;

	Vector3 pos( xe->mPosition );
	XuiElement * parent = xe->mParent;
	while ( parent )
	{
		pos += parent->mPosition;
		parent = parent->mParent;
	}

	int dx = mouseX - pos.x;
	int dy = mouseY - pos.y;

	xe->HandlePress( *this, dx, dy );
}

//
void	XuiLayer::ListHandleMousePress( HXUIOBJ obj, int mouseX, int mouseY )
{
	XuiList *xe = (XuiList *)obj;

	Vector3 pos( xe->mPosition );
	XuiElement * parent = xe->mParent;
	while ( parent )
	{
		pos += parent->mPosition;
		parent = parent->mParent;
	}

	int dx = mouseX - pos.x;
	int dy = mouseY - pos.y;

	xe->HandlePress( *this, dx, dy );

	// do some stuff here checking whether scrollbar visible and if so,
	// whether over up arrow, down arrow, or slider bar
	// need to check for scrolling if NumVisibleItems != numItems
	/*
	int nItems = ListGetItemCount( obj );
	int nVisible = xe->GetNumVisibleItems( *this );

	Vector3 pos( xe->mPosition );
	XuiElement * parent = xe->mParent;
	while ( parent )
	{
		pos += parent->mPosition;
		parent = parent->mParent;
	}

	if ( nItems != nVisible )
	{
				

	}

	// select item if we are not scrolling the list of items
	if ( !xe->mScrolling )
	{

		int dy = mouseY - pos.y;
		int item = dy / (mFont->GetFontHeight()+4);	//need to do something with mFont, 

		ListSetCurSel( (HXUIOBJ) xe, item );
	}
	*/
}

//
void	XuiLayer::ListHandleMouseOver( HXUIOBJ obj, int mouseX, int mouseY )
{
	// need to check if scrollbar is visble, and if we are dragging the scrollbar
	// or holding down either the up arrow or down arrow
	XuiList *xe = (XuiList *)obj;

	Vector3 pos( xe->mPosition );
	XuiElement * parent = xe->mParent;
	while ( parent )
	{
		pos += parent->mPosition;
		parent = parent->mParent;
	}

	int dx = mouseX - pos.x;
	int dy = mouseY - pos.y;

	xe->MouseOver( *this, dx, dy );
}

//
void	XuiLayer::ListHandleMouseRelease( HXUIOBJ obj, int mouseX, int mouseY )
{
	// need to end scrolling
	XuiList *xe = (XuiList *)obj;

	Vector3 pos( xe->mPosition );
	XuiElement * parent = xe->mParent;
	while ( parent )
	{
		pos += parent->mPosition;
		parent = parent->mParent;
	}

	int dx = mouseX - pos.x;
	int dy = mouseY - pos.y;

	xe->HandleRelease( *this, dx, dy );
}

HRESULT XuiLayer::ListInsertItems( HXUIOBJ obj, int pos, int nitems )
{
	HRESULT result = E_FAIL;
	XuiList * xl = (XuiList *) obj;
	if ( xl )
	{

		XUIMessage msg;
		XUIMessageInsDelItems insMsg;
		XuiMessageInsertItems( &msg, &insMsg, pos, nitems );
		Message( &msg, xl );	
		result = S_OK;



		XuiElement * child = xl->mChild;
		int itemCount = 0;

		// count the number of children that are list items
		while ( child )
		{
			if ( child->mType == XET_LIST_ITEM )
			{
				itemCount++;
			}

			child = child->mNext;
		}

		// create list items 
		// currently ignore the insertion position
		// append to end of list until itemCount == nItems
		if ( itemCount > 0 )
		{
			HXUIOBJ last = ListGetItemControl( obj, itemCount - 1 );

			XuiElement * lc = (XuiElement *)last;

			while ( itemCount < nitems )
			{
				XuiElement * listItem = lc->Clone();

				// need to create a visual for the listItem
				if ( listItem->mVisualID )
				{
					XuiVisual * xuiVis = mVisual.mVisuals[ listItem->mVisualID ];
					if ( xuiVis )
					{
					// XuiSceneBlank is interfering with other things - not sure how default visual timelines are supposed
					// to interact with element timelines...
						if ( xuiVis->mId.compare( L"XuiSceneBlank" ) != 0 )
						{
							std::list<FileElement> elementList;
							std::list<FileElement>::const_iterator it = xuiVis->mFileElement->m_children.begin();
							++it;	// skip visual properties
							for ( ; it != xuiVis->mFileElement->m_children.end(); ++it )
							{
								elementList.push_back( *it );
							}
							mCreatingVisualElements = true;
							CreateElements( NULL, elementList, listItem );
							mCreatingVisualElements = false;
						}
					}
				}


				listItem->mParent = lc->mParent;
				listItem->mNext = lc->mNext;
				lc->mNext = listItem;
				lc = lc->mNext;
				itemCount++;
			}
		}

		if ( xl->mType != XET_COMMON_LIST )
		{
			child = xl->mChild;
			XuiElement * prevChild = NULL;
			
			float cx = 0.0f;
			float cy = 0.0f;

			itemCount = 0;

			int itemHeight = 0;

			while ( child )
			{
				if ( child->mType == XET_LIST_ITEM )
				{
					if ( itemCount == 0 )
					{
						child->mPosition.x = cx;
						child->mPosition.y = cy;
					}
					else
					{
						child->mPosition.x = cx;	
						child->mPosition.y = prevChild->mPosition.y + prevChild->mHeight + prevChild->mProperties->mInterItemSpacing.y;
					}

					itemHeight += child->mHeight + child->mProperties->mInterItemSpacing.y;

					prevChild = child;
					itemCount++;
				}


				child = child->mNext;
			}


		// maybe
		// make list scrollable
			xl->Resize( *this );
		}

	}
	return result;
}

void XuiLayer::ListDeleteItems( HXUIOBJ obj, int pos, int nitems )
{
	XuiList * xl = (XuiList *) obj;
	if ( xl )
	{
		XUIMessage msg;
		XUIMessageInsDelItems insMsg;
		XuiMessageDeleteItems( &msg, &insMsg, pos,  nitems );
		Message( &msg, xl );
	}
}

int	XuiLayer::ListGetCurSel( HXUIOBJ obj, void * a )
{
	int result;
	XuiList * xl = (XuiList *) obj;
	if ( xl )
	{
		XUIMessage msg;
		XUIMessageItemHandle insMsg;
		XuiMessageGetCurSel( &msg, &insMsg );
		Message( &msg, xl );
		result = insMsg.iItem;

		result = xl->mCurSel;
	}
	else
	{
		result = -1;
	}
	return result;
}

void XuiLayer::ListSetCurSel( HXUIOBJ obj, int item )
{
	XuiList * xl = (XuiList *) obj;
	if ( xl )
	{
		int prevItem = ListGetCurSel( obj, NULL );

		if ( item != prevItem )
		{
		// guess we gotta send both of these?
			XUIMessage msg;
			XUIMessageSetCurSel insMsg;
			XuiMessageSetCurSel( &msg, &insMsg, item );
			Message( &msg, xl );

			XuiMessage( &msg, XM_NOTIFY );
			XUINotify notify;
			XUINotifySelChanged selChangedMsg;
			XuiNotifySelChanged( &msg, &notify, &selChangedMsg, obj, item, prevItem );
			Message( &msg, xl );

			xl->mCurSel = item;
		}
	}

	HXUIOBJ io = 0;
	if ( item > -1 )
	{
		io = ListGetItemControl( obj, item );
	}
	
	ElementSetFocus( io );
}

void XuiLayer::ListSetText( HXUIOBJ obj, int item, const WCHAR * text )
{
	XuiList * xl = (XuiList *) obj;
	if ( xl )
	{
		XUIMessage msg;
		XUIMessageSetSourceText insMsg;
		XuiMessageSetSourceText( &msg, &insMsg, item, 0, TRUE, text );
		Message( &msg, xl );
	}
}

//

LPCWSTR XuiLayer::ListGetText( HXUIOBJ obj, int item )
{
	LPCWSTR result = NULL;
	XuiList * xl = (XuiList *) obj;
	if ( xl )
	{
		XUIMessage msg;
		XUIMessageGetSourceText insMsg;
		XuiMessageGetSourceText( &msg, &insMsg, item, 0, TRUE );
		Message( &msg, xl );
		result = insMsg.szText;
	}
	return result;
}

//

LPCWSTR XuiLayer::ListGetText( HXUIOBJ obj, int item, int dataAssociation )
{
	LPCWSTR result = NULL;
	XuiList * xl = (XuiList *) obj;
	if ( xl )
	{
		XUIMessage msg;
		XUIMessageGetSourceText insMsg;
		XuiMessageGetSourceText( &msg, &insMsg, item, dataAssociation, TRUE );
		Message( &msg, xl );
		result = insMsg.szText;
	}
	return result;
}

//

int	XuiLayer::ListGetItemCount( HXUIOBJ obj )
{
	int result = 0;
	XuiList * xl = (XuiList *) obj;
	if ( xl )
	{
		XUIMessage msg;
		XUIMessageItemCount insMsg;
		XuiMessageGetItemCount( &msg, &insMsg, XUI_ITEMCOUNT_ALL );
		Message( &msg, xl );
		result = insMsg.cItems;
	}
	return result;
}

int XuiLayer::ListGetVisibleItemCount( HXUIOBJ obj )
{
	int result = 0;
	XuiList * xl = (XuiList *) obj;
	if ( xl )
	{
		result = xl->GetNumVisibleItems( *this );
	}

	return result;
}

int XuiLayer::ListGetTopItem( HXUIOBJ obj )
{
	int result = 0;
	XuiList * xl = (XuiList *) obj;
	if ( xl ) 
	{

	}
	return 0;
}

void XuiLayer::ListSetImagePath( HXUIOBJ obj, int item, const WCHAR * path )
{
	XuiList * xl = (XuiList *) obj;
	if ( xl )
	{
		XUIMessage msg;
		XUIMessageSetSourceImage insMsg;
		XuiMessageSetSourceImage( &msg, &insMsg, item, 0, TRUE, path, NULL, obj );
		Message( &msg, xl );
	}
}

//

LPCWSTR XuiLayer::ListGetImagePath( HXUIOBJ obj, int item )
{
	LPCWSTR result = NULL;
	XuiList * xl = (XuiList *) obj;
	if ( xl )
	{
		XUIMessage msg;
		XUIMessageGetSourceImage insMsg;
		XuiMessageGetSourceImage( &msg, &insMsg, item, 0, TRUE );
		Message( &msg, xl );
		result = insMsg.szPath;
	}
	return result;
}

//

LPCWSTR XuiLayer::ListGetImagePath( HXUIOBJ obj, int item, int dataAssociation )
{
	LPCWSTR result = NULL;
	XuiList * xl = (XuiList *) obj;
	if ( xl )
	{
		XUIMessage msg;
		XUIMessageGetSourceImage insMsg;
		XuiMessageGetSourceImage( &msg, &insMsg, item, dataAssociation, TRUE );
		Message( &msg, xl );
		result = insMsg.szPath;
	}
	return result;
}

//

HRESULT	XuiLayer::ListSetCurSelVisible( HXUIOBJ obj, int item )
{
	HRESULT result;
	XuiList * xl = (XuiList *) obj;
	if ( xl )
	{
		ListSetCurSel( obj, item );

		if ( xl->mType == XET_COMMON_LIST )
		{
			XuiElement * c = xl->mChild;
			for ( int i = 0; i < item; i++ )
			{
				c = c->mNext;
			}

			if ( c )
			{
				c->mShow = true;
			}
		}

		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}
	return result;
}

//

HXUIOBJ	XuiLayer::ListGetItemControl( HXUIOBJ obj, int item )
{
	XuiElement* el = (XuiElement *)obj;

	HXUIOBJ cobj = 0;
	if ( el->mType == XET_LIST )
	{
		XuiElement* child = el->mChild;

		int count = 0;
		while ( child  )
		{
			if ( child->mType == XET_LIST_ITEM )
			{
				if ( count == item )
				{
					cobj = (HXUIOBJ) child;
					break;
				}

				count++;
			}
			
			child = child->mNext;
		}

	}


	return cobj;
}

//

HRESULT XuiLayer::ListSetTopItem( HXUIOBJ obj, int item )
{
	HRESULT result;
	XuiList * xl = (XuiList *) obj;
	if ( xl )
	{
		xl->mFirstVisibleItem = item;
		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}
	return result;
}

//
HXUIOBJ	XuiLayer::ElementGetUserFocus( BYTE user )
{
	return (HXUIOBJ) mMouseOverElement;
}

//

BOOL XuiLayer::ElementIsShown( HXUIOBJ obj )
{
	XuiElement * xe = (XuiElement *) obj;
	if ( xe && xe->mShow )
	{
		return TRUE;
	}
	return FALSE;
}

//

HRESULT	XuiLayer::TabSceneGoto( HXUIOBJ scene, int tab, BOOL setFocus )
{
	HRESULT result;

	XuiTabScene * xs = (XuiTabScene *) scene;
	if ( xs )
	{
		xs->mCurrentTab = tab;

		for ( int i = 0; i < xs->mNumTabs; i++ )
		{
			if ( i == xs->mCurrentTab )
			{
				xs->mTabs[i]->mShow = true;
			}
			else
			{
				xs->mTabs[i]->mShow = false;
			}
		}

		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}

	return result;
}

//

int XuiLayer::TabSceneGetCurrentTab( HXUIOBJ scene, HXUIOBJ * tab )
{
	XuiTabScene * xs = (XuiTabScene *) scene;

	int result = ( xs ) ? xs->mCurrentTab : -1;

	if ( tab && xs && xs->mCurrentTab != -1 )
	{
		*tab = xs->mTabs[xs->mCurrentTab];
	}

	return result;
}

//

HRESULT XuiLayer::TabSceneGotoNext( HXUIOBJ scene )
{
	HRESULT result = E_FAIL;
	XuiTabScene * xs = (XuiTabScene *) scene;

	int curTab = xs->mCurrentTab;
	curTab++;
	if ( curTab < xs->mNumTabs )
	{
		TabSceneGoto( scene, curTab, true );
		result = S_OK;
	}
	return result;
}

//

HRESULT XuiLayer::TabSceneGotoPrev( HXUIOBJ scene )
{
	HRESULT result = E_FAIL;

	XuiTabScene * xs = (XuiTabScene *) scene;

	int curTab = xs->mCurrentTab;
	curTab--;
	if ( curTab >= 0 )
	{
		TabSceneGoto( scene, curTab, true );
		result = S_OK;
	}
	return result;
}

int	XuiLayer::TabSceneGetCount( HXUIOBJ obj )
{
	int result = 0;
	XuiTabScene * xs = (XuiTabScene *) obj;
	if ( xs )
	{
		result = xs->mNumTabs;
	}
	return result;
}


//

HRESULT XuiLayer::ElementSetUserData( HXUIOBJ obj, void * userData )
{
	HRESULT result;

	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		xe->mUserData = userData;
		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}

	return result;
}

//

HRESULT XuiLayer::ElementGetUserData( HXUIOBJ obj, void ** userData )
{
	HRESULT result;
	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		*userData = xe->mUserData;
		result = S_OK;
	}
	else
	{
		*userData = NULL;
		result = E_FAIL;
	}
	return result;
}

//

HXUIOBJ	XuiLayer::DynamicCast( HXUIOBJ obj, HXUICLASS hclass )
{
	HXUIOBJ result = NULL;

	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		IntXuiClassMap::value_type * v = (IntXuiClassMap::value_type *) hclass;
		if ( xe->mXuiClass == v->second )
		{
			result = obj;
		}
		else if ( xe->mType == XET_SCENE )
		{
			if ( v->first.compare( XUI_CLASS_SCENE ) == 0 )
			{
				result = obj;
			}
		}
	}

	return result;
}

//

HXUICLASS XuiLayer::FindClass(LPCWSTR szClassName)
{
	HXUICLASS result = NULL;

	IntXuiClassMap::iterator it = mClassMap.find( szClassName );
	if ( it != mClassMap.end() )
	{
		IntXuiClassMap::value_type & element = *it;
		result = (HXUICLASS) &element;
	}
	else
	{
		XUIClass xc;
		xc.Methods.CreateInstance = NULL;
		xc.Methods.DestroyInstance = NULL;
		xc.Methods.ObjectProc = NULL;
		xc.szBaseClassName = L"";
		xc.pPropDefs = NULL;
		xc.dwPropDefCount = 0;
		xc.szClassName = szClassName;

		RegisterClass( &xc, &result );
	}

	return result;
}

HRESULT	XuiLayer::ElementSetText( HXUIOBJ obj, const WCHAR * text )
{
	HRESULT result;
	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		xe->mText = text;

		if ( xe->mTextHideCharacter )
		{
			xe->mHiddenText.clear();
			for ( int i = 0; i < xe->mText.length(); i++ )
			{
				xe->mHiddenText.push_back( xe->mTextHideCharacter );
			}
		}
		
		if ( xe->mType == XET_TEXT )
		{
			XuiText * xt = (XuiText *) obj;
			xt->SplitTextIntoLines( *this );
		}

		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}
	return result;
}

HXUIOBJ XuiLayer::ElementGetFocus( void )
{
	HXUIOBJ result = NULL;
	if ( mMouseOverElement )
	{
		result = (HXUIOBJ) mMouseOverElement;
	}
	return result;
}

//

HRESULT XuiLayer::ElementSetFocus( HXUIOBJ obj )
{
	XUIMessage xmsg;
	
	if ( obj != mFocusObj )
	{
		if ( mFocusObj != 0 )
		{
			xmsg.dwMessage = XM_KILL_FOCUS;
			xmsg.pvData = mFocusObj;
			Message( &xmsg, (XuiElement *)mFocusObj );
		}
		mFocusObj = obj;
	
	
		if ( obj != 0 )
		{
			xmsg.dwMessage = XM_SET_FOCUS;
			xmsg.pvData = obj;
			Message( &xmsg, (XuiElement *)obj );
		}	
	}

	return S_OK;
}

//

HRESULT	XuiLayer::ElementSetUserFocus( HXUIOBJ obj, BYTE user )
{
	return ElementSetFocus( obj );
}

//

BOOL XuiLayer::ElementHasFocus( HXUIOBJ obj )
{
	BOOL result = FALSE;
	XuiElement * xe = (XuiElement*) obj;
	if ( xe && xe == mMouseOverElement )
	{
		result = TRUE;
	}
	return result;
}

//

HRESULT	XuiLayer::ControlSetEnable( HXUIOBJ obj, bool enable )
{
	HRESULT result;
	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		if ( xe->mTimeline )
		{
			XUINamedFrame * nf0 = NULL;
			XUINamedFrame * nf1 = NULL;

			if ( xe->mEnabled && !enable )
			{
			// play Disabled anim

				nf0 = xe->mTimeline->FindNamedFrame( L"NormalDisable" );
				nf1 = xe->mTimeline->FindNamedFrame( L"EndNormalDisable" );
			}
			else if ( !xe->mEnabled && enable )
			{
			// play Enable anim
				nf0 = xe->mTimeline->FindNamedFrame( L"Normal" );
				nf1 = xe->mTimeline->FindNamedFrame( L"EndNormal" );
			}

			if ( nf0 && nf1 )
			{
				XuiElementPlayTimeline( obj, nf0->m_dwFrame, nf0->m_dwFrame, nf1->m_dwFrame, false, false );
			}
		}


		xe->mEnabled = enable;
		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}
	return result;
}

HRESULT	XuiLayer::CheckboxSetCheck( HXUIOBJ obj, bool checked )
{
	HRESULT result;
	XuiCheckbox * cb = (XuiCheckbox *) obj;
	if ( cb )
	{
		cb->mChecked = checked;
		if ( cb->mTimeline )
		{
			if ( checked )
			{
				XUINamedFrame *nf0 = cb->mTimeline->FindNamedFrame( L"NormalCheck" );
				XUINamedFrame *nf1 = cb->mTimeline->FindNamedFrame( L"EndNormalCheck" );

				if ( nf0 && nf1 )
				{
					XuiElementPlayTimeline( obj, nf0->m_dwFrame, nf0->m_dwFrame, nf1->m_dwFrame, false, false );
				}
			}
			else
			{
				XUINamedFrame *nf0 = cb->mTimeline->FindNamedFrame( L"Normal" );
				XUINamedFrame *nf1 = cb->mTimeline->FindNamedFrame( L"EndNormal" );

				if ( nf0 && nf1 )
				{
					XuiElementPlayTimeline( obj, nf0->m_dwFrame, nf0->m_dwFrame, nf1->m_dwFrame, false, false );
				}
			}
		}
		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}
	return result;
}

//

bool XuiLayer::CheckboxIsChecked( HXUIOBJ obj )
{
	bool result = false;

	XuiCheckbox * cb = (XuiCheckbox *) obj;
	if ( cb )
	{
		result = cb->mChecked;
	}

	return result;
}

//

HRESULT XuiLayer::CheckboxSetOnlyFlag( HXUIOBJ obj, bool checked )
{
	HRESULT result;

	XuiCheckbox *cb = (XuiCheckbox *) obj;
	if ( cb )
	{
		cb->mCanOnlyTurnOn = checked;
		result = S_OK;
	}

	return result;
}

//

HRESULT	XuiLayer::ElementGetTimeline( HXUIOBJ obj, XUITimeline** timeline )
{
	HRESULT result;
	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		*timeline = xe->mTimeline;
		result = S_OK;
	}
	else
	{
		*timeline = NULL;
		result = E_FAIL;
	}
	return result;
}

//

HRESULT XuiLayer::ElementPlayTimeline( HXUIOBJ obj, int start, int initial, int end, bool loop, bool notify )
{
	HRESULT result;
	XuiElement * xe = (XuiElement *) obj;
	if ( xe && xe->mTimeline )
	{
	// go to "initial" frame
		//xe->mTimeline->m_nAnimLength = end - start + 1;
		xe->mTimeline->m_nInitialFrameOffset	= initial;

		xe->mTimeline->m_fCurrTime				= initial * m_timePerFrame;

		xe->mTimeline->m_state.m_bLoop			= loop;
		xe->mTimeline->m_state.m_nNotifyStart	= 0;
		xe->mTimeline->m_state.m_nNotifyEnd		= 0;
		xe->mTimeline->m_state.m_nRangeStart	= start;
		xe->mTimeline->m_state.m_nRangeEnd		= end;

		AddTimeline( xe->mTimeline );

		TimelineGotoFrame( xe->mTimeline, initial );

		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}

	return result;
}

//

HRESULT	XuiLayer::FigureSetFill(HXUIOBJ hObj, XUI_FILL_TYPE nFillType, DWORD dwFillColor, XUIGradientStop *pStops, int nNumStops, float fGradientAngle, const D3DXVECTOR2 *pvScale, const D3DXVECTOR2 *pvTrans)
{
	HRESULT result;

	XuiFigure * xf = (XuiFigure *) hObj;
	if ( xf )
	{
		xf->mProperties->mFillColor = dwFillColor;
		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}

	return result;
}

HRESULT	XuiLayer::ObjectGetPropertyId( HXUIOBJ obj, LPCWSTR propertyName, DWORD * propertyId )
{
	HRESULT result;
	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{

		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}
	return result;
}

//

HRESULT	XuiLayer::ObjectGetProperty( HXUIOBJ obj, DWORD propertyId, int, XUIElementPropVal * val )
{
	HRESULT result;
	XuiElement * xe = (XuiElement *) obj;
	if ( xe )
	{
		result = S_OK;
	}
	else
	{
		result = E_FAIL;
	}

	return result;
}

HRESULT APIENTRY XUIElementPropVal_GetStringLen(XUIElementPropVal* pThis, size_t *pdwLen)
{
	return E_FAIL;
}

HXUIOBJ	XuiLayer::ElementTreeGetFocus( HXUIOBJ obj )
{
	HXUIOBJ result = NULL;

	if ( mMouseOverElement )
	{
		XuiElement * xe = (XuiElement*) obj;

		XuiElement * e = mMouseOverElement;
		while ( e )
		{
			if ( e == xe )
			{
				result = e;
				break;
			}
			e = e->mParent;
		}
	}

	return result;
}

//

void XuiLayer::AnimRun( float dtMSecs )
{
	float step = 1000.0f / 60.0f;

	//XXX JL
	// the idea here is to chop up the iteration through the mActiveTimelines list
	// into multiples of 1/60th of a second.

	// this isn't quite correct as I'm not actually keeping the remainder
	// and adding it in the next time through AnimRun, I'm simply adding
	// the remainder to the animation at the end, but ...

	// note that the whereEver the following code block used dtMSecs, this was
	// replaced with dt
	float g = dtMSecs;
	while ( g > 0.0f )
	{
		float dt = 0.0f;

		if ( g >= step )
		{
			dt = step;
			g -= step;
		}
		else
		{
			dt = g;
			g = 0.0f;
		}

		std::list<XUITimeline*>::iterator it = mActiveTimelines.begin();
		for ( ; it != mActiveTimelines.end(); ++it )
		{
			XUITimeline * tl = *it;
			if ( tl->m_state.m_nState != 0 )
			{
				tl->m_fCurrTime += dt;
				int frame = tl->m_fCurrTime * m_framesPerMSec;

				if ( frame > tl->m_state.m_nRangeEnd )
				{
					if ( tl->m_state.m_bLoop )
					{
						//__asm int 3;
					}
					else
					{
					// stop
						frame = tl->m_state.m_nRangeEnd;
						tl->m_fCurrTime = frame * m_timePerFrame;
						//tl->m_state.m_nState = 0;
					}
				}
				// now apply frame

				TimelineGotoFrame( tl, frame );			
			}
		}
	}
}

//

void XuiLayer::AddTimeline( XUITimeline * tl )
{
	if ( !LoadingVisuals )
	{
		if ( std::find( mActiveTimelines.begin(), mActiveTimelines.end(), tl ) == mActiveTimelines.end() )
		{
			mActiveTimelines.push_back( tl );
		}
	}
}

//

void XuiLayer::RemoveTimeline( XUITimeline * tl )
{
	mActiveTimelines.remove( tl );
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////

Font*	XuiLayer::GetFont( XuiElement *el )
{
	if ( el->mFontID > 0 )
	{
		return mFontMap[ el->mFontID ];
	}

	return mFont;
}

//

void XuiLayer::CreateCanvas( HXUIOBJ * canvas )
{
	mCanvas = new XuiElement;
	mCanvas->mType = XET_CANVAS;
	*canvas = mCanvas;
}

/////////////////////////////////////////////////////////////////////////////////////////////////////////

HRESULT	XuiInit( XUIInitParams* params )
{
	gXuiLayer = new XuiLayer;

	CommonList::Register();

	return S_OK;
}

//

void XuiRenderDestroyDC( HXUIDC idc )
{
}

HRESULT	XuiRenderCreateDC( HXUIDC* idc )
{
	return S_OK;
}

HRESULT XuiRenderBegin( HXUIDC hdc, D3DCOLOR color )
{
	return S_OK;
}

void XuiRenderEnd( HXUIDC hdc )
{
}
void XuiRenderPresent( HXUIDC hdc, void* a, void* b, void* c )
{
	gXuiLayer->Draw();
}
void XuiRenderGetViewTransform( HXUIDC hdc, D3DXMATRIX* matOrigView )
{
}
void XuiRenderSetViewTransform( HXUIDC hdc, D3DXMATRIX* matView )
{
}

HRESULT XuiRenderRestoreState( HXUIDC hdc )
{
	return S_OK;
}

//

HRESULT	XuiRegisterClass( XUIClass* xuiClass, HXUICLASS* hxuiClass )
{
	return gXuiLayer->RegisterClass( xuiClass, hxuiClass );
}

HRESULT XuiUnregisterClass( LPCWSTR className )
{
	return E_FAIL;
}

HXUICLASS XuiGetObjectClass( HXUIOBJ hObj )
{
	return gXuiLayer->GetObjectClass( hObj );
}

//

void XuiCreateObject( LPCWSTR objectType, HXUIOBJ * object )
{
	if ( wcscmp( objectType, XUI_CLASS_CANVAS ) == 0 )
	{
		gXuiLayer->CreateCanvas( object );
	}
}

   
void XuiRenderGetBackBufferSize( HXUIDC, unsigned int * w, unsigned int * h )
{
// HACK ALERT
	*w = ATG::g_BackBufferWidth;
	*h = ATG::g_BackBufferHeight;
}
 
HRESULT XuiElementSetOpacity( HXUIOBJ obj, float opacity )
{
	return gXuiLayer->ElementSetOpacity( obj, opacity );
}

HRESULT XuiElementSetBounds( HXUIDC dc, float w, float h )
{
	return S_OK;
}

HRESULT XuiElementGetFirstChild( HXUIOBJ parent, HXUIOBJ* child )
{
	return gXuiLayer->ElementGetFirstChild( parent, child );
}

//

HRESULT XuiElementGetId( HXUIOBJ obj, LPCWSTR* name )
{
	return gXuiLayer->ElementGetId( obj, name );
}

//

HRESULT XuiElementGetNext( HXUIOBJ obj, HXUIOBJ* next )
{
	return gXuiLayer->ElementGetNext( obj, next );
}


HRESULT	XuiElementGetPosition( HXUIOBJ obj, D3DXVECTOR3 * pos )
{
	return gXuiLayer->ElementGetPosition( obj, pos );
}

void XuiElementSetPosition( HXUIOBJ obj, D3DXVECTOR3 * pos )
{
	gXuiLayer->ElementSetPosition( obj, pos );
}

void XuiElementSetRotation( HXUIOBJ obj, D3DXQUATERNION * rot )
{
	gXuiLayer->ElementSetRotation( obj, rot );
}

HRESULT XuiElementSyncVisual( HXUIOBJ obj )
{
	return gXuiLayer->ElementSyncVisual( obj );
}

HRESULT	XuiFigureSetFill(HXUIOBJ hObj, XUI_FILL_TYPE nFillType, DWORD dwFillColor, XUIGradientStop *pStops, int nNumStops, float fGradientAngle, const D3DXVECTOR2 *pvScale, const D3DXVECTOR2 *pvTrans)
{
	return gXuiLayer->FigureSetFill( hObj, nFillType, dwFillColor, pStops, nNumStops, fGradientAngle, pvScale, pvTrans );
}

void XuiMouseEvent( UINT msg, int x, int y )
{
	if ( gXuiLayer )
	{
		gXuiLayer->MouseEvent( msg, x, y );
	}
}

void XuiCharEvent( WCHAR character )
{
	if ( gXuiLayer )
	{
		gXuiLayer->CharEvent( character );
	}
}

void XuiKeyUpEvent( WORD keycode )
{
	if ( gXuiLayer )
	{
		gXuiLayer->KeyUpEvent( keycode );
	}
}

HXUIOBJ	XuiSceneGetBackScene( HXUIOBJ obj )
{
	return gXuiLayer->SceneGetBackScene( obj );
}

HRESULT XuiSceneNavigateBack( HXUIOBJ cur, HXUIOBJ back, BYTE user )
{
	return gXuiLayer->SceneNavigateBack( cur, back, user );
}

//XXX
HRESULT XuiSceneResetCurrent()
{
	return gXuiLayer->SceneResetCurrent();
}


#undef XuiSceneNavigateFirst
HRESULT APIENTRY XuiSceneNavigateFirst( HXUIOBJ obj1, HXUIOBJ obj2, BYTE user )
{
	return gXuiLayer->SceneNavigateFirst( obj1, obj2, user );
}

HRESULT	XuiSceneNavigateForward( HXUIOBJ obj, bool stayVisible, HXUIOBJ fwd, BYTE user )
{
	return gXuiLayer->SceneNavigateForward( obj, stayVisible, fwd, user );
}

HRESULT	XuiSceneNavigateBackToFirst( HXUIOBJ obj, BYTE user )
{
	return gXuiLayer->SceneNavigateBackToFirst( obj, user );
}

//

HRESULT XuiListInsertItems( HXUIOBJ obj, int pos, int nitems )
{
	return gXuiLayer->ListInsertItems( obj, pos, nitems );
}

//

void XuiListDeleteItems( HXUIOBJ obj, int pos, int nitems )
{
	gXuiLayer->ListDeleteItems( obj, pos, nitems );
}

//

int	XuiListGetCurSel( HXUIOBJ obj, void *a )
{
	return gXuiLayer->ListGetCurSel( obj, a );
}

void XuiListSetCurSel( HXUIOBJ obj, int sel )
{
	gXuiLayer->ListSetCurSel( obj, sel );
}

void XuiListSetText( HXUIOBJ obj, int item, const WCHAR * text )
{
	gXuiLayer->ListSetText( obj, item, text );
}

LPCWSTR	XuiListGetText( HXUIOBJ list, int item )
{
	return gXuiLayer->ListGetText( list, item );
}

int	XuiListGetItemCount( HXUIOBJ obj )
{
	return gXuiLayer->ListGetItemCount( obj );
}

HXUIOBJ XuiListGetItemControl( HXUIOBJ obj, int item )
{
	return gXuiLayer->ListGetItemControl( obj, item );
}

void XuiListSetImagePath( HXUIOBJ list, int item, const WCHAR * path )
{
	gXuiLayer->ListSetImagePath( list, item, path );
}

//

HRESULT XuiListSetCurSelVisible( HXUIOBJ obj, int item )
{
	return gXuiLayer->ListSetCurSelVisible( obj, item );
}

//

HRESULT XuiElementSetShow( HXUIOBJ obj, bool visible )
{
	return gXuiLayer->ElementSetShow( obj, visible );
}

//

HRESULT XuiTextElementSetText( HXUIOBJ obj, const WCHAR * text )
{
	return gXuiLayer->TextElementSetText( obj, text );
}

//

LPCWSTR XuiTextElementGetText( HXUIOBJ obj )
{
	return gXuiLayer->TextElementGetText( obj );
}

//

void XuiElementSetOpacity( XuiStateObject& object, float opacity )
{
	gXuiLayer->ElementSetOpacity( object, opacity );
}

//

void XuiImageElementSetImagePath( HXUIOBJ obj, const WCHAR * path )
{
	gXuiLayer->ImageElementSetImagePath( obj, path );
}

HRESULT XuiElementGetBounds( HXUIOBJ obj, float * width, float * height )
{
	return gXuiLayer->ElementGetBounds( obj, width, height );
}

HRESULT	XuiElementGetPivot( HXUIOBJ obj, D3DXVECTOR3 * pos )
{
	return gXuiLayer->ElementGetPivot( obj, pos );
}

//

HRESULT	XuiElementSetBounds( HXUIOBJ obj, float width, float height )
{
	return gXuiLayer->ElementSetBounds( obj, width, height );
}

//

bool XuiHandleIsValid( HXUIOBJ obj )
{
	return gXuiLayer->HandleIsValid( obj );
}

HRESULT	XuiSliderGetValue( HXUIOBJ obj, int* value )
{
	return gXuiLayer->SliderGetValue( obj, value );
}

HRESULT XuiSliderSetValue( HXUIOBJ obj, int val )
{
	return gXuiLayer->SliderSetValue( obj, val );
}

//
void XuiSliderSetRange( HXUIOBJ obj, int minRange, int maxRange )
{
	gXuiLayer->SliderSetRange( obj, minRange, maxRange );
}

//
HRESULT XuiSliderGetRange( HXUIOBJ obj, int * minRange, int * maxRange )
{
	return gXuiLayer->SliderGetRange( obj, minRange, maxRange );
}

HRESULT	XuiElementGetParent( const HXUIOBJ obj, HXUIOBJ* parent )
{
	return gXuiLayer->ElementGetParent( obj, parent );
}

//

void XuiLoadStringTableFromFile( LPCWSTR filename, HXUISTRINGTABLE * table )
{
	*table = (HXUISTRINGTABLE) 0x1;
}

//

HRESULT	XuiLoadVisualFromBinary( LPCWSTR fileName, void * data )
{
	char name[256];
	wcstombs( name, fileName, 15 ); 
	return gXuiLayer->CreateSkinFromFile( name );
}

//

HXUICLASS APIENTRY XuiFindClass(LPCWSTR szClassName)
{
	return gXuiLayer->FindClass( szClassName );
}

//

HXUIOBJ APIENTRY XuiDynamicCast(HXUIOBJ hObj, HXUICLASS hClass)
{
	return gXuiLayer->DynamicCast( hObj, hClass );
}

//

HXUIOBJ	XuiElementGetUserFocus( BYTE user )
{
	return gXuiLayer->ElementGetUserFocus( user );
}

//

HRESULT	XuiElementSetFocus( HXUIOBJ obj )
{
	return gXuiLayer->ElementSetFocus( obj );
}

//

BYTE XuiElementGetFocusUser( HXUIOBJ )
{
	return 0;
}

BOOL XuiElementHasFocus( HXUIOBJ obj )
{
	return gXuiLayer->ElementHasFocus( obj );
}

//

int XuiTabSceneGetCurrentTab( HXUIOBJ scene, HXUIOBJ * tab )
{
	return gXuiLayer->TabSceneGetCurrentTab( scene, tab );
}

//

HRESULT	XuiTabSceneGoto( HXUIOBJ scene, int tab, BOOL setFocus )
{
	return gXuiLayer->TabSceneGoto( scene, tab, setFocus );
}

//

HRESULT XuiTabSceneGotoPrev( HXUIOBJ obj )
{
	return gXuiLayer->TabSceneGotoPrev( obj );
}

//

HRESULT XuiTabSceneGotoNext( HXUIOBJ obj )
{
	return gXuiLayer->TabSceneGotoNext( obj );	
}

//

HRESULT XuiTabSceneEnableTabbing( HXUIOBJ obj, BOOL enable )
{
	return S_OK;
}

int XuiTabSceneGetCount( HXUIOBJ obj )
{
	return gXuiLayer->TabSceneGetCount( obj );
}

//

BOOL XuiElementIsShown( HXUIOBJ obj )
{
	return gXuiLayer->ElementIsShown( obj );
}

//

HRESULT	XuiElementSetUserData( HXUIOBJ obj, void* userData )
{
	return gXuiLayer->ElementSetUserData( obj, userData );
}

//

HRESULT XuiElementGetUserData( HXUIOBJ obj, void** userData )
{
	return gXuiLayer->ElementGetUserData( obj, userData );
}

//

HXUIOBJ XuiElementTreeGetFocus( HXUIOBJ obj )
{
	return gXuiLayer->ElementTreeGetFocus( obj );
}

HXUIOBJ XuiElementGetFocus( void )
{
	return gXuiLayer->ElementGetFocus();
}

HRESULT XuiTextElementMeasureText( HXUIOBJ obj, const WCHAR * text, XUIRect * rect )
{
	return gXuiLayer->TextElementMeasureText( obj, text, rect );
}

HRESULT XuiControlSetEnable( HXUIOBJ obj, bool enable )
{
	return  gXuiLayer->ControlSetEnable( obj, enable );
}

HRESULT XuiControlSetText( HXUIOBJ obj, const WCHAR * text )
{
	return gXuiLayer->ElementSetText( obj, text );
}

bool XuiClassDerivesFrom( HXUICLASS c1, HXUICLASS c2 )
{
	return true;
}

HRESULT XuiRadioGroupSetChecked( HXUIOBJ obj, HXUIOBJ o2 )
{
#ifdef _DEBUG
	__asm int 3;
#endif
	return S_OK;
}

HRESULT XuiCheckboxSetCheck( HXUIOBJ obj, bool checked )
{
	return gXuiLayer->CheckboxSetCheck( obj, checked );
}

bool XuiCheckboxIsChecked( HXUIOBJ obj )
{
	return gXuiLayer->CheckboxIsChecked( obj );
}

HRESULT XuiCheckboxSetOnlyFlag( HXUIOBJ obj, bool canOnlyTurnOn )
{
	return gXuiLayer->CheckboxSetOnlyFlag( obj, canOnlyTurnOn );
}

int	XuiListGetTopItem( HXUIOBJ obj )
{
	return gXuiLayer->ListGetTopItem( obj );
}

HRESULT	XuiListSetTopItem( HXUIOBJ obj, int item )
{
	return gXuiLayer->ListSetTopItem( obj, item );
}

int	XuiListGetVisibleItemCount( HXUIOBJ obj )
{
	return gXuiLayer->ListGetVisibleItemCount( obj );
}


HRESULT XuiSoundXACTRegister( void )
{
	return S_OK;
}

HRESULT	XuiElementSetUserFocus( HXUIOBJ obj, BYTE user )
{
	return gXuiLayer->ElementSetUserFocus( obj, user );
}

//

HRESULT	XuiElementGetTimeline( HXUIOBJ obj, XUITimeline** timeline )
{
	return gXuiLayer->ElementGetTimeline( obj, timeline );
}

//

HRESULT XuiElementPlayTimeline( HXUIOBJ obj, int start, int initial, int end, bool loop, bool notify )
{
	return gXuiLayer->ElementPlayTimeline( obj, start, initial, end, loop, notify );
}

//

XUINamedFrame * APIENTRY XUITimeline_FindNamedFrame( XUITimeline * pThis, LPCWSTR szName )
{
	XUINamedFrame * result = NULL;

	for ( int i = 0; i < pThis->m_nNumNamedFrames; i++ )
	{
		if ( wcscmp( pThis->m_pNamedFrames[i].m_szName, szName ) == 0 )
		{
			result = pThis->m_pNamedFrames + i;
			break;
		}
	}

	return result;
}

//

int APIENTRY XUITimeline_IsStopped( XUITimeline * pThis )
{
	return pThis->m_state.m_nState == 0;
}

//

void APIENTRY XUITimeline_Stop( XUITimeline * pThis )
{
	pThis->m_state.m_nState = 0;
}

//

void InterpolatePropVal( XUIElementPropVal & result, XUIElementPropVal & pv0, XUIElementPropVal & pv1, float s )
{
	switch ( pv0.type )
	{
	case XUI_EPT_BOOL:
		result.bVal = pv0.bVal;
		break;
	case XUI_EPT_INTEGER:
		result.nVal = pv0.nVal + ( pv1.nVal - pv0.nVal ) * s;
		break;
	case XUI_EPT_COLOR:
		{
			struct rgba
			{
				unsigned char r, g, b, a;
			};

			rgba * c0 = (rgba*) &(pv0.uVal);
			rgba * c1 = (rgba*) &(pv1.uVal);
			rgba * r = (rgba*) &(result.uVal);

			r->r = c0->r + ( c1->r - c0->r ) * s;
			r->g = c0->g + ( c1->g - c0->g ) * s;
			r->b = c0->b + ( c1->b - c0->b ) * s;
			r->a = c0->a + ( c1->a - c0->a ) * s;
		}
		break;
	case XUI_EPT_UNSIGNED:
		result.uVal = pv0.uVal + ( pv1.uVal - pv0.uVal ) * s;
		break;
	case XUI_EPT_FLOAT:
		result.fVal = pv0.fVal + ( pv1.fVal - pv0.fVal ) * s;
		break;
	case XUI_EPT_STRING:
		result.szVal = pv1.szVal;
		break;
	case XUI_EPT_VECTOR:
		{
			D3DVECTOR dv;
			dv.x = pv1.vecVal.x - pv0.vecVal.x;
			dv.y = pv1.vecVal.y - pv0.vecVal.y;
			dv.z = pv1.vecVal.z - pv0.vecVal.z;
			result.vecVal.x = pv0.vecVal.x + s * dv.x;
			result.vecVal.y = pv0.vecVal.y + s * dv.y;
			result.vecVal.z = pv0.vecVal.z + s * dv.z;
		}
		break;
	case XUI_EPT_QUATERNION:
		{
			D3DXQUATERNION q0( pv0.quatVal.x, pv0.quatVal.y, pv0.quatVal.z, pv0.quatVal.w );
			D3DXQUATERNION q1( pv1.quatVal.x, pv1.quatVal.y, pv1.quatVal.z, pv1.quatVal.w );
			D3DXQUATERNION r;
			D3DXQuaternionSlerp( &r, &q0, &q1, s );
			result.quatVal.x = r.x;
			result.quatVal.y = r.y;
			result.quatVal.z = r.z;
			result.quatVal.w = r.w;
		}
		break;
	default:
#ifdef _DEBUG
		__asm int 3;
#endif
		break;
	}
}

//

void XuiLayer::TimelineGotoFrame( XUITimeline * pThis, int nFrame )
{
	if ( pThis->m_nLastFrame == nFrame )
	{
		return;
	}

	pThis->m_nLastFrame = nFrame;

// see if there's a named frame here
	XUINamedFrame * nf = pThis->m_pNamedFrames;
	bool nfFound = false;
	int i;
	for ( i = 0; i < pThis->m_nNumNamedFrames; i++, nf++ )
	{
		if ( nf->m_dwFrame == nFrame )
		{
			nfFound = true;
		// execute named frame
			switch ( nf->m_nCommand )
			{
			case XUI_COMMAND_PLAY:
				pThis->m_state.m_nState = 1;
				break;
			case XUI_COMMAND_STOP:
				pThis->m_state.m_nState = 0;
				break;
			case XUI_COMMAND_GOTO:
				//pThis->m_state.m_nState = 0;
				nFrame = pThis->m_pNamedFrames[nf->m_nTargetFrame].m_dwFrame;
				pThis->m_fCurrTime = nFrame * m_timePerFrame;
				break;
			case XUI_COMMAND_GOTOANDPLAY:
				pThis->m_state.m_nState = 1;
				nFrame = pThis->m_pNamedFrames[nf->m_nTargetFrame].m_dwFrame;
				pThis->m_fCurrTime = nFrame * m_timePerFrame;
				break;
			case XUI_COMMAND_GOTOANDSTOP:
				pThis->m_state.m_nState = 0;
				nFrame = pThis->m_pNamedFrames[nf->m_nTargetFrame].m_dwFrame;
				pThis->m_fCurrTime = nFrame * m_timePerFrame;
				break;
			}
			break;
		}
	}

	if ( nfFound )
	{
		pThis->m_nCurrNamedFrame = i;
	}

	XUISubtimeline * sub = pThis->m_pTimelines;
	for ( int i = 0; i < pThis->m_nNumTimelines; i++, sub++ )
	{
		if ( sub->m_hObj )
		{
			XUIKeyFrame* kf0 = NULL;
			XUIKeyFrame* kf1 = NULL;

			if ( sub->m_pKeyFrames[0].m_dwFrame == nFrame )
			{
				kf0 = kf1 = sub->m_pKeyFrames;
			}
			else
			{
				int nkf = sub->m_nNumKeyFrames;
				XUIKeyFrame* kf		= sub->m_pKeyFrames+1;
				XUIKeyFrame* kfPrev = sub->m_pKeyFrames;

				for ( int k = 1; k < nkf; k++, kfPrev = kf, kf++ )
				{
					if ( kf->m_dwFrame == nFrame )
					{
					// exact match
						kf0 = kf1 = kf;
						break;
					}
					else if ( kfPrev->m_dwFrame < nFrame && kf->m_dwFrame > nFrame )
					{
						kf0 = kfPrev;
						kf1 = kf;
						break;
					}
				}
			}

			if ( !kf0 )
			{
				if ( kf1 )
				{
					kf0 = kf1;
				}
				else
				{
				// no keyframes - use last keyframe in timeline
					kf0 = sub->m_pKeyFrames + sub->m_nNumKeyFrames - 1;
					kf1 = kf0;
				}
			}
			else if ( !kf1 )
			{
				kf1 = kf0;
			}

			if ( kf0 && kf1 )
			{
			// apply properties
				XUISubtimelineProp * prop	= sub->m_pProps;
				XUIElementPropVal * propVal0 = kf0->m_pPropVals;
				XUIElementPropVal * propVal1 = kf1->m_pPropVals;

				float s;

				if( kf0 == kf1 )
				{
					s = 0.0f;
				}
				else
				{
					float dkframe	= kf1->m_dwFrame - kf0->m_dwFrame;
					float dframe	= nFrame - kf0->m_dwFrame;

					s = dframe / dkframe;
				}

				XUIElementPropVal val;

				for ( int p = 0; p < sub->m_nNumProps; p++, prop++, propVal0++, propVal1++ )
				{
					InterpolatePropVal( val, *propVal0, *propVal1, s );

					const XUIElementPropDef * propDef = prop->m_pPropDef;

				// set propVal
					if ( propDef->propPtr )
					{
						switch ( propDef->Type )
						{
						case XUI_EPT_BOOL:
							{
								bool * v = (bool *) propDef->propPtr;
								*v = ( val.bVal != 0 );
							}
							break;
						case XUI_EPT_INTEGER:
							{
								int * v = (int *) propDef->propPtr;
								*v = val.nVal;
							}
							break;
						case XUI_EPT_COLOR:
						case XUI_EPT_UNSIGNED:
							{
								unsigned int * v = (unsigned int *) propDef->propPtr;
								*v = val.uVal;
							}
							break;
						case XUI_EPT_FLOAT:
							{
								float * v = (float *) propDef->propPtr;
								*v = val.fVal;
							}
							break;
						case XUI_EPT_STRING:
							{
								std::wstring * v = (std::wstring *) propDef->propPtr;
								*v = val.szVal;
							}
							break;
						case XUI_EPT_VECTOR:
							{
								D3DVECTOR * v = (D3DVECTOR *) propDef->propPtr;
								*v = val.vecVal;
							}
							break;
						case XUI_EPT_QUATERNION:
							{
								XUIQuaternion * v = (XUIQuaternion *) propDef->propPtr;
								*v = val.quatVal;
							}
							break;
						}

					// some properties require us to take action...
						if ( wcscmp( propDef->szPropName, L"ImagePath" ) == 0 )
						{
							XuiLayer::XuiElement * el = (XuiLayer::XuiElement *) sub->m_hObj;
							if ( el->mTexture )
							{
								el->mTexture->Release();
							}

							el->mTexture = gXuiLayer->GetTexture( el->mProperties->mImagePath );
							if( el->mTexture )
							{
								el->mTexture->AddRef();
							}
						}
						else if ( wcscmp(  propDef->szPropName, L"Font" ) == 0 )
						{
						}

					}
				}
			}
		}
	}
}


//
void APIENTRY XUITimeline_GotoFrame( XUITimeline * pThis, int nFrame )
{
	pThis->m_fCurrTime = nFrame * XuiLayer::m_timePerFrame;

	gXuiLayer->TimelineGotoFrame( pThis, nFrame );
}

//

void APIENTRY XUITimeline_Construct(XUITimeline* pThis)
{
	memset( pThis, 0, sizeof( *pThis ) );
}

//

void APIENTRY XUITimeline_Destruct(XUITimeline* pThis)
{
	delete [] pThis->m_pNamedFrames;
	delete [] pThis->m_pTimelines;

	gXuiLayer->RemoveTimeline( pThis );
}

//

void APIENTRY XUITimelineCtl_Construct(XUITimelineCtl* pThis)
{
	memset( pThis, 0, sizeof( *pThis ) );
}

void APIENTRY XUISubtimeline_Construct( XUISubtimeline * pThis )
{
	memset( pThis, 0, sizeof( *pThis ) );
}

void APIENTRY XUISubtimeline_Destruct( XUISubtimeline * pThis )
{
	delete [] pThis->m_pKeyFrames;
	delete [] pThis->m_pProps;
}

void APIENTRY XUIKeyFrame_Construct( XUIKeyFrame * pThis )
{
	memset( pThis, 0, sizeof( *pThis ) );
}

void APIENTRY XUIKeyFrame_Destruct( XUIKeyFrame * pThis )
{
	delete [] pThis->m_pPropVals;
}

void APIENTRY XUIElementPropVal_Construct( XUIElementPropVal * pThis )
{
	memset( pThis, 0, sizeof( *pThis ) );
}

void APIENTRY XUIElementPropVal_Destruct( XUIElementPropVal * pThis )
{
}

//

HRESULT XuiSendMessage( HXUIOBJ obj, XUIMessage * msg )
{
	return gXuiLayer->SendMessage(  obj, msg );
}

//

HRESULT XuiElementSetPosition( HXUIOBJ obj, const D3DXVECTOR3* pos )
{
	return gXuiLayer->ElementSetPosition( obj, pos );
}

bool XuiElementInputEnabled( HXUIOBJ obj )
{
	return false;
}

HRESULT XuiElementEnableInput( HXUIOBJ obj, bool enable )
{
	return E_FAIL;
}

HRESULT XuiGetBaseObject( HXUIOBJ obj, HXUIOBJ * baseObj )
{
	*baseObj = obj;
	return S_OK;
}

HRESULT XuiElementSetRotation( HXUIOBJ obj, const D3DXQUATERNION* rot )
{
	return gXuiLayer->ElementSetRotation( obj, rot );
}

HRESULT XuiElementGetScale( HXUIOBJ obj, D3DXVECTOR3* scale )
{
	return gXuiLayer->ElementGetScale( obj, scale );
}

//

HRESULT	XuiElementGetFullXForm( HXUIOBJ hObj, D3DXMATRIX* xui_xform )
{
	return gXuiLayer->ElementGetFullXForm( hObj, xui_xform );
}

//

HRESULT	XuiObjectGetPropertyId( HXUIOBJ obj, LPCWSTR propertyName, DWORD * propertyId )
{
	return gXuiLayer->ObjectGetPropertyId( obj, propertyName, propertyId );
}

//

HRESULT	XuiObjectGetProperty( HXUIOBJ obj, DWORD propertyId, int, XUIElementPropVal * val )
{
	return gXuiLayer->ObjectGetProperty( obj, propertyId, 0, val );
}

//

void XuiAnimRun( float dtMSecs )
{
	gXuiLayer->AnimRun( dtMSecs );
}

//

CommonList::CommonList(void) : CXuiListImpl(), mDisplayedItemCount(0)
{
	return;
}

CommonList::~CommonList( void)
{
	return;
}


HRESULT CommonList::OnInit( XUIMessageInit *pInitData, BOOL &bHandled )
{
	HRESULT hr = S_OK;
/*	
	mDisplayedItemCount= GetDesiredItemCount();
	hr= InsertItems(0, mDisplayedItemCount);
	ASSERT(SUCCEEDED(hr));
*/	
	Xui.UpdateSource.Request(UpdateFunctor());
	
	return hr;
}

HRESULT CommonList::OnDestroy(
	void)
{
	Xui.UpdateSource.Cancel(UpdateFunctor());
	
	return S_OK;
}

HRESULT CommonList::OnNotifyPressEx( HXUIOBJ hObj, XUINotifyPress *msg, BOOL &bHandled )
{
// deal with selection. send XN_SELCHANGED as appropriate
	XuiLayer::XuiCommonList * xl = (XuiLayer::XuiCommonList*) hObj;
	XuiLayer::XuiElement * c = xl->mChild;

	int mx = gXuiLayer->GetMouseX();
	int my = gXuiLayer->GetMouseY();

	int ci = 0;
	while ( c )
	{
		if ( c->mType == XuiLayer::XET_LIST_ITEM )
		{
			Vector4 itemTrans = c->mTransform.GetTranslation();
			float x = mx - itemTrans.x;
			float y = my - itemTrans.y;
			if ( c->IsPointInside( x, y ) )
			{
				gXuiLayer->ListSetCurSel( hObj, ci );
				break;
			}

			ci++;
		}
		c = c->mNext;
	}


	//XUINotifySelChanged * notify = (XUINotifySelChanged *) msg->pvData;
	//gXuiLayer->ListSetCurSel( hObj, notify->iItem );

	return S_OK;
}

HRESULT CommonList::OnGetSourceDataImage( XUIMessageGetSourceImage *pGetSourceImageData, BOOL &bHandled )
{    
	pGetSourceImageData->szPath = mItems[pGetSourceImageData->iItem].mImagePath.c_str();
	bHandled = TRUE;
    return S_OK;
}

HRESULT CommonList::OnGetSourceDataText( XUIMessageGetSourceText *pGetSourceTextData, BOOL &bHandled )
{  
	pGetSourceTextData->szText = mItems[pGetSourceTextData->iItem].mText.c_str();
	bHandled = TRUE;
    return S_OK;
}

HRESULT CommonList::OnGetItemCountAll( XUIMessageGetItemCount *pGetItemCountData, BOOL &bHandled )
{
	pGetItemCountData->cItems = mDisplayedItemCount;
	bHandled = TRUE;
    
    return S_OK;
}

HRESULT CommonList::OnSelectChanged( HXUIOBJ hObj, XUINotifySelChanged* pData, BOOL &bHandled )
{
	long currentSelectedItem= GetCurSel();
	
	if (pData->iItem!=currentSelectedItem)
	{
		HRESULT hr= SetCurSel(pData->iItem);
		
		if (!SUCCEEDED(hr))
		{
			ERROR("failed to update list to desired item #%ld", pData->iItem);
		}
	}
	
	return S_OK;
}

//

HRESULT CommonList::OnInsertItems( XUIMessageInsDelItems* pMsg, BOOL &bHandled )
{
	std::vector< ListItemInfo >::iterator it = mItems.begin();
	for ( int i = 0; i < pMsg->iAtItem; i++, ++it )
	{
	}

	mItems.insert( it, pMsg->cItems, std::vector< ListItemInfo >::value_type() );

	mDisplayedItemCount = mItems.size();

	bHandled = TRUE;

	if ( mCurSel < 0 )
	{
		SetCurSel( 0 );
	}

	CXuiListImpl::InsertItems( pMsg->iAtItem, pMsg->cItems );

	return S_OK;
}

//

HRESULT CommonList::OnDeleteItems( XUIMessageInsDelItems* pMsg, BOOL &bHandled )
{
	CXuiListImpl::DeleteItems( pMsg->iAtItem, pMsg->cItems );

	std::vector< ListItemInfo >::iterator sIt = mItems.begin();
	for ( int i = 0; i < pMsg->iAtItem; i++, ++sIt )
	{
	}

	std::vector< ListItemInfo >::iterator eIt = sIt;
	for ( int i = 0; i < pMsg->cItems; i++, ++eIt )
	{
	}

	mItems.erase( sIt, eIt );

	mDisplayedItemCount = mItems.size();

	bHandled = TRUE;

	return S_OK;
}

//

HRESULT CommonList::OnSetSourceText( XUIMessageSetSourceText* pMsg, BOOL & bHandled )
{
	mItems[pMsg->iItem].mText = pMsg->szText;

	bHandled = TRUE;

	return S_OK;
}

//

HRESULT CommonList::OnSetSourceImage( XUIMessageSetSourceImage* pMsg, BOOL & bHandled )
{
	mItems[pMsg->iItem].mImagePath = pMsg->szPath;

	bHandled = TRUE;

	return S_OK;
}

//

void CommonList::OnUpdate( void )
{
	int dummy = 1;
/*
	const long desiredItemCount= GetDesiredItemCount();
	const long actualItemCount= mDisplayedItemCount;
	
	if (actualItemCount!=desiredItemCount)
	{		
		HRESULT hr;

		// must update cached item count so that OnGetItemCountAll() returns the desired item count
		mDisplayedItemCount= desiredItemCount;
		
		if (actualItemCount<desiredItemCount)
		{
			// need to add some items
			hr= InsertItems(actualItemCount, (desiredItemCount-actualItemCount));
			ASSERT(SUCCEEDED(hr));
		}
		else if (actualItemCount>desiredItemCount)
		{
			// need to remove some items
			hr= DeleteItems(desiredItemCount, (actualItemCount-desiredItemCount));
			ASSERT(SUCCEEDED(hr));
		}
		
		hr= SetCurSel(selectedItem);
		ASSERT(SUCCEEDED(hr));
	}	
*/
}

long CommonList::GetDesiredItemCount( void )
{
	return 0;
}

//

HRESULT CommonList::OnRender(XUIMessageRender* pData, BOOL & bHandled)
{
	XuiLayer::XuiElement * list = (XuiLayer::XuiElement *) m_hObj;

	return S_OK;
}


HRESULT CommonList::SetCurSel( int index )
{
	int oldSel = mCurSel;
	int newSel = index;

	XuiLayer::XuiCommonList* xl = (XuiLayer::XuiCommonList*) m_hObj;
	XuiLayer::XuiElement* oldItem = NULL;
	XuiLayer::XuiElement* newItem = NULL;

	int ci = 0;
	XuiLayer::XuiElement * c = xl->mChild;
	while ( c )
	{
		if ( c->mType == XuiLayer::XET_LIST_ITEM )
		{
			if ( ci == oldSel )
			{
				oldItem = c;
			}
			else if ( ci == newSel )
			{
				newItem = c;
			}
			ci++;
		}
		c = c->mNext;
	}

	if ( oldItem && oldItem->mTimeline )
	{
		int startFrame = -1, endFrame = -1;
		XUINamedFrame * nf0 = XUITimeline_FindNamedFrame( oldItem->mTimeline, L"FocusDisable" );
		XUINamedFrame * nf1 = XUITimeline_FindNamedFrame( oldItem->mTimeline, L"EndFocusDisable" );
		if ( nf0 && nf1 )
		{
			startFrame = nf0->m_dwFrame;
			endFrame = nf1->m_dwFrame;
		}
		if ( startFrame != -1 && endFrame != -1 )
		{
			XuiElementPlayTimeline( (HXUIOBJ) oldItem, startFrame, startFrame, endFrame, false, false );
		}

	}
	if ( newItem && newItem->mTimeline )
	{
		int startFrame = -1, endFrame = -1;
		XUINamedFrame * nf0 = XUITimeline_FindNamedFrame( newItem->mTimeline, L"Focus" );
		XUINamedFrame * nf1 = XUITimeline_FindNamedFrame( newItem->mTimeline, L"EndFocus" );
		if ( nf0 && nf1 )
		{
			startFrame = nf0->m_dwFrame;
			endFrame = nf1->m_dwFrame;
		}
		if ( startFrame != -1 && endFrame != -1 )
		{
			XuiElementPlayTimeline( (HXUIOBJ) newItem, startFrame, startFrame, endFrame, false, false );
		}
	}

	return CXuiListImpl::SetCurSel( index );
}

//

HRESULT	XuiTextElementObscureText( HXUIOBJ obj, WCHAR obscureCharacter )
{
	return gXuiLayer->TextElementObscureText( obj, obscureCharacter );
}

//

HRESULT XuiTextElementSetMaxTextLength( HXUIOBJ obj, int maxLen )
{
	return gXuiLayer->TextElementSetMaxTextLength( obj, maxLen );
}

//
