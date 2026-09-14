#pragma once
#include "FxEntity.h"

//-----------------------------------------------------------------------------

class EffectArchetype : public FxEntity
{
public:
	EffectArchetype()
	{
		m_maxLife = -1; // not calculated
	}

	void AddEmitter(const char* emitterName)
	{
		CrcValue crc = CRC32(emitterName);
		m_emitterList.push_back(crc);
	}

	void SetProperty(char* line, int lineSize);

	unsigned NumEmitters() const
	{
		return m_emitterList.size();
	}
	CrcValue GetEmitter(unsigned index)
	{
		if (index < m_emitterList.size())
		{
			return m_emitterList[index];
		}
		return CRC::Invalid;
	}

	float GetLifetime();

protected:
	RFX_BEGIN(EffectArchetype)
		// nothing?
	RFX_END(EffectArchetype)
private:
	float m_maxLife; // longest life of all emitters
	std::vector<CrcValue>	m_emitterList;
};
