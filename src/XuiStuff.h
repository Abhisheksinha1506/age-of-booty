#pragma once

class XuiStateObject;
struct IntXuiObj;
typedef IntXuiObj * HXUIOBJ;

//typedef DWORD HXUISTRINGTABLE;
typedef std::map<int, std::wstring> XUISTRINGTABLE;
typedef XUISTRINGTABLE* HXUISTRINGTABLE;

//static HXUISTRINGTABLE	s_XuiStringTable = NULL;
static XUISTRINGTABLE	s_XuiStringTable;

typedef DWORD HXUIDC;
typedef DWORD HXUICLASS;

struct XUIMessage;
typedef HRESULT (APIENTRY *PFN_OBJECT_PROC)(HXUIOBJ hObj, XUIMessage *pMessage, void *pvThis);
typedef HRESULT (APIENTRY *PFN_CREATEINST)(HXUIOBJ hObj, void **ppvObj);
typedef HRESULT (APIENTRY *PFN_DESTROYINST)(void *pvObj);

struct XUIObjectMethods
{
    PFN_OBJECT_PROC ObjectProc;
    PFN_CREATEINST CreateInstance;
    PFN_DESTROYINST DestroyInstance;
};

const LPCWSTR	XUI_CLASS_ELEMENT		= L"XuiElement";
const LPCWSTR	XUI_CLASS_SCENE			= L"XuiScene";
const LPCWSTR	XUI_CLASS_BACKBUTTON	= L"XuiBackButton";
const LPCWSTR	XUI_CLASS_CANVAS		= L"XuiCanvas";
const LPCWSTR	XUI_CLASS_LIST			= L"XuiList";
const LPCWSTR	XUI_CLASS_COMMONLIST	= L"XuiCommonList";
const LPCWSTR	XUI_CLASS_CONTROL		= L"XuiControl";
const LPCWSTR	XUI_CLASS_TABSCENE		= L"XuiTabScene";
const LPCWSTR	XUI_CLASS_TEXT			= L"XuiText";
const LPCWSTR	XUI_CLASS_SLIDER		= L"XuiSlider";
const LPCWSTR	XUI_CLASS_CHECKBOX		= L"XuiCheckbox";
const LPCWSTR	XUI_CLASS_NAVBUTTON		= L"XuiNavButton";
const LPCWSTR	XUI_CLASS_BUTTON		= L"XuiButton";

const DWORD		XUI_ERR_CAST_FAILED = 0x1111;

const WORD	XM_SET_FOCUS		= 0;
const WORD	XM_CONTROL_NAVIGATE	= 1;
const WORD	XM_NAV_RETURN		= 2;
const WORD	XM_INIT				= 3;
const WORD  XM_DESTROY			= 4;
const WORD	XM_RENDER			= 5;
const WORD  XM_GET_SOURCE_TEXT	= 6;
const WORD  XM_GET_ITEMCOUNT	= 7;
const WORD  XM_NOTIFY			= 8;
const WORD	XM_KEYDOWN			= 36;
const WORD	XM_GET_SOURCE_IMAGE	= 2017;
const WORD	XM_INSERT_ITEMS		= 2018;
const WORD	XM_DELETE_ITEMS		= 2019;
const WORD	XM_GET_CURSEL		= 2020;
const WORD	XM_SET_CURSEL		= 2021;
const WORD	XM_GET_ITEMCONTROL	= 2022;
const WORD  XM_SET_SOURCE_TEXT	= 2023;
const WORD	XM_SET_SOURCE_IMAGE	= 2024;
const WORD	XM_PRESS			= 2025;
const WORD	XM_KILL_FOCUS		= 2026;

const WORD	XN_SET_FOCUS		= 0;
const WORD	XN_PRESSING			= 1;
const WORD  XN_PRESS			= 2;
const WORD	XN_VALUE_CHANGED	= 3;
const WORD	XN_KILL_FOCUS		= 4;
const WORD	XN_SELCHANGED		= 5;


struct XUIElementPropDef;

struct XUIClass
{
	LPCWSTR						szClassName;
	LPCWSTR						szBaseClassName;
	const XUIElementPropDef *	pPropDefs;
	DWORD						dwPropDefCount;

	XUIObjectMethods		Methods;
};

struct XUIMessage
{
    DWORD cbSize;
    DWORD dwMessage;
    BOOL bHandled;
    size_t cbData;
    void *pvData;

	XUIMessage()
	{
		bHandled = FALSE;
		pvData = NULL;
	}
};

struct XUIMessageSetFocus : public XUIMessage
{
    HXUIOBJ hOther;
	DWORD			UserIndex;
};

struct XUIMessageNavReturn : public XUIMessage
{
	HXUIOBJ			hScene;
};


struct XUIMessagePress
{
    BOOL bPressOccurred;
    BYTE UserIndex;
    BOOL bUserPress;
};

struct XUIMessageInit : public XUIMessage
{
	void*			pvInitData;
};


typedef HANDLE HXUIBRUSH;

struct XUINotify
{
    DWORD dwNotify;
    HXUIOBJ hObjSource;
    size_t cbData;
    void *pvData;
};

struct XUINotifySelChanged : public XUINotify
{
	int				iItem;
	int				iOldItem;
};

struct XUINotifyKillFocus : public XUINotify
{
};

struct XUINotifyFocus : public XUINotify
{
};

struct XUINotifyPressing : public XUINotify
{
	BYTE			UserIndex;
};

struct XUINotifyPress : public XUINotify
{
	BYTE			UserIndex;
};

struct XUINotifyValueChanged : public XUINotify
{
	int				nValue;
};


struct  TypefaceDescriptor
{
	LPCWSTR		szTypeface;
	LPCWSTR		szLocator;
	void*		szReserved1;
	float		fBaselineAdjust;
	void*		szFallbackTypeface;
};

struct	XUIInitParams
{
};

// timeline control commands
// these commands can be set on a named frame to control how the timeline moves
enum XUI_NAMEDFRAME_COMMAND
{
    XUI_COMMAND_PLAY,           // the default command: keeps playing (no parameter required)
    XUI_COMMAND_STOP,           // stops the timeline on this frame (no parameter required)
    XUI_COMMAND_GOTO,           // the next frame is set to the parameter is specified on the named frame
    XUI_COMMAND_GOTOANDPLAY,    // same as XUI_COMMAND_GOTO but plays at the target (parameter)
    XUI_COMMAND_GOTOANDSTOP     // same as XUI_COMMAND_GOTO but stops at the target (parameter)
};


struct XUINamedFrame
{
	DWORD					m_dwFrame;
	LPCWSTR					m_szName;
    XUI_NAMEDFRAME_COMMAND	m_nCommand;
    int						m_nTargetFrame;

};

struct XUITimelineCtl;

void APIENTRY XUITimelineCtl_Construct(XUITimelineCtl* pThis);
void APIENTRY XUITimelineCtl_Reset(XUITimelineCtl* pThis);

struct XUITimelineCtl
{
//    DECLARE_XUI_ALLOC()

    DWORD m_nState;
    int m_nRangeStart;
    int m_nRangeEnd;
    BOOL m_bLoop;
    int m_nNotifyStart;
    int m_nNotifyEnd;
    
#ifdef __cplusplus

    XUITimelineCtl()
    {
        XUITimelineCtl_Construct(this);
    }
    void Reset()
    {
        XUITimelineCtl_Reset(this);
    }
#endif
};

typedef enum
{
    XUI_EPT_EMPTY,
    XUI_EPT_BOOL,
    XUI_EPT_INTEGER,
    XUI_EPT_UNSIGNED,
    XUI_EPT_FLOAT,
    XUI_EPT_STRING,
    XUI_EPT_COLOR,
    XUI_EPT_VECTOR,
    XUI_EPT_QUATERNION,
    XUI_EPT_OBJECT,
    XUI_EPT_CUSTOM
}  XUI_ELEMENT_PROPERTY_TYPE;

struct XUIQuaternion
{
    float x;
    float y;
    float z;
    float w;

#ifdef __cplusplus

    D3DXQUATERNION& operator=(const D3DXQUATERNION& q)
    {
        x = q.x;
        y = q.y;
        z = q.z;
        w = q.w;
        return *((D3DXQUATERNION *) this);
    }

    operator D3DXQUATERNION&()
    {
        return *((D3DXQUATERNION *) this);
    }

#endif
};

struct XUIElementPropVal;

typedef const XUIElementPropDef* (APIENTRY *PFN_GETPROPDEF)(DWORD *pdwCount);
typedef HRESULT (APIENTRY *PFN_GETPROP)(DWORD dwIndex, PVOID pvObj, XUIElementPropVal *pVal);
typedef HRESULT (APIENTRY *PFN_SETPROP)(DWORD dwIndex, PVOID pvObj, const XUIElementPropVal *pVal);
typedef HRESULT (APIENTRY *PFN_GETCOUNT)(PVOID pvObj, DWORD *pdwCount);

struct XUIElementPropDef
{
    DWORD dwFlags;
    DWORD dwId;
    DWORD dwOffset;
    DWORD dwExtra;
    LPCWSTR szPropName;
    XUI_ELEMENT_PROPERTY_TYPE Type;
    const XUIElementPropVal *pDefaultVal;
//    XUICustomPropHandler *pCustomHandler;
    PFN_GETPROP pfnGetProp;
    PFN_SETPROP pfnSetProp;
    PFN_GETPROPDEF pfnGetPropDef;
    PFN_GETCOUNT pfnGetCount;

	void *	propPtr;

#ifndef _XBOX
    LPCWSTR szPropertyEditor;
#endif
};

typedef struct IXUIPropObj
{
    virtual const XUIElementPropDef *GetPropDef(DWORD *pdwCount) = 0;
    virtual HRESULT GetPropertyId(LPCWSTR szPropName, DWORD *pdwId) = 0;
    virtual HRESULT GetPropertyDef(LPCWSTR szPropName, const XUIElementPropDef **ppDef) = 0;
    virtual HRESULT GetPropertyRef(DWORD dwPropId, void **ppvData) = 0;
    virtual HRESULT GetProperty(DWORD dwPropId, DWORD dwIndex, struct XUIElementPropVal *pVal) = 0;
    virtual HRESULT SetProperty(DWORD dwPropId, DWORD dwIndex, const XUIElementPropVal *pVal) = 0;
    virtual HRESULT GetPropertyCount(DWORD dwPropId, DWORD *pdwCount) = 0;
} IXUIPropObj;


void APIENTRY XUIElementPropVal_Construct(XUIElementPropVal* pThis);
void APIENTRY XUIElementPropVal_Destruct(XUIElementPropVal* pThis);
void APIENTRY XUIElementPropVal_ConstructFromInt(XUIElementPropVal* pThis, int n);
void APIENTRY XUIElementPropVal_ConstructFromUint(XUIElementPropVal* pThis, unsigned int u);
void APIENTRY XUIElementPropVal_ConstructFromFloat(XUIElementPropVal* pThis, float f);
void APIENTRY XUIElementPropVal_ConstructFromD3DXVECTOR(XUIElementPropVal* pThis, const D3DXVECTOR3* vOther);
void APIENTRY XUIElementPropVal_ConstructFromD3DXQUATERNION(XUIElementPropVal* pThis, const D3DXQUATERNION* qOther);
void APIENTRY XUIElementPropVal_Clear(XUIElementPropVal* pThis);
void APIENTRY XUIElementPropVal_Reset(XUIElementPropVal* pThis);
void APIENTRY XUIElementPropVal_SetBool(XUIElementPropVal* pThis, BOOL val);
void APIENTRY XUIElementPropVal_SetInt(XUIElementPropVal* pThis, int val);
void APIENTRY XUIElementPropVal_SetUint(XUIElementPropVal* pThis, unsigned int val);
void APIENTRY XUIElementPropVal_SetFloat(XUIElementPropVal* pThis, float val);
void APIENTRY XUIElementPropVal_SetColorFromUint(XUIElementPropVal* pThis, unsigned int val);
void APIENTRY XUIElementPropVal_SetColorFromARGB(XUIElementPropVal* pThis, BYTE a, BYTE r, BYTE g, BYTE b);
HRESULT APIENTRY XUIElementPropVal_SetString(XUIElementPropVal* pThis, LPCWSTR val);
void APIENTRY XUIElementPropVal_SetD3DVECTOR(XUIElementPropVal* pThis, const D3DVECTOR *val);
void APIENTRY XUIElementPropVal_SetD3DVECTOR3(XUIElementPropVal* pThis, const D3DXVECTOR3 *val);
void APIENTRY XUIElementPropVal_SetXUIQuaternion(XUIElementPropVal* pThis, const XUIQuaternion *val);
void APIENTRY XUIElementPropVal_SetD3DXQUATERNION(XUIElementPropVal* pThis, const D3DXQUATERNION *val);
void APIENTRY XUIElementPropVal_SetIXUIPropObj(XUIElementPropVal* pThis, IXUIPropObj *pObject);
//void APIENTRY XUIElementPropVal_SetCustom(XUIElementPropVal* pThis, void *pvData, XUICustomPropHandler *pSrcHandler);
HRESULT APIENTRY XUIElementPropVal_Copy(XUIElementPropVal* pThis, const XUIElementPropVal *pVal);
HRESULT APIENTRY XUIElementPropVal_GetStringLen(XUIElementPropVal* pThis, size_t *pdwLen);
HRESULT APIENTRY XUIElementPropVal_ToString(XUIElementPropVal* pThis, WCHAR **szDest);
//HRESULT APIENTRY XUIElementPropVal_ToBinary(XUIElementPropVal* pThis, XUIMemoryBuffer * pDest);
BOOL APIENTRY XUIElementPropVal_IsEqual(XUIElementPropVal* pThis, const XUIElementPropVal *pOther);

