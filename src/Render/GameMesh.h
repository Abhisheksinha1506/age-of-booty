#pragma once

#include "ATG\AtgApp.h"
#include "ATG\AtgMesh.h"
#include "GameEffect.h"

class GameMesh: public ATG::Mesh
{
public:

	GameEffect* m_effect;

	GameMesh()
	{
		m_effect = NULL;
	}

	void SetEffect(GameEffect* fx)
	{
		m_effect = fx;
	}

    BOOL RenderCallback( DWORD dwSubset, const ATG::MESH_SUBSET* pSubset, DWORD dwFlags )
    {
		if (m_effect != NULL)
		{
			D3DBaseTexture* txm = D3DDevice_GetTexture(ATG::g_pd3dDevice,0);
			m_effect->SetTexture(txm);
			Camera3d* camera = Global.GetActiveCamera();
			XMMATRIX view = camera->ViewMatrix();
			XMMATRIX proj = camera->ProjectionMatrix();
			m_effect->SetupView(m_matWorld, view, proj); //ActiveCamera->ViewMatrix(), ActiveCamera->ProjectionMatrix());
		}
        return TRUE;
    }
};

