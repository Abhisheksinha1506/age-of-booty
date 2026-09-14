#pragma once

//#include <fxl.h>
#include "ATG\AtgUtil.h"

class IRenderable
{
public:
	virtual void Render() = 0;
};

//-----------------------------------------------------------------------------

class GameEffect
{
protected:

    // FX objects
    FXLEffect*  m_effect;

public:

	GameEffect ()
	{
		m_effect = NULL;
	}

	~GameEffect();

	bool IsValid() const
	{
		return (m_effect != NULL);
	}

	bool Load (const char* fname);

	FXLHANDLE GetTechniqueHandle( const char *  name )
	{
		assert( m_effect );
		return m_effect->GetTechniqueByName(name);
	}

	FXLHANDLE GetParameterHandle(const char* name)
	{
		assert(m_effect);
		FXLHANDLE parm;
		parm = m_effect->GetParameterByName(NULL, name);
		return parm;
	}

	void SetIntByName (const char* name, int value)
	{
		FXLHANDLE parm;
		parm = m_effect->GetParameterByName(NULL, name);
		HRESULT hr = m_effect->SetInt(parm, value);
		assert( SUCCEEDED(hr) );
	}

	void SetFloatByName(const char* name, float value)
	{
		FXLHANDLE parm;
		parm = m_effect->GetParameterByName(NULL, name);
		HRESULT hr = m_effect->SetFloat(parm, value);
		assert( SUCCEEDED(hr) );
	}

	void SetVector(FXLHANDLE parm, FXLVECTOR vec)
	{
		HRESULT hr = m_effect->SetVector(parm, &vec);
		assert( SUCCEEDED(hr) );
	}

	void SetVectorByName(const char* name, FXLVECTOR vec)
	{
		FXLHANDLE parm;
		parm = m_effect->GetParameterByName(NULL, name);
		HRESULT hr = m_effect->SetVector(parm, &vec);
		assert( SUCCEEDED(hr) );
	}

	void SetMatrix (FXLHANDLE parm, XMMATRIX* mat) // FXLMATRIX*
	{
//XXX		Debug::Assert((int(mat)&15) == 0, "alignment error!");
		HRESULT hr = m_effect->SetMatrix(parm, mat);
		assert( SUCCEEDED(hr) );
	}
	void SetMatrixByName(const char* name, XMMATRIX* mat) // FXLMATRIX*
	{
		FXLHANDLE parm;
		parm = m_effect->GetParameterByName(NULL, name);
//XXX		Debug::Assert((int(mat)&15) == 0, "alignment error!");
		HRESULT hr = m_effect->SetMatrix(parm, mat);
		assert( SUCCEEDED(hr) );	
	}

	void SetMatrixArray (const char* name, const D3DMATRIX *pMat, int count)
	{
		FXLHANDLE parm;
		parm = m_effect->GetParameterByName(NULL, name);
		//m_effect->SetMatrixArrayF4x4(parm, (float*)pMat, count);
		HRESULT hr = m_effect->SetMatrixArray(parm, (const D3DXMATRIX *)pMat, count);
		assert( SUCCEEDED(hr) );
	}

	void SetTexture(D3DBaseTexture* txm, const char* tag="xTexture")
	{
		if (m_effect != NULL)
		{
			FXLHANDLE parm;
			parm = m_effect->GetParameterByName(NULL, tag);
			HRESULT hr = m_effect->SetTexture( parm, txm );
			assert( SUCCEEDED(hr) );
			//m_effect->SetSampler(parm, txm);
		}
	}

	void Commit()
	{
		if (m_effect != NULL)
		{
			m_effect->CommitChanges();
		}
	}

	void SetupView(XMMATRIX world, XMMATRIX view, XMMATRIX proj);

	// debug function
	void Enumerate();

	// flags are passed to BeginTechnique()
	void Render (IRenderable* draw, int technique_flags=0);
	void Render (IRenderable* draw, FXLHANDLE technique, int technique_flags);

	inline void PreDeviceReset(void)
	{
		if ( m_effect )
		{
			m_effect->OnLostDevice();
		}
	}
	inline void PostDeviceReset(void)
	{
		if ( m_effect )
		{
			m_effect->OnResetDevice();
		}
	}
};


//-----------------------------------------------------------------------------

struct EffectParameter
{
	FXLHANDLE m_handle;

	GameEffect* m_effect;
	const char* m_string;

	EffectParameter()
	{
		m_handle = NULL;
		m_effect = NULL;
		m_string = NULL;
	}

	void Update(GameEffect* effect, const char* name)
	{
		if (effect != m_effect || name != m_string) // Note: must use same exact string pointer!
		{
			m_effect = effect;
			m_string = name;
			m_handle = effect->GetParameterHandle( name );
		}
	}
};

struct MatrixHandle : public EffectParameter
{
	void SetMatrix(XMMATRIX* matrix)
	{
		m_effect->SetMatrix(m_handle, matrix);
	}
};

struct VectorHandle : public EffectParameter
{
	void SetVector(FXLVECTOR vec)
	{
		m_effect->SetVector(m_handle, vec);
	}
};

//