struct XUIElementPropVal
{
    XUI_ELEMENT_PROPERTY_TYPE type;
    union
    {
        BOOL bVal;
        int nVal;
        unsigned int uVal;
        float fVal;
        WCHAR *szVal;
        D3DVECTOR vecVal;
        XUIQuaternion quatVal;
        IXUIPropObj *pObj;
	/*
        struct
        {
            void *pvCustomData; // pointer to custom data type
            XUICustomPropHandler *pHandler;
        } CustomVal;
	*/
    };

#ifdef __cplusplus

    XUIElementPropVal()
    {
        XUIElementPropVal_Construct(this);
    }
    ~XUIElementPropVal()
    {
        XUIElementPropVal_Destruct(this);
    }
    XUIElementPropVal(int n)
    {
        XUIElementPropVal_ConstructFromInt(this, n);
    }
    XUIElementPropVal(unsigned int u)
    {
        XUIElementPropVal_ConstructFromUint(this, u);
    }
    XUIElementPropVal(float f)
    {
        XUIElementPropVal_ConstructFromFloat(this, f);
    }
    XUIElementPropVal(const D3DXVECTOR3& vOther)
    {
        XUIElementPropVal_ConstructFromD3DXVECTOR(this, &vOther);
    }
    XUIElementPropVal(const D3DXQUATERNION& qOther)
    {
        XUIElementPropVal_ConstructFromD3DXQUATERNION(this, &qOther);
    }
    void Clear()
    {
        XUIElementPropVal_Clear(this);
    }
    void Reset()
    {
        XUIElementPropVal_Reset(this);
    }
    void SetVal(bool val)
    {
        XUIElementPropVal_SetBool(this, (BOOL) val);
    }
    void SetBoolVal(BOOL val)
    {
        XUIElementPropVal_SetBool(this, val);
    }
    void SetVal(int val)
    {
        XUIElementPropVal_SetInt(this, val);
    }
    void SetVal(unsigned int val)
    {
        XUIElementPropVal_SetUint(this, val);
    }
    void SetVal(float val)
    {
        XUIElementPropVal_SetFloat(this, val);
    }
    void SetColorVal(unsigned int val)
    {
        XUIElementPropVal_SetColorFromUint(this, val);
    }
    void SetColorVal(BYTE a, BYTE r, BYTE g, BYTE b)
    {
        XUIElementPropVal_SetColorFromARGB(this, a, r, g, b);
    }
    HRESULT SetVal(LPCWSTR val)
    {
        return XUIElementPropVal_SetString(this, val);
    }
    void SetVal(const D3DVECTOR *val)
    {
        XUIElementPropVal_SetD3DVECTOR(this, val);
    }
    void SetVal(const D3DVECTOR &val)
    {
        XUIElementPropVal_SetD3DVECTOR(this, &val);
    }
    void SetVal(const D3DXVECTOR3 *val)
    {
        XUIElementPropVal_SetD3DVECTOR(this, val);
    }
    void SetVal(const XUIQuaternion *val)
    {
        XUIElementPropVal_SetXUIQuaternion(this, val);
    }
    void SetVal(const D3DXQUATERNION &val)
    {
        XUIElementPropVal_SetD3DXQUATERNION(this, &val);
    }
    void SetVal(const D3DXQUATERNION *val)
    {
        XUIElementPropVal_SetD3DXQUATERNION(this, val);
    }
    void SetVal(IXUIPropObj *pObject)
    {
        XUIElementPropVal_SetIXUIPropObj(this, pObject);
    }
/*
    void SetVal(void *pvData, XUICustomPropHandler *pSrcHandler)
    {
        XUIElementPropVal_SetCustom(this, pvData, pSrcHandler);
    }
*/
    HRESULT Copy(const XUIElementPropVal *pVal)
    {
        return XUIElementPropVal_Copy(this, pVal);
    }
    HRESULT GetStringLen(size_t *pdwLen)
    {
        return XUIElementPropVal_GetStringLen(this, pdwLen);
    }
    HRESULT ToString(WCHAR **szDest)
    {
        return XUIElementPropVal_ToString(this, szDest);
    }
/*
    HRESULT ToBinary(XUIMemoryBuffer * pDest)
    {
        return XUIElementPropVal_ToBinary(this, pDest);
    }
*/
    BOOL IsEqual(const XUIElementPropVal *pOther)
    {
        return XUIElementPropVal_IsEqual(this, pOther);
    }
#endif
};

//
// XUISubtimelineProp:
// This data structure contains the property reference information required to
// to apply a keyframe property value to it's target object
//
struct XUISubtimelineProp
{
    IXUIPropObj *m_pObj;
    const XUIElementPropDef *m_pPropDef;
    int m_nIndex;
};

//
// XUISubtimeline:
// This data structure contains the keyframe information and the timeline runtime state for a sub (child) object
//

struct XUISubtimeline;
struct XUIKeyFrame;

void APIENTRY XUIKeyFrame_Construct(XUIKeyFrame* pThis);
void APIENTRY XUIKeyFrame_Destruct(XUIKeyFrame* pThis);
void APIENTRY XUIKeyFrame_SetPropVals(XUIKeyFrame* pThis, XUIElementPropVal *pPropVals);
XUIKeyFrame* APIENTRY XUIKeyFrame_AllocArray(int nNumKeyFrames, int nNumProps, XUIElementPropVal **ppPropVals);
void APIENTRY XUIKeyFrame_DeleteArray(XUIKeyFrame* pArray, int nCount, int nNumProps);

// Keyframe interpolation types
typedef enum 
{
    XUI_INTERPOLATE_LINEAR,     // linear interpolation
    XUI_INTERPOLATE_NONE,       // no interpolation
    XUI_INTERPOLATE_EASE,       // ease in/out interpolation
} XUI_INTERPOLATE;

struct XUIKeyFrame
{
    DWORD m_dwFrame;

    XUI_INTERPOLATE m_nInterpolationType;
    // used when m_nInterpolationType==XUI_INTERPOLATE_EASE
    // these 2 points specify the control points of a cubic spline
    // used to smooth out the animation
    D3DXVECTOR2 m_vEaseIn;
    D3DXVECTOR2 m_vEaseOut;

    // array of property values. parent subtimeline contains the 
    // property reference information as well as the number of properties
    XUIElementPropVal *m_pPropVals;
    
#ifdef __cplusplus

    XUIKeyFrame()
    {
        XUIKeyFrame_Construct(this);
    }
    ~XUIKeyFrame()
    {
        XUIKeyFrame_Destruct(this);
    }
    void SetPropVals(XUIElementPropVal *pPropVals)
    {
        XUIKeyFrame_SetPropVals(this, pPropVals);
    }

#endif
};

struct XUIObjectData;

// Object data
void APIENTRY XUIObjectData_Construct(XUIObjectData* pThis);
void APIENTRY XUIObjectData_Destruct(XUIObjectData* pThis);
DWORD APIENTRY XUIObjectData_AddRef(XUIObjectData* pThis);
DWORD APIENTRY XUIObjectData_Release(XUIObjectData* pThis);
void APIENTRY XUIObjectData_GetId(XUIObjectData *pThis, LPCWSTR *ppszId);

#define XUI_OBJDATA_F_NONE      0
#define XUI_OBJDATA_F_INCREATE  1
#define XUI_OBJDATA_F_NOFREE    2
#define XUI_OBJDATA_F_OWNED     4
#define XUI_OBJDATA_F_RELCHILD  8
#define XUI_OBJDATA_F_FREEPROPS 16

// Allocated array:
struct XUIAllocatedArray
{
    int m_nCount;           // number of elements in the array
    DWORD m_dwElemSize;     // size of each element in bytes
    // this structure is followed in memory by the actual elements

#ifdef __cplusplus
    void *GetElement(UINT nIndex)
    {
        BYTE *pbData = (BYTE *) (this+1);
        return pbData + nIndex*m_dwElemSize;
    }
#endif
};

struct XUINamedframeData;

// Animations: named frames
void APIENTRY XUINamedframeData_Construct(XUINamedframeData* pThis);
void APIENTRY XUINamedframeData_Destruct(XUINamedframeData* pThis);
void APIENTRY XUINamedframeData_Reset(XUINamedframeData* pThis);
HRESULT APIENTRY XUINamedframeData_CopyTo(XUINamedframeData* pThis, XUINamedframeData *pOther);
void APIENTRY XUINamedframeData_DetachInto(XUINamedframeData* pThis, XUINamedframeData *pOther);
void APIENTRY XUINamedframeData_Clear(XUINamedframeData* pThis);

struct XUINamedframeData
{
    LPCWSTR m_szName;
    DWORD m_dwFrame;
    XUI_NAMEDFRAME_COMMAND m_nCommand;
    LPCWSTR m_szCommandParams;

#ifdef __cplusplus

    XUINamedframeData()
    {
        XUINamedframeData_Construct(this);
    }
    ~XUINamedframeData()
    {
        XUINamedframeData_Destruct(this);
    }
    void Reset()
    {
        XUINamedframeData_Reset(this);
    }
    HRESULT CopyTo(XUINamedframeData *pOther)
    {
        return XUINamedframeData_CopyTo(this, pOther);
    }
    void DetachInto(XUINamedframeData *pOther)
    {
        XUINamedframeData_DetachInto(this, pOther);
    }
    void Clear()
    {
        XUINamedframeData_Clear(this);
    }
#endif
};

struct XUISubtimelineData;

// Animations: sub-timelines
void APIENTRY XUISubtimelineData_Construct(XUISubtimelineData* pThis);
void APIENTRY XUISubtimelineData_Destruct(XUISubtimelineData* pThis);
void APIENTRY XUISubtimelineData_Clear(XUISubtimelineData* pThis);
HRESULT APIENTRY XUISubtimelineData_SetId(XUISubtimelineData* pThis, LPCWSTR szId);
HRESULT APIENTRY XUISubtimelineData_CopyTo(XUISubtimelineData* pThis, XUISubtimelineData *pOther);

#define XUI_SUBTIMELINEDATA_F_NONE      0
#define XUI_SUBTIMELINEDATA_F_NOFREE    1

struct XUISubtimelineData
{
    DWORD m_dwFlags;

    LPCWSTR m_szId;
    int m_nNumProps;

//XXX    XUITimelinePropPath *m_pPropPaths;
    int *m_pnIndices;

    int m_nNumKeyFrames;
    struct XUIKeyframeData *m_pKeyFrames;
    XUIKeyFrame *m_pRuntimeKeyFrames;

#ifdef __cplusplus

    XUISubtimelineData()
    {
        XUISubtimelineData_Construct(this);
    }
    ~XUISubtimelineData()
    {
        XUISubtimelineData_Destruct(this);
    }
    void Clear()
    {
        XUISubtimelineData_Clear(this);
    }
    HRESULT SetId(LPCWSTR szId)
    {
        return XUISubtimelineData_SetId(this, szId);
    }
    HRESULT CopyTo(XUISubtimelineData *pOther)
    {
        return XUISubtimelineData_CopyTo(this, pOther);
    }
#endif
};


struct XUIObjectData
{
    LPCWSTR m_szClassName;
    XUIAllocatedArray *m_pPropArray;

    XUIAllocatedArray *m_pChildArray;

    XUINamedframeData *m_pNamedFrames;
    int m_nNumNamedFrames;
    XUINamedFrame *m_pRuntimeNamedFrames;   // cached runtime version
    DWORD m_dwRefs;

    int m_nNumTimelines;
    XUISubtimelineData *m_pTimelines;
    DWORD m_dwFlags;

    void *m_pLoadData;

#ifdef __cplusplus

    XUIObjectData()
    {
        XUIObjectData_Construct(this);
    }
    ~XUIObjectData()
    {
        XUIObjectData_Destruct(this);
    }
    DWORD AddRef()
    {
        return XUIObjectData_AddRef(this);
    }
    DWORD Release()
    {
        return XUIObjectData_Release(this);
    }

    int GetNumProps()
    {
        if (!m_pPropArray)
            return 0;
        return m_pPropArray->m_nCount;
    }

    struct XUIPropertyData *GetPropAddr(int nProp)
    {
        return (XUIPropertyData *) m_pPropArray->GetElement(nProp);
    }

    XUIObjectData *GetChild(int nChild)
    {
        return (XUIObjectData *) m_pChildArray->GetElement(nChild);
    }
    int GetNumChildren()
    {
        if (!m_pChildArray)
            return 0;
        return m_pChildArray->m_nCount;
    }
#endif
};

