#include "stdafx.h"
#include "EffectArchetype.h"
#include "ParticleManager.h"
#include "Util\Parse.h"

//-----------------------------------------------------------------------------

float EffectArchetype::GetLifetime()
{
	if (m_maxLife == -1) // not calculated yet?
	{
		m_maxLife = 0; // default = unlimited
		for (unsigned i=0; i<m_emitterList.size(); ++i)
		{
			CrcValue id = m_emitterList[i];
			EmitterArchetype* arch = ParticleManager.FindEmitter(id);
			if (arch != NULL)
			{
				float life = arch->GetEmitterLifeTotal();
				m_maxLife = max(life,m_maxLife);
			}
		}
	}
	return m_maxLife;
}

//-----------------------------------------------------------------------------

void EffectArchetype::SetProperty(char* line, int lineSize)
{
	Parse::StrList words = Parse::Split(line, lineSize, " \t=,");
	Parse::StrList::iterator it = words.begin();
	if (it != words.end())
	{
		const char* prop = *it++;
		const char* value = (it != words.end()) ? *it++ : "";
		if (stricmp(prop,"Name") == 0)
		{
			SetName(value);
		}
		else if (stricmp(prop,"Emitter") == 0)
		{
#ifndef RETAIL_BUILD
			CrcValue eid = CRC32(value);
			if (ParticleManager.FindEmitter(eid) == NULL)
			{
				ERROR("Unknown particle emitter = %s\n", value);
			}
#endif
			AddEmitter(value);
		}
	}
}
