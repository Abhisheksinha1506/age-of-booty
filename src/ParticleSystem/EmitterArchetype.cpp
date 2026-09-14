#include "stdafx.h"
#include "EmitterArchetype.h"
#include "Util\Parse.h"

FxCurve<int>* EmitterArchetype::GetCurveInt(const char* prop)
{
	return NULL;
}

FxCurve<float>* EmitterArchetype::GetCurveFloat(const char* prop)
{
	if (stricmp(prop,"Emit.Speed") == 0) return &m_emitSpeed;
	if (stricmp(prop,"Particle.Size") == 0) return &m_size;
#if 1 // temp support for old files
	if (stricmp(prop,"Particle.A") == 0) return &m_alpha;
#endif
	if (stricmp(prop,"Particle.Alpha") == 0) return &m_alpha;
	return NULL;
}

FxCurve<XRGB>* EmitterArchetype::GetCurveRGB(const char* prop)
{
	if (stricmp(prop,"Particle.RGB") == 0) return &m_color;
	return NULL;
}

void EmitterArchetype::SetProperty(char* line, int lineSize)
{
	Parse::StrList words = Parse::Split(line, lineSize, " \t=,");
	Parse::StrList::iterator it = words.begin();
	if (it != words.end())
	{
		const char* prop = *it++;
		// Custom handlers
		if (stricmp(prop,"Name") == 0)
		{
			const char* value = (it != words.end()) ? *it++ : "";
			SetName(value);
			return;
		}
		else if (stricmp(prop,"Emit.Shape") == 0)
		{
			const char* value = (it != words.end()) ? *it++ : "";
			m_emitShape = ToShape(value);
			return;
		}
		else if (stricmp(prop,"Emit.Offset") == 0)
		{
			const char* xx = (it != words.end()) ? *it++ : "";
			const char* yy = (it != words.end()) ? *it++ : "";
			const char* zz = (it != words.end()) ? *it++ : "";
			m_emitOffset.x = (float)atof(xx);
			m_emitOffset.y = (float)atof(yy);
			m_emitOffset.z = (float)atof(zz);
			m_emitOffset.w = 0;
			return;
		}

		// Curve handler
		FxCurve<int>* intCurve = GetCurveInt(prop);
		FxCurve<float>* floatCurve = GetCurveFloat(prop);
		FxCurve<XRGB>* colorCurve = GetCurveRGB(prop);
		if (intCurve || floatCurve || colorCurve)
		{
			const char* vlist[CURVE_POINTS];
			for (int i=0; i<CURVE_POINTS; ++i)
			{
				if (it != words.end())
				{
					vlist[i] = *it++;
				}
				else
				{
					WARNING("insufficient curve points\n");
					vlist[i] = "0";
				}
			}
			if (intCurve)
			{
				intCurve->SetProperty(vlist);
			}
			else if (floatCurve)
			{
				floatCurve->SetProperty(vlist);
			}
			else if (colorCurve)
			{
				colorCurve->SetProperty(vlist);
			}
			return;
		}
		// Default handler
		const char* value = (it != words.end()) ? *it++ : "";
		ReflectBase::SetValue(prop,value);
	}
}