void APIENTRY XUISubtimeline_Construct(XUISubtimeline* pThis);
void APIENTRY XUISubtimeline_Destruct(XUISubtimeline* pThis);
void APIENTRY XUISubtimeline_Reset(XUISubtimeline* pThis);
void APIENTRY XUISubtimeline_Detach(XUISubtimeline* pThis, XUISubtimeline *pOther);
void APIENTRY XUISubtimeline_SetKeyFrames(XUISubtimeline* pThis, XUIKeyFrame *pKeyFrames, int nCount, BOOL bShareKeyFrames, XUIObjectData *pKeyFrameOwner);
void APIENTRY XUISubtimeline_Play(XUISubtimeline* pThis, int nStartFrame, int nInitialFrame, int nEndFrame, BOOL bLoop, BOOL bNotify);
void APIENTRY XUISubtimeline_Run(XUISubtimeline* pThis, float dt);
void APIENTRY XUISubtimeline_GotoFrame(XUISubtimeline* pThis, int nFrame);
int APIENTRY XUISubtimeline_GetAnimLength(XUISubtimeline* pThis);
void APIENTRY XUISubtimeline_Clear(XUISubtimeline* pThis);
BOOL APIENTRY XUISubtimeline_IsStopped(XUISubtimeline* pThis);
void APIENTRY XUISubtimeline_NotifyOwner(XUISubtimeline* pThis, DWORD dwMessage);

struct XUISubtimeline
{
    XUITimelineCtl m_state;

    HXUIOBJ m_hObj;
    int m_nNumKeyFrames;
    XUIKeyFrame *m_pKeyFrames;
    int m_nAnimLength;
    DWORD m_dwFlags;
    int m_nInitialFrameOffset;
    float m_fCurrTime;

    int m_nNumProps;
    XUISubtimelineProp *m_pProps;

    BOOL m_bSharedKeyFrames;        // TRUE if m_pKeyFrames is owned else where and should not be freed
    XUIObjectData *m_pKeyFrameOwner;
    
#ifdef __cplusplus

    XUISubtimeline()
    {
        XUISubtimeline_Construct(this);
    }
    ~XUISubtimeline()
    {
        XUISubtimeline_Destruct(this);
    }
    void Reset()
    {
        XUISubtimeline_Reset(this);
    }
    void Detach(XUISubtimeline *pOther)
    {
        XUISubtimeline_Detach(this, pOther);
    }
    void SetKeyFrames(XUIKeyFrame *pKeyFrames, int nCount, BOOL bShareKeyFrames, XUIObjectData *pKeyFrameOwner)
    {
        XUISubtimeline_SetKeyFrames(this, pKeyFrames, nCount, bShareKeyFrames, pKeyFrameOwner);
    }
    void Play(int nStartFrame, int nInitialFrame, int nEndFrame, BOOL bLoop=TRUE, BOOL bNotify=TRUE)
    {
        XUISubtimeline_Play(this, nStartFrame, nInitialFrame, nEndFrame, bLoop, bNotify);
    }
    void Run(float dt)
    {
        XUISubtimeline_Run(this, dt);
    }
    BOOL IsStopped()
    {
        return XUISubtimeline_IsStopped(this);
    }
    void GotoFrame(int nFrame)
    {
        XUISubtimeline_GotoFrame(this, nFrame);
    }
    int GetAnimLength()
    {
        return XUISubtimeline_GetAnimLength(this);
    }
    void Clear()
    {
        XUISubtimeline_Clear(this);
    }
    void NotifyOwner(DWORD dwMessage)
    {
        XUISubtimeline_NotifyOwner(this, dwMessage);
    }
#endif
};

//

struct XUITimeline;
void APIENTRY XUITimeline_Construct(XUITimeline* pThis);
void APIENTRY XUITimeline_Destruct(XUITimeline* pThis);
XUINamedFrame* APIENTRY XUITimeline_FindNamedFrame(XUITimeline* pThis, LPCWSTR szName);
int APIENTRY XUITimeline_FindNextNamedFrameAtTime(XUITimeline* pThis, int nStartIndex, DWORD dwFrame);
HRESULT APIENTRY XUITimeline_SetSubtimeline(XUITimeline* pThis, XUISubtimeline *pTimeline, int nIndex);
void APIENTRY XUITimeline_SetTimelines(XUITimeline* pThis, XUISubtimeline *pTimelines, int nCount);
void APIENTRY XUITimeline_UpdateAnimLength(XUITimeline* pThis);
void APIENTRY XUITimeline_Stop(XUITimeline* pThis);
void APIENTRY XUITimeline_Play(XUITimeline* pThis, int nStartFrame, int nInitialFrame, int nEndFrame, BOOL bLoop, BOOL bNotify);
void APIENTRY XUITimeline_GotoFrame(XUITimeline* pThis, int nFrame);
int APIENTRY XUITimeline_GetAnimLength(XUITimeline* pThis);
void APIENTRY XUITimeline_Clear(XUITimeline* pThis);
void APIENTRY XUITimeline_ClearTimelines(XUITimeline* pThis);
void APIENTRY XUITimeline_Run(XUITimeline* pThis, float dt);
BOOL APIENTRY XUITimeline_IsStopped(XUITimeline* pThis);
void APIENTRY XUITimeline_NotifyOwner(XUITimeline* pThis, DWORD dwMessage);

struct XUITimeline
{
//    DECLARE_XUI_ALLOC()

    HXUIOBJ m_hObj;     // handle of owning object
    XUITimelineCtl m_state;

    int m_nNumTimelines;
    XUISubtimeline *m_pTimelines;

    XUINamedFrame *m_pNamedFrames;
    int m_nNumNamedFrames;
    BOOL m_bSharedNamedFrames;
    XUIObjectData *m_pNamedFrameOwner;

    int m_nAnimLength;
    DWORD m_dwFlags;
    int m_nInitialFrameOffset;
    
    int m_nCurrNamedFrame;  // the current named frame index (i.e. the last named frame we've hit)
    BOOL m_bStopOnNext;
    BOOL m_bPlayOnNext;
    
    float m_fCurrTime;
	int	m_nLastFrame;

#ifdef __cplusplus
    XUITimeline()
    {
        XUITimeline_Construct(this);
    }
    ~XUITimeline()
    {
        XUITimeline_Destruct(this);
    }
    XUINamedFrame *FindNamedFrame(LPCWSTR szName)
    {
        return XUITimeline_FindNamedFrame(this, szName);
    }
    int FindNextNamedFrameAtTime(int nStartIndex, DWORD dwFrame)
    {
        return XUITimeline_FindNextNamedFrameAtTime(this, nStartIndex, dwFrame);
    }
    HRESULT SetSubtimeline(XUISubtimeline *pTimeline, int nIndex)
    {
        return XUITimeline_SetSubtimeline(this, pTimeline, nIndex);
    }
    void SetTimelines(XUISubtimeline *pTimelines, int nCount)
    {
        XUITimeline_SetTimelines(this, pTimelines, nCount);
    }
    void UpdateAnimLength()
    {
        XUITimeline_UpdateAnimLength(this);
    }
    void Stop()
    {
        XUITimeline_Stop(this);
    }
    void Play(int nStartFrame, int nInitialFrame, int nEndFrame, BOOL bLoop=TRUE, BOOL bNotify=TRUE)
    {
        XUITimeline_Play(this, nStartFrame, nInitialFrame, nEndFrame, bLoop, bNotify);
    }
    void GotoFrame(int nFrame)
    {
        XUITimeline_GotoFrame(this, nFrame);
    }
    int GetAnimLength()
    {
        return XUITimeline_GetAnimLength(this);
    }
    void Clear()
    {
        return XUITimeline_Clear(this);
    }
    void ClearTimelines()
    {
        return XUITimeline_ClearTimelines(this);
    }
    void Run(float dt)
    {
        return XUITimeline_Run(this, dt);
    }
    BOOL IsStopped()
    {
        return XUITimeline_IsStopped(this);
    }
    void NotifyOwner(DWORD dwMessage)
    {
        return XUITimeline_NotifyOwner(this, dwMessage);
    }
#endif
};



struct XUIRect
{
    float left;
    float top;
    float right;
    float bottom;
    
#ifdef __cplusplus
    XUIRect()
    {
    }

    XUIRect(float l, float t, float r, float b)
    {
        left = l;
        top = t;
        right = r;
        bottom = b;
    }
    
    float GetWidth() const
    {
        return right - left;
    }
    
    float GetHeight() const
    {
        return bottom - top;
    }
    
    BOOL Contains(const D3DXVECTOR2& pt) const
    {
        if (pt.x >= left && pt.x <= right &&
            pt.y >= top && pt.y <= bottom)
            return TRUE;
        return FALSE;
    }
#endif
};

HRESULT XuiTextElementMeasureText( HXUIOBJ obj, const WCHAR * text, XUIRect * rect );
HRESULT XuiTextElementSetMaxTextLength( HXUIOBJ obj, int maxLen );

inline void		XUI_INIT_PARAMS( XUIInitParams& params ){}

void		XuiImageElementSetImagePath( HXUIOBJ obj, const WCHAR * path );
HRESULT		XuiElementSetOpacity( HXUIOBJ, float opacity );
HRESULT		XuiElementGetOpacity( HXUIOBJ, float* opacity );
HRESULT		XuiElementSetShow( HXUIOBJ obj, bool visible );
HRESULT		XuiTextElementSetText( HXUIOBJ obj, const WCHAR * );
LPCWSTR		XuiTextElementGetText( HXUIOBJ obj );
HRESULT		XuiTextElementObscureText( HXUIOBJ obj, WCHAR obscureCharacter );

HRESULT		XuiElementEnableInput( HXUIOBJ obj, bool enable );
bool		XuiElementInputEnabled( HXUIOBJ obj );
HRESULT		XuiElementGetFullXForm( HXUIOBJ hObj, D3DXMATRIX* xui_xform );


HXUIOBJ		XuiElementTreeGetFocus( HXUIOBJ obj );
HXUIOBJ		XuiElementGetFocus(void);
HRESULT		XuiElementGetScale( HXUIOBJ obj, D3DXVECTOR3 * scale );

HRESULT				XuiSliderGetValue( HXUIOBJ obj, int* value );
HRESULT				XuiSliderSetValue( HXUIOBJ obj, int val );
void				XuiSliderSetRange( HXUIOBJ obj, int minRange, int maxRange );
HRESULT				XuiSliderGetRange( HXUIOBJ obj, int * minrange, int * maxrange );
HRESULT				XuiElementGetParent( const HXUIOBJ obj, HXUIOBJ* parent );
HRESULT				XuiRadioGroupSetChecked( HXUIOBJ parent, HXUIOBJ obj );
inline HXUIOBJ		XuiRadioGroupGetChecked( HXUIOBJ parent ){ return 0; }
bool				XuiCheckboxIsChecked( HXUIOBJ obj );
HRESULT				XuiCheckboxSetCheck( HXUIOBJ obj, bool checked );
HRESULT				XuiCheckboxSetOnlyFlag( HXUIOBJ obj, bool canOnlyTurnOn );

HRESULT				XuiElementGetPosition( HXUIOBJ obj, D3DXVECTOR3 * pos );
HRESULT				XuiElementSetPosition( HXUIOBJ obj, const D3DXVECTOR3 * pos );
HRESULT				XuiElementSetRotation( HXUIOBJ obj, const D3DXQUATERNION * rot );
HRESULT				XuiElementGetRotation( HXUIOBJ obj, D3DXQUATERNION * rot );
HRESULT				XuiElementSetPivot( HXUIOBJ obj, const D3DXVECTOR3* pivot );
HRESULT				XuiElementGetPivot( HXUIOBJ obj, D3DXVECTOR3* pivot );
HRESULT				XuiElementGetBounds( HXUIOBJ obj, float * width, float * height );
HRESULT				XuiElementSetScale( HXUIOBJ obj, const D3DXVECTOR3* scale );

HRESULT				XuiElementSyncVisual( HXUIOBJ obj );

HRESULT XuiSoundXACTRegister();

typedef enum 
{
    XUI_FILL_NONE = 0,
    XUI_FILL_SOLID = 1,
    XUI_FILL_LINEAR_GRADIENT = 2,
    XUI_FILL_RADIAL_GRADIENT = 3,
    XUI_FILL_TEXTURE = 4
} XUI_FILL_TYPE;

typedef DWORD XUIGradientStop;

HRESULT				XuiFigureSetFill(HXUIOBJ hObj, XUI_FILL_TYPE nFillType, DWORD dwFillColor, XUIGradientStop *pStops, int nNumStops, float fGradientAngle, const D3DXVECTOR2 *pvScale, const D3DXVECTOR2 *pvTrans);
bool		XuiHandleIsValid( HXUIOBJ obj );
HRESULT		XuiRegisterClass( XUIClass* xuiClass, HXUICLASS* hxuiClass );

bool		XuiClassDerivesFrom( HXUICLASS, HXUICLASS );
HRESULT		XuiControlSetText( HXUIOBJ obj, const WCHAR * text );

HRESULT		XuiUnregisterClass( LPCWSTR className );
HXUICLASS	XuiGetObjectClass( HXUIOBJ hObj );
HRESULT		XuiGetBaseObject( HXUIOBJ obj, HXUIOBJ* baseObj );

