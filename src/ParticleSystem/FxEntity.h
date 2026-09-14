#pragma once
#include "Util\String.h"
#include "Util\Reflect.h"

//-----------------------------------------------------------------------------

struct XRGB
{
public:
	byte x,r,g,b;
public:
	int ToInt()
	{
		return (r<<16)|(g<<8)|(b);
	}
	void SetInt(int color)
	{
		x = 0;
		r = (color >> 16) & 255;
		g = (color >> 8) & 255;
		b = (color >> 0) & 255;
	}
};

//-----------------------------------------------------------------------------

#define CURVE_POINTS 7

template <typename Type> struct FxCurve
{
public:

	inline void SetProperty(const char* vlist[CURVE_POINTS]);

    Type Lerp(int a, int b, float t) const
    {
        if (a < (CURVE_POINTS-1))
        {
            return m_list[a] + (Type)((m_list[b] - m_list[a]) * t);
        }
        return (Type)m_list[a];
    }

	Type Read(float t) const
	{
		ASSERT(t >= 0 && t <= 1.0f);
		if (CURVE_POINTS > 1)
		{
			const float dt = 1.0f / (CURVE_POINTS-1);
			const float inv_dt = (CURVE_POINTS-1);
			int index = (int)(t * inv_dt);
			Type result = Lerp(index, index + 1, (t - dt * index) * inv_dt);
			return result;
		}
		return 0;
	}

private:

	Type m_list[CURVE_POINTS];
};

//-----------------------------------------------------------------------------

inline int LerpInt(int a, int b, float t)
{
	return a + (int)((b-a)*t);
}

template<> XRGB FxCurve<XRGB>::Read(float t) const
{
	ASSERT(t >= 0 && t <= 1.0f);
	const float dt = 1.0f / (CURVE_POINTS-1);
	const float inv_dt = (CURVE_POINTS-1);
	int index = (int)(t * inv_dt);
	int a = max(0,index);
	a = min(a,CURVE_POINTS-1);
	int b = min(index+1,CURVE_POINTS-1);
	float pick = (t - dt * index) * inv_dt;
	XRGB result;
	result.x = 0;
	result.r = LerpInt(m_list[a].r, m_list[b].r, pick);
	result.g = LerpInt(m_list[a].g, m_list[b].g, pick);
	result.b = LerpInt(m_list[a].b, m_list[b].b, pick);
	return result;
}

template<> void FxCurve<int>::SetProperty(const char* vlist[CURVE_POINTS])
{
	for (int i=0; i<countof(m_list); ++i)
	{
		int num = atoi( vlist[i] );
		m_list[i] = num;
	}
}

template<> void FxCurve<float>::SetProperty(const char* vlist[CURVE_POINTS])
{
	for (int i=0; i<countof(m_list); ++i)
	{
		float num = (float)atof( vlist[i] );
		m_list[i] = num;
	}
}

template<> void FxCurve<XRGB>::SetProperty(const char* vlist[CURVE_POINTS])
{
	for (int i=0; i<countof(m_list); ++i)
	{
		int num = atoi( vlist[i] );
		m_list[i].SetInt(num);
	}
}

//-----------------------------------------------------------------------------

class FxEntity : public ReflectBase
{
private:
	CrcValue		m_id;
	CharString<32>	m_name;
public:
	FxEntity()
	{
		m_id = 0;
	}
	bool IsValid() const
	{
		return (m_id != 0);
	}
	void SetName(const char* effectName)
	{
		m_id = CRC32(effectName);
		m_name = effectName;
	}
	const char* GetName() const
	{
		return m_name;
	}
	CrcValue GetId() const
	{
		return m_id;
	}
};

//-----------------------------------------------------------------------------

#define EFX_INT(Name,Var,Value) { Name, CLASS_OFFSET(Type,Var), Int, Value },
#define EFX_FLOAT(Name,Var,Value) { Name, CLASS_OFFSET(Type,Var), Float, Value },
