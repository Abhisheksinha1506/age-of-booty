#include "stdafx.h"
#include "RenderableFacet.h"
#include "Render\Camera3d.h"
#include "Render\ModelX.h"

//=============================================================================

RenderableFacet::RenderableFacet( ModelXList *models )
	:BaseFacet()
{
	SetModels( models );
	m_colorize = Vector4(1,1,1,1);
	m_colorScale = Vector4(1,1,1,1);
	m_bFlash = false;
	memset(m_HighlighTimer,0,sizeof(m_HighlighTimer));
	m_invisible = false;
}

RenderableFacet::~RenderableFacet()
{
	for( int i = 0; i < (int)m_models.size(); i++ )
	{
		delete m_models[i];
	}
	m_models.clear();
}

void RenderableFacet::SetModels( ModelXList *models )
{
	for( int i = 0; i < (int)models->size(); i++ )
	{
		m_models.push_back( new ModelXInstance((*models)[i]) );
	}
}

void RenderableFacet::Draw( const Camera3d &camera, const Matrix *transform )
{
	if (m_invisible)
	{
		return;
	}
	Vector4 colorScaleFinal = m_colorScale;
	if(m_bFlash) //handle the flashing effect
	{
		float intensity = fmod(Global.GetElapsedGameTime(),1.0f); //1 second interval
		intensity -= 0.5f;//re center
		intensity = abs(intensity);//loop it
		intensity = 1.1f+(intensity*2.0f);
		colorScaleFinal *= intensity;
	}
	int playerId = -1; // invalid
	PlayerFacet* pf = camera.GetPlayerFacet();
	if (pf != NULL)
	{
		playerId = pf->GetPlayerId().Id;
	}
	else if (Game.EditorMode)
	{
		playerId = 0; // fakeId to allow highlights in map editor
	}
	if(unsigned(playerId) < MAX_PLAYERS)
	{
		float htime = m_HighlighTimer[playerId];
		if(htime > 0.0f) //handles the highlight states
		{
			// use time before decrement to avoid any flicker while full
			float scale = 1.0f + 2 * htime * htime;
			colorScaleFinal *= scale; // scale intensity from 1.0 to 1.5 times
			m_HighlighTimer[playerId] = htime - Global.GetDT();
		}
	}
	if( m_modelIndicies.empty() )
	{
		ModelXInstance *model = m_models[0];
		model->Draw( camera, transform, m_colorize, colorScaleFinal );
	}
	else
	{
		int count = (int)m_modelIndicies.size();
		int transform_count = (int)m_modelTransforms.size();
		for( int i = 0; i < count; i++ )
		{
			ModelXInstance *model = m_models[m_modelIndicies[i]];
			if( i < transform_count )
			{
				Matrix t = (*transform) * m_modelTransforms[i];
				model->Draw( camera, &t, m_colorize, colorScaleFinal );
			}
			else
			{
				model->Draw( camera, transform, m_colorize, colorScaleFinal );
			}
		}
	}
}

// Returns duration of new animation.  -1 if animation already playing, 0 if animation not found
float RenderableFacet::SetAnimation( const char *animName )
{
	CRC new_anim( animName );
	if( new_anim == m_currentAnimation )
	{
		return -1;
	}

	float duration = 0.0f;
	int count = (int)m_modelIndicies.size();

	if( count == 0 )
	{
		// If ModelIndicies is empty, assume there's still one model
		duration = m_models[0]->SetAnimation( new_anim );
	}
	else
	{
		for( int i = 0; i < count; i++ )
		{
			int index = m_modelIndicies[i];
			float new_duration = m_models[index]->SetAnimation( new_anim );
			duration = Math::Max( duration, new_duration );
		}
	}

	m_currentAnimation = new_anim;

	return duration;
}