inline void		XuiElementInitFocus( HXUIOBJ obj, bool focus ){}
inline HRESULT XuiElementInitUserFocus( HXUIOBJ elem, BYTE index, bool enable ) { return E_FAIL; }
HRESULT		XuiElementSetFocus( HXUIOBJ obj );
HRESULT		XuiElementSetUserFocus( HXUIOBJ obj, BYTE user );
HRESULT		XuiElementSetUserData( HXUIOBJ obj, void* userData );
HRESULT		XuiElementGetUserData( HXUIOBJ obj, void** userData );
HRESULT		XuiElementSetBounds( HXUIOBJ obj, float width, float height );
HRESULT		XuiElementGetFirstChild( HXUIOBJ parent, HXUIOBJ* child );
HRESULT		XuiElementGetId( HXUIOBJ obj, LPCWSTR* name );
HRESULT		XuiElementGetNext( HXUIOBJ obj, HXUIOBJ* next );
HRESULT		XuiElementGetTimeline( HXUIOBJ obj, XUITimeline** timeline );
HRESULT		XuiElementStopTimeline( HXUIOBJ obj, BOOL stopChildren );
HRESULT		XuiElementPlayTimeline( HXUIOBJ obj, int start, int initial, int end, bool loop, bool notify );
HRESULT		XuiElementFindNamedFrame( HXUIOBJ obj, LPCWSTR szName, int* frame );
HXUIOBJ		XuiElementGetUserFocus( BYTE user );
BYTE		XuiElementGetFocusUser( HXUIOBJ );
BOOL		XuiElementHasFocus( HXUIOBJ obj );

HRESULT		XuiElementSetTimeline( HXUIOBJ obj, XUITimeline * timeline );
HRESULT		XuiElementSetSubtimeline( HXUIOBJ obj, XUISubtimeline * subtimeline, int index );

HRESULT		XuiListSetCurSelVisible( HXUIOBJ obj, int item );
HRESULT		XuiListInsertItems( HXUIOBJ obj, int pos, int nitems );
void		XuiListDeleteItems( HXUIOBJ obj, int pos, int nitems );
int			XuiListGetCurSel( HXUIOBJ obj, void *a );
void		XuiListSetCurSel( HXUIOBJ obj, int idx );
void		XuiListSetText( HXUIOBJ, int item, const WCHAR * text );
LPCWSTR		XuiListGetText( HXUIOBJ list, int item );
int			XuiListGetItemCount( HXUIOBJ obj );
void		XuiListSetImagePath( HXUIOBJ list, int item, const WCHAR * path );
int			XuiListGetTopItem( HXUIOBJ obj );
HRESULT		XuiListSetTopItem( HXUIOBJ obj, int item );
int			XuiListGetVisibleItemCount( HXUIOBJ obj );
HXUIOBJ		XuiListGetItemControl( HXUIOBJ obj, int item );

HRESULT		XuiSceneCreate( const char * basepath, const char * scenepath, void* init, HXUIOBJ* scene );
HXUIOBJ		XuiSceneGetBackScene( HXUIOBJ obj );
HRESULT		XuiSceneNavigateBack( HXUIOBJ cur, HXUIOBJ back, BYTE user );
HRESULT	APIENTRY	XuiSceneNavigateFirst( HXUIOBJ obj1, HXUIOBJ obj2, BYTE user );
HRESULT		XuiSceneNavigateBackToFirst( HXUIOBJ obj, BYTE user );
HRESULT		XuiSceneNavigateForward( HXUIOBJ obj, bool stayVisible, HXUIOBJ fwd, BYTE user );
HRESULT		XuiSceneResetCurrent();

void		XuiCreateObject( LPCWSTR cname, HXUIOBJ* obj );
HRESULT		XuiDestroyObject( HXUIOBJ obj );

void		XuiRenderDestroyDC( HXUIDC idc );
HRESULT		XuiRenderCreateDC( HXUIDC* idc );
HRESULT		XuiRenderBegin( HXUIDC hdc, D3DCOLOR color );
void		XuiRenderEnd( HXUIDC hdc );
void		XuiRenderPresent( HXUIDC hdc, void* a, void* b, void* c );
void		XuiRenderGetViewTransform( HXUIDC hdc, D3DXMATRIX* matOrigView );
void		XuiRenderSetViewTransform( HXUIDC hdc, D3DXMATRIX* matView );

HRESULT		XuiObjectGetPropertyId( HXUIOBJ obj, LPCWSTR propertyName, DWORD * propertyId );
HRESULT		XuiObjectGetProperty( HXUIOBJ obj, DWORD propertyId, int, XUIElementPropVal * val );

HRESULT		XuiRenderRestoreState( HXUIDC hdc );

HRESULT		XuiControlSetEnable( HXUIOBJ obj, bool enable );

HRESULT		XuiInit( XUIInitParams* params );
inline void		XuiD3DXTextureLoader(){}
inline HRESULT		XuiRenderInitShared( IDirect3DDevice9* pDevice, const D3DPRESENT_PARAMETERS* d3dpp, void *textureLoader ){ return 0; }
void		XuiRenderGetBackBufferSize( HXUIDC idc, unsigned int* width, unsigned int* height );
HRESULT		XuiLoadVisualFromBinary( LPCWSTR fileName, void * data );
inline HRESULT XuiRegisterTypeface( TypefaceDescriptor* typeface, bool enable ){ return E_FAIL; }

void		XuiAnimRun( float dtMSecs );
inline void		XuiTimersRun(){}

inline void		XuiSetLocale( LPCWSTR locale ){}

void		XuiLoadStringTableFromFile( LPCWSTR filename, HXUISTRINGTABLE* table );

WCHAR*		 XuiLookupStringTableByIndex( HXUISTRINGTABLE table, int index );
const WCHAR* XuiLookupStringTable( HXUISTRINGTABLE table, const WCHAR* a );

HRESULT		XuiSendMessage( HXUIOBJ obj, XUIMessage* msg );
void		XuiMouseEvent( UINT msg, int x, int y );
void		XuiCharEvent( WCHAR character );
void		XuiKeyUpEvent( WORD keycode );

inline void		XuiProcessInput( XINPUT_KEYSTROKE* keystroke ){}
//inline DWORD		XInputGetKeystroke( DWORD userIndex, DWORD inputFlag, XINPUT_KEYSTROKE* keyStroke ){ return 0; }

HXUICLASS APIENTRY XuiFindClass(LPCWSTR szClassName);
HXUIOBJ APIENTRY XuiDynamicCast(HXUIOBJ hObj, HXUICLASS hClass);

int		XuiTabSceneGetCurrentTab( HXUIOBJ scene, HXUIOBJ * tab );
HRESULT	XuiTabSceneGoto( HXUIOBJ scene, int tab, BOOL  );
HRESULT	XuiTabSceneEnableTabbing( HXUIOBJ obj, BOOL enable );
HRESULT	XuiTabSceneGotoPrev( HXUIOBJ obj );
HRESULT XuiTabSceneGotoNext( HXUIOBJ obj );
int		XuiTabSceneGetCount( HXUIOBJ obj );

BOOL	XuiElementIsShown( HXUIOBJ obj );
BOOL	XuiIsInstanceOf( HXUIOBJ obj, HXUICLASS hClass );

//
//
// XUI STUFF
//
//

#define XUI_KEYDOWN 0
#define XUI_KEYUP	1

#define XM_KEYDOWN                  36
#define XM_KEYUP                    37

struct XUIMessageInput /*: public XUIMessage*/
{
	DWORD dwKeyCode;
    WCHAR wch;
    DWORD dwFlags;
    BYTE UserIndex;
};

typedef void XUIMessageData;

static __declspec(noinline) void _XuiMessageExtra(XUIMessage *pMsg, __out_bcount_full(cbData) XUIMessageData* pData, size_t cbData)
{
    pMsg->pvData = pData;
    memset(pData,0x00,cbData);
    pMsg->cbData = cbData;
}

static __declspec(noinline) void XuiMessage(XUIMessage *pMsg, DWORD dwMessage)
{
    memset(pMsg,0x00,sizeof(*pMsg));
    pMsg->cbSize = sizeof(*pMsg);
    pMsg->dwMessage = dwMessage;
}

static __declspec(noinline) void XuiMessageInput(XUIMessage *pMsg, XUIMessageInput* pData, int iType, DWORD dwKeyCode, WCHAR wch, DWORD dwFlags, BYTE UserIndex)
{
    XuiMessage(pMsg, ((iType == XUI_KEYDOWN) ? XM_KEYDOWN : XM_KEYUP));
    _XuiMessageExtra(pMsg,(XUIMessageData*) pData, sizeof(*pData));
    pData->dwKeyCode = dwKeyCode;
    pData->wch = wch;
    pData->dwFlags = dwFlags;
    pData->UserIndex = UserIndex;
}

typedef XUIMessageData XUINotifyData;

static __declspec(noinline) void XuiNotify(XUIMessage *pMsg, XUINotify *pNotify, DWORD dwNotify, HXUIOBJ hObjSource)
{
    XuiMessage(pMsg,XM_NOTIFY);
    _XuiMessageExtra(pMsg,(XUIMessageData*) pNotify, sizeof(*pNotify));
    pNotify->dwNotify = dwNotify;
    pNotify->hObjSource = hObjSource;
}

static __declspec(noinline) void _XuiNotifyExtra(XUINotify* pNotify, __out_bcount_full(cbData) XUINotifyData* pnmData, size_t cbData)
{
    pNotify->pvData = pnmData;
    memset(pnmData,0x00,cbData);
    pNotify->cbData = cbData;
}

static __declspec(noinline) void XuiNotifySelChanged(XUIMessage *pMsg, XUINotify* pNotify, XUINotifySelChanged* pnmData, HXUIOBJ hObjSource, int iItem, int iOldItem)
{
    XuiNotify(pMsg, pNotify, XN_SELCHANGED, hObjSource);
    _XuiNotifyExtra(pNotify,(XUINotifyData*) pnmData, sizeof(*pnmData));
    pnmData->iItem = iItem;
    pnmData->iOldItem = iOldItem;
}

struct XUIMessageInsDelItems
{
    int iAtItem;
    int cItems;
};

static __declspec(noinline) void XuiMessageInsertItems(XUIMessage *pMsg, XUIMessageInsDelItems* pData, int iAtItem, int cItems)
{
    XuiMessage(pMsg,XM_INSERT_ITEMS);
    _XuiMessageExtra(pMsg,(XUIMessageData*) pData, sizeof(*pData));
    pData->iAtItem = iAtItem;
    pData->cItems = cItems;
}

static __declspec(noinline) void XuiMessageDeleteItems(XUIMessage *pMsg, XUIMessageInsDelItems* pData, int iAtItem, int cItems)
{
    XuiMessage(pMsg,XM_DELETE_ITEMS);
    _XuiMessageExtra(pMsg,(XUIMessageData*) pData, sizeof(*pData));
    pData->iAtItem = iAtItem;
    pData->cItems = cItems;
}

struct XUIMessageItemHandle
{
    int iItem;
    HXUIOBJ hItem;
};

static __declspec(noinline) void XuiMessageGetCurSel(XUIMessage *pMsg, XUIMessageItemHandle * pData)
{
    XuiMessage(pMsg,XM_GET_CURSEL);
    _XuiMessageExtra(pMsg,(XUIMessageData*) pData, sizeof(*pData));
}

struct XUIMessageSetCurSel
{
    int iItem;
};

static __declspec(noinline) void XuiMessageSetCurSel(XUIMessage *pMsg, XUIMessageSetCurSel* pData, int iItem)
{
    XuiMessage(pMsg,XM_SET_CURSEL);
    _XuiMessageExtra(pMsg,(XUIMessageData*) pData, sizeof(*pData));
    pData->iItem = iItem;
}

static __declspec(noinline) void XuiMessageGetItemControl(XUIMessage *pMsg, XUIMessageItemHandle* pData, int iItem)
{
    XuiMessage(pMsg,XM_GET_ITEMCONTROL);
    _XuiMessageExtra(pMsg,(XUIMessageData*) pData, sizeof(*pData));
    pData->iItem = iItem;
}

enum XUI_ITEMCOUNT
{
    XUI_ITEMCOUNT_ALL,
    XUI_ITEMCOUNT_VISIBLE,
    XUI_ITEMCOUNT_CHECKED,
    XUI_ITEMCOUNT_MAX_VISIBLE,
    XUI_ITEMCOUNT_MAX_LINES,
    XUI_ITEMCOUNT_MAX_PER_LINE
};

struct XUIMessageItemCount
{
    XUI_ITEMCOUNT nType;
    int cItems;
};

typedef XUIMessageItemCount XUIMessageGetItemCount;

static __declspec(noinline) void XuiMessageGetItemCount(XUIMessage *pMsg, XUIMessageItemCount* pData, XUI_ITEMCOUNT nType)
{
    XuiMessage(pMsg,XM_GET_ITEMCOUNT);
    _XuiMessageExtra(pMsg,(XUIMessageData*) pData, sizeof(*pData));
    pData->nType = nType;
}

#define XUI_NO_POINT_SIZE_OVERRIDE (-1.0f)

struct XUITextFormatInfo
{
    int nStart;
    int nEnd;
    HXUIBRUSH hBrush;
    DWORD dwTextColor;
};

struct XUIMessageSourceText
{
    int iItem;
    int iData;
    BOOL bItemData;
    LPCWSTR szText;
    float fPointSizeOverride;
    BOOL bDisplay;
    float fVScroll;
    DWORD dwStyleFlags;
    int nTextFormatInfo;
    XUITextFormatInfo* pTextFormatInfo;
};

struct XUIMessageSourceImage
{
    int iItem;
    int iData;
    BOOL bItemData;
    BOOL bDirty;
    LPCWSTR szPath;
    HXUIBRUSH hBrush;
    HXUIOBJ hObj;
};

