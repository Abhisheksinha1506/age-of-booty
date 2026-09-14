#pragma once
#include "ParticleSystem\ParticleManager.h"

//-----------------------------------------------------------------------------

class EffectList
{
public:
	~EffectList()
	{
		DestroyAll();
	}
	void DestroyAll()
	{
		if (!m_fxList.empty())
		{
			for (unsigned i=0; i<m_fxList.size(); ++i)
			{
				ParticleEffect* fx = m_fxList[i];
				m_fxList[i] = NULL;
				fx->UnlockPointer();
				ParticleManager.DestroyEffect(fx);
			}
			m_fxList.clear();
		}
	}
	ParticleEffect* GetSingleEffect()
	{
		if (!m_fxList.empty())
		{
			ASSERT(m_fxList.size() == 1);
			return m_fxList[0];
		}
		return NULL;
	}
	void SetTransform(const Matrix& mat)
	{
		for (unsigned i=0; i<m_fxList.size(); ++i)
		{
			ParticleEffect* fx = m_fxList[i];
			fx->SetTransform(mat);
		}
	}
	void Add(ParticleEffect* fx)
	{
		if (fx != NULL)
		{
			fx->LockPointer(); // notify manager we're keeping a pointer
			m_fxList.push_back(fx);
		}
	}
private:
	// Todo: use EffectPointer but it needs to support copy constructor safely?
	std::vector< ParticleEffect* > m_fxList;
};