typedef XUIMessageSourceText	XUIMessageGetSourceText;
typedef XUIMessageSourceImage	XUIMessageGetSourceImage;
typedef XUIMessageSourceText	XUIMessageSetSourceText;
typedef XUIMessageSourceImage	XUIMessageSetSourceImage;

static __declspec(noinline) void XuiMessageGetSourceText(XUIMessage *pMsg, XUIMessageGetSourceText* pData, int iItem, int iData, BOOL bItemData)
{
    XuiMessage(pMsg,XM_GET_SOURCE_TEXT);
    _XuiMessageExtra(pMsg,(XUIMessageData*) pData, sizeof(*pData));
    pData->iItem = iItem;
    pData->iData = iData;
    pData->bItemData = bItemData;
    pData->fPointSizeOverride = XUI_NO_POINT_SIZE_OVERRIDE;
}

static __declspec(noinline) void XuiMessageGetSourceImage(XUIMessage *pMsg, XUIMessageGetSourceImage* pData, int iItem, int iData, BOOL bItemData)
{
    XuiMessage(pMsg,XM_GET_SOURCE_IMAGE);
    _XuiMessageExtra(pMsg,(XUIMessageData*) pData, sizeof(*pData));
    pData->iItem = iItem;
    pData->bItemData = bItemData;
    pData->iData = iData;
}

static __declspec(noinline) void XuiMessageSetSourceText(XUIMessage *pMsg, XUIMessageSetSourceText* pData, int iItem, int iData, BOOL bItemData, LPCWSTR szText)
{
    XuiMessage(pMsg,XM_SET_SOURCE_TEXT);
    _XuiMessageExtra(pMsg,(XUIMessageData*) pData, sizeof(*pData));
    pData->iItem = iItem;
    pData->iData = iData;
    pData->bItemData = bItemData;
    pData->szText = szText;
}

static __declspec(noinline) void XuiMessageSetSourceImage(XUIMessage *pMsg, XUIMessageSetSourceImage* pData, int iItem, int iData, BOOL bItemData, LPCWSTR szPath, HXUIBRUSH hBrush, HXUIOBJ hObj)
{
    XuiMessage(pMsg,XM_SET_SOURCE_IMAGE);
    _XuiMessageExtra(pMsg,(XUIMessageData*) pData, sizeof(*pData));
    pData->iItem = iItem;
    pData->iData = iData;
    pData->bItemData = bItemData;
    pData->szPath = szPath;
    pData->hBrush = hBrush;
    pData->hObj = hObj;
}

enum XUI_CONTROL_NAVIGATE
{
    XUI_CONTROL_NAVIGATE_UP,
    XUI_CONTROL_NAVIGATE_DOWN,
    XUI_CONTROL_NAVIGATE_LEFT,
    XUI_CONTROL_NAVIGATE_RIGHT,
    XUI_CONTROL_NAVIGATE_TABFORWARD,
    XUI_CONTROL_NAVIGATE_TABBACKWARD
};

struct XUIMessageControlNavigate
{
    XUI_CONTROL_NAVIGATE nControlNavigate;
    HXUIOBJ hObjSource;
    HXUIOBJ hObjDest;
    BOOL bSkipNavigate;
};

static __declspec(noinline) void XuiMessageControlNavigate(XUIMessage *pMsg, XUIMessageControlNavigate* pData, XUI_CONTROL_NAVIGATE nControlNavigate, HXUIOBJ hObjSource)
{
    XuiMessage(pMsg,XM_CONTROL_NAVIGATE);
    _XuiMessageExtra(pMsg,(XUIMessageData*) pData, sizeof(*pData));
    pData->nControlNavigate = nControlNavigate;
    pData->hObjSource = hObjSource;
}

struct XUIMessageFocus
{
    HXUIOBJ hOther;
    BYTE    UserIndex;
};

typedef XUIMessageFocus XUIMessageKillFocus;

static __declspec(noinline) void XuiMessageKillFocus(XUIMessage *pMsg, XUIMessageFocus* pData, HXUIOBJ hOther, BYTE UserIndex)
{
    XuiMessage(pMsg,XM_KILL_FOCUS);
    _XuiMessageExtra(pMsg,(XUIMessageData*) pData, sizeof(*pData));
    pData->hOther = hOther;
    pData->UserIndex = UserIndex;
}

static __declspec(noinline) void XuiMessageSetFocus(XUIMessage *pMsg, XUIMessageFocus* pData, HXUIOBJ hOther, BYTE UserIndex)
{
    XuiMessage(pMsg,XM_SET_FOCUS);
    _XuiMessageExtra(pMsg,(XUIMessageData*) pData, sizeof(*pData));
    pData->hOther = hOther;
    pData->UserIndex = UserIndex;
}

// blending modes
enum XUI_BLEND_MODE
{
    XUI_BLEND_DEFAULT,  // inherit current blending mode
    XUI_BLEND_NORMAL,
    XUI_BLEND_MULTIPLY,
    XUI_BLEND_DARKEN,
    XUI_BLEND_LIGHTEN,
    XUI_BLEND_ADD,
    XUI_BLEND_SUBTRACT
};



// color buffer write flags
#define XUI_COLOR_WRITE_DEFAULT         0
#define XUI_COLOR_WRITE_RED             1
#define XUI_COLOR_WRITE_GREEN           2
#define XUI_COLOR_WRITE_BLUE            4
#define XUI_COLOR_WRITE_ALPHA           8
#define XUI_COLOR_WRITE_ALL             (XUI_COLOR_WRITE_RED|XUI_COLOR_WRITE_GREEN|XUI_COLOR_WRITE_BLUE|XUI_COLOR_WRITE_ALPHA)


struct XUIMessageRender
{
    HXUIDC hDC;
    DWORD dwColorFactor;
    XUI_BLEND_MODE nBlendMode;
    DWORD dwColorWriteFlags;
    DWORD dwRenderFlags;
};

static __declspec(noinline) void XuiMessageRender(XUIMessage *pMsg, XUIMessageRender* pData, HXUIDC hDC, DWORD dwColorFactor, XUI_BLEND_MODE nBlendMode)
{
    XuiMessage(pMsg,XM_RENDER);
    _XuiMessageExtra(pMsg,(XUIMessageData*) pData, sizeof(*pData));
    pData->hDC = hDC;
    pData->dwColorFactor = dwColorFactor;
    pData->nBlendMode = nBlendMode;
    pData->dwColorWriteFlags = XUI_COLOR_WRITE_DEFAULT;
    pData->dwRenderFlags = 0;
}

#define XUI_IMPLEMENT_CLASS(className, xuiClassName, xuiBaseClassName)\
    static HRESULT Register()\
    {\
        HXUICLASS hClass;\
        XUIClass cls;\
        memset(&cls, 0x00, sizeof(cls));\
        cls.szClassName = xuiClassName;\
        cls.szBaseClassName = xuiBaseClassName;\
        cls.Methods.CreateInstance = /*(PFN_CREATEINST)*/ (CreateInstance);\
        cls.Methods.DestroyInstance = /*(PFN_DESTROYINST)*/ DestroyInstance;\
        cls.Methods.ObjectProc = /*(PFN_OBJECT_PROC)*/ _ObjectProc;\
        cls.pPropDefs = _GetPropDef(&cls.dwPropDefCount);\
    \
        HRESULT hr = XuiRegisterClass(&cls, &hClass);\
        if (FAILED(hr))\
            return hr;\
        return S_OK;\
    }\
    \
    static HRESULT Unregister()\
    {\
        return XuiUnregisterClass(xuiClassName);\
    }\
    \
    \
    static HRESULT APIENTRY CreateInstance(HXUIOBJ hObj, void **ppvObj)\
    {\
        *ppvObj = NULL;\
        className *pThis = new className();\
        if (!pThis)\
            return E_OUTOFMEMORY;\
        pThis->m_hObj = hObj;\
        HRESULT hr = pThis->OnCreate();\
        if (FAILED(hr))\
        {\
            DestroyInstance(pThis);\
            return hr;\
        }\
        *ppvObj = pThis;\
        return S_OK;\
    }\
    \
    static HRESULT APIENTRY DestroyInstance(void *pvObj)\
    {\
        className *pThis = (className *) pvObj;\
        delete pThis;\
        return S_OK;\
    }

// Sig: HRESULT OnInit(XUIMessageInit *pInitData, BOOL& bHandled)
#define XUI_ON_XM_INIT(MemberFunc)\
    if (pMessage->dwMessage == XM_INIT)\
    {\
        XUIMessageInit *pData = (XUIMessageInit *) pMessage->pvData;\
        return MemberFunc(pData, pMessage->bHandled);\
    }
// Sig: HRESULT OnDestroy()
#define XUI_ON_XM_DESTROY(MemberFunc)\
    if (pMessage->dwMessage == XM_DESTROY)\
    {\
        return MemberFunc();\
    }

// Sig: HRESULT OnKeyDown(XUIMessageInput *pInputData, BOOL& bHandled)
#define XUI_ON_XM_KEYDOWN(MemberFunc)\
    if (pMessage->dwMessage == XM_KEYDOWN)\
    {\
        XUIMessageInput *pInputData = (XUIMessageInput *) pMessage->pvData;\
        return MemberFunc(pInputData, pMessage->bHandled);\
    }

// Sig: HRESULT OnNotifyPressEx(HXUIOBJ hObjSource, XUINotifyPress *pNotifyPress, BOOL& bHandled)
#define XUI_ON_XM_NOTIFY_PRESS_EX(MemberFunc)\
    if (pMessage->dwMessage == XM_NOTIFY)\
    {\
        XUINotify *pNotify = (XUINotify *) pMessage->pvData;\
        if (pNotify->dwNotify == XN_PRESS)\
            return MemberFunc(pNotify->hObjSource, (XUINotifyPress *) pNotify->pvData, pMessage->bHandled);\
    }

// Sig: HRESULT OnNotifyPress(HXUIOBJ hObjSource, BOOL& bHandled)
#define XUI_ON_XM_NOTIFY_PRESS(MemberFunc)\
    if (pMessage->dwMessage == XM_NOTIFY)\
    {\
        XUINotify *pNotify = (XUINotify *) pMessage->pvData;\
        if (pNotify->dwNotify == XN_PRESS)\
            return MemberFunc(pNotify->hObjSource, pMessage->bHandled);\
    }

// Sig: HRESULT OnNotifyPressing(HXUIOBJ hObjSource, XUINotifyPressing *pNotifyPressingData, BOOL& bHandled)
#define XUI_ON_XM_NOTIFY_PRESSING(MemberFunc)\
    if (pMessage->dwMessage == XM_NOTIFY)\
    {\
        XUINotify *pNotify = (XUINotify *) pMessage->pvData;\
        if (pNotify->dwNotify == XN_PRESSING)\
        {\
            XUINotifyPressing *pNotifyPressing = (XUINotifyPressing *) pNotify->pvData;\
            return MemberFunc(pNotify->hObjSource, pNotifyPressing, pMessage->bHandled);\
        }\
    }

// Sig: HRESULT OnGetItemCountAll(XUIMessageGetItemCount *pGetItemCountData, BOOL& bHandled)
#define XUI_ON_XM_GET_ITEMCOUNT_ALL(MemberFunc)\
    if (pMessage->dwMessage == XM_GET_ITEMCOUNT && ((XUIMessageGetItemCount *) pMessage->pvData)->nType == XUI_ITEMCOUNT_ALL)\
    {\
        XUIMessageGetItemCount *pData = (XUIMessageGetItemCount *) pMessage->pvData;\
        return MemberFunc(pData, pMessage->bHandled);\
    }

// Sig: HRESULT OnGetSourceDataText(XUIMessageGetSourceText *pGetSourceTextData, BOOL& bHandled)
#define XUI_ON_XM_GET_SOURCE_TEXT(MemberFunc)\
    if (pMessage->dwMessage == XM_GET_SOURCE_TEXT)\
    {\
        XUIMessageGetSourceText *pData = (XUIMessageGetSourceText *) pMessage->pvData;\
        return MemberFunc(pData, pMessage->bHandled);\
    }

// Sig: HRESULT OnGetSourceDataImage(XUIMessageGetSourceImage *pGetSourceImageData, BOOL& bHandled)
#define XUI_ON_XM_GET_SOURCE_IMAGE(MemberFunc)\
    if (pMessage->dwMessage == XM_GET_SOURCE_IMAGE)\
    {\
        XUIMessageGetSourceImage *pData = (XUIMessageGetSourceImage *) pMessage->pvData;\
        return MemberFunc(pData, pMessage->bHandled);\
    }

// Sig: HRESULT OnNotifySelChanged(HXUIOBJ hObjSource, XUINotifySelChanged *pNotifySelChangedData, BOOL& bHandled)
#define XUI_ON_XM_NOTIFY_SELCHANGED(MemberFunc)\
    if (pMessage->dwMessage == XM_NOTIFY)\
    {\
        XUINotify *pNotify = (XUINotify *) pMessage->pvData;\
        if (pNotify->dwNotify == XN_SELCHANGED)\
        {\
            XUINotifySelChanged *pNotifySelChanged = (XUINotifySelChanged *) pNotify->pvData;\
            return MemberFunc(pNotify->hObjSource, pNotifySelChanged, pMessage->bHandled);\
        }\
    }

// Sig: HRESULT OnRender(XUIMessageRender *pRenderData, BOOL& bHandled)
#define XUI_ON_XM_RENDER(MemberFunc)\
    if (pMessage->dwMessage == XM_RENDER)\
    {\
        XUIMessageRender *pData = (XUIMessageRender *) pMessage->pvData;\
        return MemberFunc(pData, pMessage->bHandled);\
    }

// Sig: HRESULT OnGetCurSel(XUIMessageGetCurSel *pGetCurSelData, BOOL& bHandled)
#define XUI_ON_XM_GET_CURSEL(MemberFunc)\
    if (pMessage->dwMessage == XM_GET_CURSEL)\
    {\
        XUIMessageGetCurSel *pData = (XUIMessageGetCurSel *) pMessage->pvData;\
        return MemberFunc(pData, pMessage->bHandled);\
    }

// Sig: HRESULT OnSetCurSel(XUIMessageSetCurSel *pSetCurSelData, BOOL& bHandled)
#define XUI_ON_XM_SET_CURSEL(MemberFunc)\
    if (pMessage->dwMessage == XM_SET_CURSEL)\
    {\
        XUIMessageSetCurSel *pData = (XUIMessageSetCurSel *) pMessage->pvData;\
        return MemberFunc(pData, pMessage->bHandled);\
    }


// Sig: HRESULT OnGetSourceDataText(XUIMessageGetSourceText *pGetSourceTextData, BOOL& bHandled)
#define XUI_ON_XM_GET_SOURCE_TEXT(MemberFunc)\
    if (pMessage->dwMessage == XM_GET_SOURCE_TEXT)\
    {\
        XUIMessageGetSourceText *pData = (XUIMessageGetSourceText *) pMessage->pvData;\
        return MemberFunc(pData, pMessage->bHandled);\
    }

// Sig: HRESULT OnSetSourceDataText(XUIMessageSetSourceText *pSetSourceTextData, BOOL& bHandled)
#define XUI_ON_XM_SET_SOURCE_TEXT(MemberFunc)\
    if (pMessage->dwMessage == XM_SET_SOURCE_TEXT)\
    {\
        XUIMessageSetSourceText *pData = (XUIMessageSetSourceText *) pMessage->pvData;\
        return MemberFunc(pData, pMessage->bHandled);\
    }

// Sig: HRESULT OnGetSourceDataImage(XUIMessageGetSourceImage *pGetSourceImageData, BOOL& bHandled)
#define XUI_ON_XM_GET_SOURCE_IMAGE(MemberFunc)\
    if (pMessage->dwMessage == XM_GET_SOURCE_IMAGE)\
    {\
        XUIMessageGetSourceImage *pData = (XUIMessageGetSourceImage *) pMessage->pvData;\
        return MemberFunc(pData, pMessage->bHandled);\
    }

// Sig: HRESULT OnSetSourceDataImage(XUIMessageSetSourceImage *pSetSourceImageData, BOOL& bHandled)
#define XUI_ON_XM_SET_SOURCE_IMAGE(MemberFunc)\
    if (pMessage->dwMessage == XM_SET_SOURCE_IMAGE)\
    {\
        XUIMessageSetSourceImage *pData = (XUIMessageSetSourceImage *) pMessage->pvData;\
        return MemberFunc(pData, pMessage->bHandled);\
    }

// Sig: HRESULT OnPress(XUIMessagePress *pPressData, BOOL& bHandled)
#define XUI_ON_XM_PRESS(MemberFunc)\
    if (pMessage->dwMessage == XM_PRESS)\
    {\
        XUIMessagePress *pData = (XUIMessagePress *) pMessage->pvData;\
        return MemberFunc(pData, pMessage->bHandled);\
    }

// Sig: HRESULT OnNotifySetFocus(HXUIOBJ hObjSource, XUINotifyFocus *pNotifyFocusData, BOOL& bHandled)
#define XUI_ON_XM_NOTIFY_SET_FOCUS(MemberFunc)\
    if (pMessage->dwMessage == XM_NOTIFY)\
    {\
        XUINotify *pNotify = (XUINotify *) pMessage->pvData;\
        if (pNotify->dwNotify == XN_SET_FOCUS)\
        {\
            XUINotifyFocus *pNotifyFocus = (XUINotifyFocus *) pNotify->pvData;\
            return MemberFunc(pNotify->hObjSource, pNotifyFocus, pMessage->bHandled);\
        }\
    }

// Sig: HRESULT OnSetFocus(HXUIOBJ hObjLosingFocus, BOOL& bHandled)
#define XUI_ON_XM_SET_FOCUS(MemberFunc)\
    if (pMessage->dwMessage == XM_SET_FOCUS)\
    {\
        XUIMessageSetFocus *pData = (XUIMessageSetFocus *) pMessage->pvData;\
        return MemberFunc(pData->hOther, pMessage->bHandled);\
    }

// Sig: HRESULT OnKillFocus(HXUIOBJ hObjGettingFocus, BOOL& bHandled)
#define XUI_ON_XM_KILL_FOCUS(MemberFunc)\
    if (pMessage->dwMessage == XM_KILL_FOCUS)\
    {\
        XUIMessageKillFocus *pData = (XUIMessageKillFocus *) pMessage->pvData;\
        return MemberFunc(pData->hOther, pMessage->bHandled);\
    }

// Sig: HRESULT OnInsertItems(XUIMessageInsertItems *pInsertItemsData, BOOL& bHandled)
#define XUI_ON_XM_INSERT_ITEMS(MemberFunc)\
    if (pMessage->dwMessage == XM_INSERT_ITEMS)\
    {\
        XUIMessageInsDelItems *pData = (XUIMessageInsDelItems *) pMessage->pvData;\
        return MemberFunc(pData, pMessage->bHandled);\
    }

// Sig: HRESULT OnDeleteItems(XUIMessageDeleteItems *pDeleteItemsData, BOOL& bHandled)
#define XUI_ON_XM_DELETE_ITEMS(MemberFunc)\
    if (pMessage->dwMessage == XM_DELETE_ITEMS)\
    {\
        XUIMessageInsDelItems *pData = (XUIMessageInsDelItems *) pMessage->pvData;\
        return MemberFunc(pData, pMessage->bHandled);\
    }

#define XUI_BEGIN_MSG_MAP()\
    HRESULT DispatchMessageMap(XUIMessage *pMessage)\
    {

#define XUI_END_MSG_MAP()\
        return __super::DispatchMessageMap(pMessage);\
    }

typedef HRESULT (APIENTRY *PFN_OBJECT_PROC)(HXUIOBJ hObj, XUIMessage *pMessage, void *pvThis);
typedef HRESULT (APIENTRY *PFN_CREATEINST)(HXUIOBJ hObj, void **ppvObj);
typedef HRESULT (APIENTRY *PFN_DESTROYINST)(void *pvObj);
typedef HRESULT (APIENTRY *PFN_MESSAGE_FILTER)(HXUIOBJ hObj, XUIMessage *pMessage);

////////////////////////////////////////////////////////////////////////////////
// CXuiElementImplBase
// base class used to simplify implementing a XuiElement ObjectProc from C++
// Note that should not be used directly, but rather through CXuiElementImpl
// and other derived classes
////////////////////////////////////////////////////////////////////////////////
class CXuiElementImplBase
{
protected:
    virtual HRESULT ObjectProc(XUIMessage *pMessage)
    {
        return DispatchMessageMap(pMessage);
    }

    virtual HRESULT DispatchMessageMap(XUIMessage * /*pMessage*/)
    {
        return S_OK;
    }

    static HRESULT APIENTRY _ObjectProc(HXUIOBJ /*hObj*/, XUIMessage *pMessage, void *pvThis)
    {
        CXuiElementImplBase *pThis = (CXuiElementImplBase *) pvThis;

        return pThis->ObjectProc(pMessage);
    }

    static const XUIElementPropDef * APIENTRY _GetPropDef(DWORD *pdwCount)
    {
        *pdwCount = 0;
        return NULL;
    }

public:
    // OnCreate is called from the CreateInstance implementation
    // after the m_hObj has been set
    HRESULT OnCreate()
    {
        return S_OK;
    }
};

////////////////////////////////////////////////////////////////////////////////
// CXuiBase
// a class to simplify using the base APIs
////////////////////////////////////////////////////////////////////////////////
class CXuiBase
{
public:
    HXUIOBJ m_hObj;

    CXuiBase()
    {
        m_hObj = NULL;
    }

    // attaching constructor
    CXuiBase(HXUIOBJ hObj)
    {
        Attach(hObj);
    }
    operator HXUIOBJ()
    {
        ASSERT(IsValid());
        return m_hObj;
    }
    CXuiBase& operator =(HXUIOBJ hObj)
    {
        Attach(hObj);
        return *this;
    }
    void Attach(HXUIOBJ hObj)
    {
        m_hObj = hObj;
        ASSERT(IsValid());
    }

    //
    // IsValid
    // Returns TRUE if the object has a NULL handle or has a valid object handle
    //
    BOOL IsValid()
    {
        return (m_hObj == NULL) || IsValidObject();
    }

    //
    // IsValidObject
    // Returns TRUE if the object has a valid handle
    //
    BOOL IsValidObject()
    {
        return XuiHandleIsValid(m_hObj);
    }

    // base APIs
    
    HXUICLASS GetClass()
    {
        return XuiGetObjectClass(m_hObj);
    }
    HRESULT Destroy()
    {
        HRESULT hr = XuiDestroyObject(m_hObj);
        if (SUCCEEDED(hr))
        {
            m_hObj = NULL;
        }
        return hr;
    }

    BOOL IsInstanceOf(HXUICLASS hClass)
    {
        return XuiIsInstanceOf(m_hObj, hClass);
    }
    HXUIOBJ DynamicCast(HXUICLASS hClass)
    {
        return XuiDynamicCast(m_hObj, hClass);
    }
    HRESULT SendMessage(XUIMessage *pMessage)
    {
        return XuiSendMessage(m_hObj, pMessage);
    }
/*
    HRESULT BubbleMessage(XUIMessage *pMessage)
    {
        return XuiBubbleMessage(m_hObj, pMessage);
    }
    HRESULT BroadcastMessage(XUIMessage *pMessage)
    {
        return XuiBroadcastMessage(m_hObj, pMessage);
    }
    HXUIOBJ GetOuter()
    {
        return XuiGetOuter(m_hObj);
    }
*/
    HXUIOBJ GetBase()
    {
        HXUIOBJ hBase = NULL;
        XuiGetBaseObject(m_hObj, &hBase);
        return hBase;
    }
/*
    HRESULT SetTimer(DWORD nId, DWORD nElapse)
    {
        return XuiSetTimer(m_hObj, nId, nElapse);
    }
    HRESULT KillTimer(DWORD nId)
    {
        return XuiKillTimer(m_hObj, nId);
    }
*/
};

////////////////////////////////////////////////////////////////////////////////
// CXuiElement
// a class to simplify using the XuiElement* APIs
////////////////////////////////////////////////////////////////////////////////
class CXuiElement: public CXuiBase
{
public:
    CXuiElement()
    {
    }
    CXuiElement(HXUIOBJ hObj) : CXuiBase(hObj)
    {
    }

/*
    // API wrappers
    HXUIOBJ ElementFromPoint(POINT pt)
    {
        return XuiElementFromPoint(m_hObj, pt);
    }
    void ElementFromPoint(POINT pt, CXuiElement *pElem)
    {
        pElem->m_hObj = XuiElementFromPoint(m_hObj, pt);
    }
    HRESULT AddChild(HXUIOBJ hChild)
    {
        return XuiElementAddChild(m_hObj, hChild);
    }
    HRESULT Unlink()
    {
        return XuiElementUnlink(m_hObj);
    }
*/
    HRESULT GetParent(HXUIOBJ *phParent)
    {
        return XuiElementGetParent(m_hObj, phParent);
    }
    HRESULT GetParent(CXuiElement *pParent)
    {
        return XuiElementGetParent(m_hObj, &pParent->m_hObj);
    }
    HRESULT GetFirstChild(HXUIOBJ *phFirstChild)
    {
        return XuiElementGetFirstChild(m_hObj, phFirstChild);
    }
    HRESULT GetFirstChild(CXuiElement *pFirstChild)
    {
        return XuiElementGetFirstChild(m_hObj, &pFirstChild->m_hObj);
    }
/*
    HRESULT GetLastChild(HXUIOBJ *phLastChild)
    {
        return XuiElementGetLastChild(m_hObj, phLastChild);
    }
    HRESULT GetLastChild(CXuiElement *pLastChild)
    {
        return XuiElementGetLastChild(m_hObj, &pLastChild->m_hObj);
    }
*/
    HRESULT GetNext(HXUIOBJ *phNext)
    {
        return XuiElementGetNext(m_hObj, phNext);
    }
    HRESULT GetNext(CXuiElement *pNext)
    {
        return XuiElementGetNext(m_hObj, &pNext->m_hObj);
    }
/*
    HRESULT GetPrev(HXUIOBJ *phPrev)
    {
        return XuiElementGetPrev(m_hObj, phPrev);
    }
    HRESULT GetPrev(CXuiElement *pPrev)
    {
        return XuiElementGetPrev(m_hObj, &pPrev->m_hObj);
    }
    HRESULT InsertChild(HXUIOBJ hChild, HXUIOBJ hChildPrev, HXUIOBJ hChildNext)
    {
        return XuiElementInsertChild(m_hObj, hChild, hChildPrev, hChildNext);
    }
    HRESULT GetXForm(D3DXMATRIX *pmatXForm)
    {
        return XuiElementGetXForm(m_hObj, pmatXForm);
    }
    HRESULT GetFullXForm(D3DXMATRIX *pmatXForm)
    {
        return XuiElementGetFullXForm(m_hObj, pmatXForm);
    }
*/
    HRESULT GetBounds(float *pfWidth, float *pfHeight)
    {
        return XuiElementGetBounds(m_hObj, pfWidth, pfHeight);
    }
    HRESULT SetBounds(float fWidth, float fHeight)
    {
        return XuiElementSetBounds(m_hObj, fWidth, fHeight);
    }
    HRESULT GetPosition(D3DXVECTOR3 *pvPos)
    {
        return XuiElementGetPosition(m_hObj, pvPos);
    }
    HRESULT SetPosition(const D3DXVECTOR3 *pvPos)
    {
        return XuiElementSetPosition(m_hObj, pvPos);
    }
    HRESULT GetScale(D3DXVECTOR3 *pvScale)
    {
        return XuiElementGetScale(m_hObj, pvScale);
    }
    HRESULT SetScale(const D3DXVECTOR3 *pvScale)
    {
        return XuiElementSetScale(m_hObj, pvScale);
    }
    HRESULT GetRotation(D3DXQUATERNION *pquatRot)
    {
        return XuiElementGetRotation(m_hObj, pquatRot);
    }
    HRESULT SetRotation(const D3DXQUATERNION *pquatRot)
    {
        return XuiElementSetRotation(m_hObj, pquatRot);
    }
    HRESULT GetOpacity(float *pfOpacity)
    {
        return XuiElementGetOpacity(m_hObj, pfOpacity);
    }
    HRESULT SetOpacity(float fOpacity)
    {
        return XuiElementSetOpacity(m_hObj, fOpacity);
    }
    HRESULT SetPivot(const D3DXVECTOR3 *pvPivot)
    {
        return XuiElementSetPivot(m_hObj, pvPivot);
    }
    HRESULT GetPivot(D3DXVECTOR3 *pvPivot)
    {
        return XuiElementGetPivot(m_hObj, pvPivot);
    }
    HRESULT GetId(LPCWSTR *ppszId)
    {
        return XuiElementGetId(m_hObj, ppszId);
    }
/*
    HRESULT GetChildById(LPCWSTR szId, HXUIOBJ *phChild)
    {
        return XuiElementGetChildById(m_hObj, szId, phChild);
    }
    HRESULT GetChildById(LPCWSTR szId, CXuiElement *pChild)
    {
        return XuiElementGetChildById(m_hObj, szId, &pChild->m_hObj);
    }
    BOOL IsDescendant(HXUIOBJ hDescendant)
    {
        return XuiElementIsDescendant(m_hObj, hDescendant);
    }
*/
    HRESULT SetUserData(void *pvUserData)
    {
        return XuiElementSetUserData(m_hObj, pvUserData);
    }
    HRESULT GetUserData(void **ppvUserData)
    {
        return XuiElementGetUserData(m_hObj, ppvUserData);
    }
/*
    HRESULT GetAnchor(UINT *puAnchor)
    {
        return XuiElementGetAnchor(m_hObj, puAnchor);
    }
*/
    BOOL IsShown()
    {
        return XuiElementIsShown(m_hObj);
    }
    HRESULT SetShow(BOOL bShow)
    {
        return XuiElementSetShow(m_hObj, bShow);
    }
/*
    HRESULT BeginRender(XUIMessageRender *pRenderData, XUIRenderStruct *pRenderStruct)
    {
        return XuiElementBeginRender(m_hObj, pRenderData, pRenderStruct);
    }
    HRESULT EndRender(XUIMessageRender *pRenderData, XUIRenderStruct *pRenderStruct)
    {
        return XuiElementEndRender(m_hObj, pRenderData, pRenderStruct);
    }
    HRESULT RenderChildren(XUIMessageRender *pRenderData)
    {
        return XuiElementRenderChildren(m_hObj, pRenderData);
    }
    HRESULT SetBlendMode(XUI_BLEND_MODE nBlendMode)
    {
        return XuiElementSetBlendMode(m_hObj, nBlendMode);
    }
    HRESULT GetBlendMode(XUI_BLEND_MODE *pnBlendMode)
    {
        return XuiElementGetBlendMode(m_hObj, pnBlendMode);
    }
    HRESULT SetColorWriteFlags(DWORD dwColorWriteFlags)
    {
        return XuiElementSetColorWriteFlags(m_hObj, dwColorWriteFlags);
    }
    HRESULT GetColorWriteFlags(DWORD *pdwColorWriteFlags)
    {
        return XuiElementGetColorWriteFlags(m_hObj, pdwColorWriteFlags);
    }
*/
    HRESULT EnableInput(BOOL bEnable)
    {
        return XuiElementEnableInput(m_hObj, bEnable);
    }
    BOOL InputEnabled()
    {
        return XuiElementInputEnabled(m_hObj);
    }
/*
    HRESULT DiscardResources(DWORD dwFlags)
    {
        return XuiElementDiscardResources(m_hObj, dwFlags);
    }
*/
    // element timeline APIs
    HRESULT SetTimeline(XUITimeline *pTimeline)
    {
        return XuiElementSetTimeline(m_hObj, pTimeline);
    }
    HRESULT SetSubtimeline(XUISubtimeline *pSubtimeline, int nIndex)
    {
        return XuiElementSetSubtimeline(m_hObj, pSubtimeline, nIndex);
    }
    HRESULT GetTimeline(XUITimeline **ppTimeline)
    {
        return XuiElementGetTimeline(m_hObj, ppTimeline);
    }
    HRESULT StopTimeline(BOOL bStopChildren)
    {
        return XuiElementStopTimeline(m_hObj, bStopChildren);
    }
    HRESULT PlayTimeline(int nStartFrame, int nInitialFrame, int nEndFrame, BOOL bLoop, BOOL bRecurse)
    {
        return XuiElementPlayTimeline(m_hObj, nStartFrame, nInitialFrame, nEndFrame, bLoop, bRecurse);
    }
    HRESULT FindNamedFrame(LPCWSTR szFrameName, int *pnFrame)
    {
        return XuiElementFindNamedFrame(m_hObj, szFrameName, pnFrame);
    }
/*
    HRESULT DisallowRecursiveTimelineControl(BOOL fDisallow)
    {
        return XuiElementDisallowRecursiveTimelineControl(m_hObj, fDisallow);
    }
*/
    // focus APIs
    HRESULT InitFocus(BYTE UserIndex = XUSER_INDEX_ANY, BOOL bPlayInitialFocus = FALSE)
    {
        return XuiElementInitUserFocus(m_hObj, UserIndex, bPlayInitialFocus);
    }
    HRESULT SetFocus(BYTE UserIndex = XUSER_INDEX_ANY)
    {
        return XuiElementSetUserFocus(m_hObj, UserIndex);
    }
    static HXUIOBJ GetFocus(BYTE UserIndex = XUSER_INDEX_ANY)
    {
        return XuiElementGetUserFocus(UserIndex);
    }
/*
    HRESULT WantFocus(BOOL *pbWantFocus)
    {
        return XuiElementWantFocus(m_hObj, pbWantFocus);
    }
*/
    BOOL HasFocus()
    {
        return XuiElementHasFocus(m_hObj);
    }
/*
    BOOL TreeHasFocus()
    {
        return XuiElementTreeHasFocus(m_hObj);
    }
*/
    HXUIOBJ TreeGetFocus()
    {
        return XuiElementTreeGetFocus(m_hObj);
    }
    BYTE GetFocusUser()
    {
        return XuiElementGetFocusUser(m_hObj);
    }
    static BYTE GetFocusUser(HXUIOBJ hObj)
    {
        return XuiElementGetFocusUser(hObj);
    }
/*
    HRESULT SetPressed(BOOL bPressed = TRUE , BYTE UserIndex = XUSER_INDEX_ANY)
    {
        return XuiElementSetPressed(m_hObj, bPressed, UserIndex);
    }
    static BOOL IgnorePress(BYTE UserIndex = XUSER_INDEX_ANY)
    {
        return XuiElementIgnorePress(UserIndex);
    }
    
    LPCWSTR GetVisualPrefix()
    {
        return XuiElementGetVisualPrefix(m_hObj);
    }
    HRESULT SetVisualPrefix(LPCWSTR szPrefix)
    {
        return XuiElementSetVisualPrefix(m_hObj, szPrefix);
    }
    LPCWSTR GetBasePath()
    {
        return XuiElementGetBasePath(m_hObj);
    }
    HRESULT SetBasePath(LPCWSTR szBasePath)
    {
        return XuiElementSetBasePath(m_hObj, szBasePath);
    }
    static HRESULT SkinChanged(HXUIOBJ hObj)
    {
        return XuiElementSkinChanged(hObj);
    }
    static HRESULT LocaleChanged(HXUIOBJ hObj)
    {
        return XuiElementLocaleChanged(hObj);
    }

    BOOL HitTest(POINT pt)
    {
        return XuiElementHitTest(m_hObj, pt);
    }

    HRESULT ShowMessageBox(LPCWSTR szTitle, LPCWSTR szText, int nButtons, LPCWSTR *pButtonsText)
    {
        return XuiShowMessageBox(m_hObj, szTitle, szText, nButtons, pButtonsText);
    }

    HRESULT ShowMessageBoxEx(LPCWSTR szVisual, HXUIOBJ hParent, LPCWSTR szTitle, LPCWSTR szText, int nButtons, LPCWSTR *pButtonsText, int nFocusButton, DWORD dwFlags, HXUIOBJ* phObj = NULL)
    {
        return XuiShowMessageBoxEx(szVisual, hParent, m_hObj, szTitle, szText, nButtons, pButtonsText, nFocusButton, dwFlags, phObj);
    }

    static HRESULT ShowMessageBox(HXUIOBJ hOwner, LPCWSTR szTitle, LPCWSTR szText, int nButtons, LPCWSTR *pButtonsText)
    {
        return XuiShowMessageBox(hOwner, szTitle, szText, nButtons, pButtonsText);
    }
*/
    CXuiElement& operator =(HXUIOBJ hObj)
    {
        Attach(hObj);
        return *this;
    }
    void Attach(HXUIOBJ hObj)
    {
        m_hObj = hObj;
        ASSERT(IsValid());
        ASSERT(hObj == 0 || XuiDynamicCast(hObj, XuiFindClass(XUI_CLASS_ELEMENT)));
    }
};


typedef enum XUI_CONTROL_LINK
{
    XUI_CONTROL_LINK_NEXT,
    XUI_CONTROL_LINK_PREV,
    XUI_CONTROL_LINK_FIRST_CHILD,
    XUI_CONTROL_LINK_LAST_CHILD,
} XUI_CONTROL_LINK;

////////////////////////////////////////////////////////////////////////////////
// CXuiControl
// a class to simplify using the XuiControlElement* APIs
////////////////////////////////////////////////////////////////////////////////
class CXuiControl : public CXuiElement
{
public:
    CXuiControl()
    {
    }
    CXuiControl(HXUIOBJ hObj) : CXuiElement(hObj)
    {
    }
/*
    BOOL IsEnabled()
    {
        return XuiControlIsEnabled(m_hObj);
    }
*/
    HRESULT SetEnable(BOOL bEnable)
    {
        return XuiControlSetEnable(m_hObj, bEnable);
    }
/*
    BOOL IsPressed()
    {
        return XuiControlIsPressed(m_hObj);
    }
    HRESULT SetPress(BOOL bPress)
    {
        return XuiControlSetPress(m_hObj, bPress);
    }
    HRESULT GetVisual(HXUIOBJ* phVisual)
    {
        return XuiControlGetVisual(m_hObj, phVisual);
    }
    HRESULT DestroyVisual()
    {
        return XuiControlDestroyVisual(m_hObj);
    }
    HRESULT AttachVisual()
    {
        return XuiControlAttachVisual(m_hObj);
    }
    HRESULT PlayStandardVisual()
    {
        return XuiControlPlayStandardVisual(m_hObj);
    }
    HRESULT PlayStandardVisualOnFocusChanging(BOOL bFocus)
    {
        return XuiControlPlayStandardVisualOnFocusChanging(m_hObj, bFocus);
    }
    HRESULT PlayVisualRange(LPCWSTR szBegin, LPCWSTR szInitial, LPCWSTR szEnd)
    {
        return XuiControlPlayVisualRange(m_hObj, szBegin, szInitial, szEnd);
    }
    HRESULT PlayOptionalVisual(LPCWSTR szBegin, LPCWSTR szEnd, LPCWSTR szBeginOverrideFallback = NULL, LPCWSTR szEndOverrideFallback = NULL)
    {
        return XuiControlPlayOptionalVisual(m_hObj, szBegin, szEnd, szBeginOverrideFallback, szEndOverrideFallback);
    }
    HRESULT PlayVisual()
    {
        return XuiControlPlayVisual(m_hObj);
    }
    HRESULT PlayVisualOnFocusChanging(BOOL bGettingFocus)
    {
        return XuiControlPlayVisualOnFocusChanging(m_hObj, bGettingFocus);
    }
    LPCWSTR GetText()
    {
        return XuiControlGetText(m_hObj);
    }
    HRESULT SetText(LPCWSTR szText)
    {
        return XuiControlSetText(m_hObj, szText);
    }
    HRESULT SetImage(LPCWSTR szPath)
    {
        return XuiControlSetImagePath(m_hObj, szPath);
    }
    HRESULT SetImage(HXUIBRUSH hBrush)
    {
        return XuiControlSetImageBrush(m_hObj, hBrush);
    }
    HRESULT SetImage(HXUIOBJ hImage)
    {
        return XuiControlSetImageObject(m_hObj, hImage);
    }
    HRESULT GetImage(LPCWSTR *ppszPath)
    {
        return XuiControlGetImagePath(m_hObj, ppszPath);
    }
    HRESULT GetImage(HXUIBRUSH *phBrush)
    {
        return XuiControlGetImageBrush(m_hObj, phBrush);
    }
    HRESULT GetImage(HXUIOBJ *phImage)
    {
        return XuiControlGetImageObject(m_hObj, phImage);
    }
    int GetItemAssociation()
    {
        return XuiControlGetItemAssociation(m_hObj);
    }
    HRESULT SetItemAssociation(int iItem)
    {
        return XuiControlSetItemAssociation(m_hObj, iItem);
    }
    BOOL WantsUnfocusedInput()
    {
        return XuiControlWantsUnfocusedInput(m_hObj);
    }
    HXUIOBJ GetNavigation(XUI_CONTROL_NAVIGATE eDirection, BOOL bSkipNotEnabled = FALSE, BOOL bSkipNotShown = TRUE)
    {
        return XuiControlGetNavigation(m_hObj, eDirection, bSkipNotEnabled, bSkipNotShown);
    }
    HXUIOBJ GetLink(XUI_CONTROL_LINK nRelationship, BOOL bSkipNotEnabled = FALSE, BOOL bSkipNotShown = TRUE)
    {
        return XuiControlGetLink(m_hObj, nRelationship, bSkipNotEnabled, bSkipNotShown);
    }
    BOOL Press(BYTE UserIndex = XUSER_INDEX_ANY)
    {
        return XuiControlPress(m_hObj, UserIndex);
    }
    BOOL IsNavButton()
    {
        return XuiControlIsNavButton(m_hObj);
    }
    BOOL IsBackButton()
    {
        return XuiControlIsBackButton(m_hObj);
    }
*/
    CXuiControl& operator =(HXUIOBJ hObj)
    {
        Attach(hObj);
        return *this;
    }
    void Attach(HXUIOBJ hObj)
    {
        m_hObj = hObj;
        ASSERT(IsValid());
        ASSERT(hObj == 0 || XuiDynamicCast(hObj, XuiFindClass(XUI_CLASS_CONTROL)));
    }    
};

////////////////////////////////////////////////////////////////////////////////
// CXuiNavButton
// a class to simplify using the XuiNavButton* APIs
////////////////////////////////////////////////////////////////////////////////
class CXuiNavButton : public CXuiControl
{
public:
    CXuiNavButton()
    {
    }
    CXuiNavButton(HXUIOBJ hObj) : CXuiControl(hObj)
    {
    }
/*
    LPCWSTR GetPressPath()
    {
        return XuiNavButtonGetPressPath(m_hObj);
    }
    BOOL GetStayVisible()
    {
        return XuiNavButtonGetStayVisible(m_hObj);
    }
    HRESULT GetTransIndices(UINT *puSrcTransIndex, UINT *puDestTransIndex)
    {
        return XuiNavButtonGetTransIndices(m_hObj, puSrcTransIndex, puDestTransIndex);
    }
    HRESULT GetNavInfo(LPCWSTR *ppszNavPath, BOOL *pbStayVisible, UINT *pnSrcTransIndex, UINT *pnDestTransIndex)
    {    
        return XuiNavButtonGetNavInfo(m_hObj, ppszNavPath, pbStayVisible, pnSrcTransIndex, pnDestTransIndex);
    }
    HRESULT SetNavInfo(LPCWSTR pszNavPath, BOOL bStayVisible, UINT nSrcTransIndex, UINT nDestTransIndex)
    {    
        return XuiNavButtonSetNavInfo(m_hObj, pszNavPath, bStayVisible, nSrcTransIndex, nDestTransIndex);
    }    
*/
    CXuiNavButton& operator =(HXUIOBJ hObj)
    {
        Attach(hObj);
        return *this;
    }
    void Attach(HXUIOBJ hObj)
    {
        m_hObj = hObj;
        ASSERT(IsValid());
        ASSERT(hObj == 0 || XuiDynamicCast(hObj, XuiFindClass(XUI_CLASS_NAVBUTTON)));
    }    
};

class CXuiNavButtonImpl : public CXuiElementImplBase, public CXuiNavButton
{
protected:
};

////////////////////////////////////////////////////////////////////////////////
// CXuiScene
// a class to simplify using the XuiScene* APIs
////////////////////////////////////////////////////////////////////////////////
class CXuiScene : public CXuiControl
{
public:
    CXuiScene()
    {
    }
    CXuiScene(HXUIOBJ hObj) : CXuiControl(hObj)
    {
    }
    HXUIOBJ GetBackScene()
    {
        return XuiSceneGetBackScene(m_hObj);
    }
    void GetBackScene(CXuiElement *pBackScene)
    {
        pBackScene->Attach(XuiSceneGetBackScene(m_hObj));
    }
/*
    void SetBackScene(HXUIOBJ hBackScene, CXuiElement *pOldBackScene)
    {
        pOldBackScene->Attach(XuiSceneSetBackScene(m_hObj, hBackScene));
    }
    static HRESULT SceneCreate(LPCWSTR szBasePath, LPCWSTR szScenePath, HXUIOBJ* phScene, void* pvInitData = NULL)
    {
        return XuiSceneCreate(szBasePath, szScenePath, pvInitData, phScene);
    }
    static HRESULT SceneCreate(LPCWSTR szBasePath, LPCWSTR szScenePath, CXuiElement *pScene, void* pvInitData = NULL)
    {
        return XuiSceneCreate(szBasePath, szScenePath, pvInitData, &pScene->m_hObj);
    }
    HRESULT SceneCreate(LPCWSTR szScenePath, HXUIOBJ* phScene, void* pvInitData = NULL)
    {
        return XuiSceneCreate(GetBasePath(), szScenePath, pvInitData, phScene);
    }
    HRESULT SceneCreate(LPCWSTR szScenePath, CXuiElement *pScene, void* pvInitData = NULL)
    {
        return XuiSceneCreate(GetBasePath(), szScenePath, pvInitData, &pScene->m_hObj);
    }
    static HRESULT NavigateFirst(HXUIOBJ hParent, HXUIOBJ hFirst, BYTE UserIndex = XUSER_INDEX_FOCUS)
    {
        return XuiSceneNavigateFirst(hParent, hFirst, UserIndex);
    }
    HRESULT NavigateForward(HXUIOBJ hFwd, BOOL bStayVisible = FALSE, BYTE UserIndex = XUSER_INDEX_FOCUS)
    {
        return XuiSceneNavigateForward(m_hObj, bStayVisible, hFwd, UserIndex);
    }
    HRESULT NavigateBack(BYTE UserIndex = XUSER_INDEX_FOCUS)
    {
        HXUIOBJ hBack = GetBackScene();
        if (!hBack)
            return S_FALSE;
        return XuiSceneNavigateBack(m_hObj, hBack, UserIndex);
    }
    HRESULT NavigateBack(HXUIOBJ hBack, BYTE UserIndex = XUSER_INDEX_FOCUS)
    {
        return XuiSceneNavigateBack(m_hObj, hBack, UserIndex);
    }
    HRESULT NavigateBackToFirst(BYTE UserIndex = XUSER_INDEX_FOCUS)
    {
        return XuiSceneNavigateBackToFirst(m_hObj, UserIndex);
    }
    HRESULT InterruptTransitions()
    {
        return XuiSceneInterruptTransitions(m_hObj);
    }
    HRESULT PlayToTransition()
    {
        return XuiScenePlayToTransition(m_hObj);
    }
    HRESULT PlayFromTransition(DWORD dwTransAction)
    {
        return XuiScenePlayFromTransition(m_hObj, dwTransAction);
    }
    HRESULT PlayBackToTransition()
    {
        return XuiScenePlayBackToTransition(m_hObj);
    }
    HRESULT PlayBackFromTransition()
    {
        return XuiScenePlayBackFromTransition(m_hObj);
    }
    HRESULT SetTransIndex(DWORD dwTransType, UINT uTransIndex)
    {
        return XuiSceneSetTransIndex(m_hObj, dwTransType, uTransIndex);
    }
    BOOL IsInTransition()
    {
        return XuiSceneIsInTransition(m_hObj);
    }    
    int GetCurSel()
    {
        return XuiSceneGetCurSel(m_hObj, NULL);
    }
    int GetCurSel(HXUIOBJ *phItem)
    {
        return XuiSceneGetCurSel(m_hObj, phItem);
    }
    int GetCurSel(CXuiElement *pItemElem)
    {
        return XuiSceneGetCurSel(m_hObj, &pItemElem->m_hObj);
    }
    HRESULT SetCurSel(int iItem)
    {
        return XuiSceneSetCurSel(m_hObj, iItem);
    }
    HXUIOBJ GetItemControl(int iItem)
    {
        return XuiSceneGetItemControl(m_hObj, iItem);
    }    
*/
    CXuiScene& operator =(HXUIOBJ hObj)
    {
        Attach(hObj);
        return *this;
    }
    void Attach(HXUIOBJ hObj)
    {
        m_hObj = hObj;
        ASSERT(IsValid());
        ASSERT(hObj == 0 || XuiDynamicCast(hObj, XuiFindClass(XUI_CLASS_SCENE)));
    }
};

class CXuiSceneImpl : public CXuiElementImplBase, public CXuiScene
{
protected:
};


////////////////////////////////////////////////////////////////////////////////
// CXuiTabScene
// a class to simplify using the XuiTabScene* APIs
////////////////////////////////////////////////////////////////////////////////
class CXuiTabScene : public CXuiScene
{
public:
    CXuiTabScene()
    {
    }
    CXuiTabScene(HXUIOBJ hObj) : CXuiScene(hObj)
    {
    }
    HRESULT EnableTabbing(BOOL bEnable)
    {
        return XuiTabSceneEnableTabbing(m_hObj, bEnable);
    }
    HRESULT GotoNext()
    {
        return XuiTabSceneGotoNext(m_hObj);
    }
    HRESULT GotoPrev()
    {
        return XuiTabSceneGotoPrev(m_hObj);
    }
    HRESULT Goto(UINT uTab, BOOL bSetFocus=TRUE)
    {
        return XuiTabSceneGoto(m_hObj, uTab, bSetFocus);
    }
    UINT GetCount()
    {
        return XuiTabSceneGetCount(m_hObj);
    }
/*
    BOOL CanUserTab()
    {
        return XuiTabSceneCanUserTab(m_hObj);
    }
*/
    UINT GetCurrentTab(HXUIOBJ* phTab = NULL)
    {
        return XuiTabSceneGetCurrentTab(m_hObj, phTab);
    }
    CXuiTabScene& operator =(HXUIOBJ hObj)
    {
        Attach(hObj);
        return *this;
    }
    void Attach(HXUIOBJ hObj)
    {
        m_hObj = hObj;
        ASSERT(IsValid());
        ASSERT(hObj == 0 || XuiDynamicCast(hObj, XuiFindClass(XUI_CLASS_TABSCENE)));
    }    
};

class CXuiTabSceneImpl : public CXuiElementImplBase, public CXuiTabScene
{
protected:
};



class  CXuiList : public CXuiControl
{
public:
	CXuiList(){}
	virtual ~CXuiList(){}

};

class CXuiControlImpl : public CXuiElementImplBase, public CXuiControl
{
protected:
};

class CXuiListImpl : public CXuiElementImplBase, public CXuiList
{
protected:

	int				mNumItems;
	int				mCurSel;

public:

	CXuiListImpl(void)
	{
		mNumItems = 0;
		mCurSel = -1;
	}

	unsigned int	GetCurSel();
	HRESULT			SetCurSel( int index );

    int GetTopItem()
    {
        return XuiListGetTopItem(m_hObj);
    }
    HRESULT SetTopItem(int iItem)
    {
        return XuiListSetTopItem(m_hObj, iItem);
    }
    int GetVisibleItemCount()
    {
        return XuiListGetVisibleItemCount(m_hObj);
    }


	HRESULT			InsertItems( int slot, int nSlots );
	HRESULT			DeleteItems( int slot, int nSlots );

	bool			TreeHasFocus();

};

class CXuiListItem : public CXuiElement {};
class CXuiComboBox : public CXuiControl {};

struct XUIImageInfo
{
//    DECLARE_XUI_ALLOC()
    UINT                 Width;
    UINT                 Height;
    UINT                 Depth;
    UINT                 MipLevels;
    UINT                 ImageFileFormat;   // D3D9:D3DXIMAGE_FILEFORMAT -or- D3DX10_IMAGE_FILE_FORMAT
#ifndef XUI_USE_D3D10
    D3DFORMAT            Format;
    D3DRESOURCETYPE      ResourceType;
#else
    UINT                 Format;         // D3D9:D3DFORMAT -or- D3D10:DXGI_FORMAT
    UINT                 ResourceType;   // D3D9:D3DRESOURCETYPE -or- D3D10:D3D10_RESOURCE_DIMENSION
#endif
};

