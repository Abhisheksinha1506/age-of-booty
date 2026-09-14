#pragma once

#include "BaseFacet.h"
#include "Render\ModelX.h"

class Camera3d;

//=============================================================================
// The main purpose of RenderableFacet is to keep track of the viewable
// representation of an entity.  The object's position and orientation are
// stored in the BaseEntity and passed into the Draw function here.  When
// BaseEntity tries to draw, it looks to see if it has a RenderableFacet.
// If it does, RenderableFacet::Draw is called, if not the Entity doesn't draw.
//=============================================================================
class RenderableFacet : public BaseFacet
{
	DEFINE_CLASS_ID( RenderableFacet );

public:

	RenderableFacet( ModelXList *models );
	virtual ~RenderableFacet();

public: // Public member functions

	void Draw( const Camera3d &camera, const Matrix *transform = NULL );
	void SetModels( ModelXList *models );
	int GetNumModels()
	{
		return (int)m_models.size();
	}
	void SetModelIndex( int index )
	{
		if( (unsigned int)index >= m_models.size() )
		{
			ERROR( "Index out of range!" );
			index = 0;
		}
		m_modelTransforms.clear();
		m_modelIndicies.clear();
		m_modelIndicies.push_back( index );
	}
	void AddModelIndex( int index )
	{
		if( (unsigned int)index < m_models.size() )
		{
			m_modelIndicies.push_back( index );
		}
		else
		{
			ERROR( "Index out of range!" );
		}
	}
	void SetModelTransform( int index, const Matrix &transform )
	{
		while( index >= (int)m_modelTransforms.size() )
		{
			m_modelTransforms.push_back( Matrix::Identity );
		}
		m_modelTransforms[ index ] = transform;
	}
 
	void SetModelOverrideTexture( int index, int materialID, IDirect3DTexture9 * texture, int textureChannel )
	{
		if( index < (int)m_models.size() )
		{
			m_models[index]->SetOverrideTexture( materialID, texture, textureChannel);
		}
	};

	void SetModelOverrideEffect( int index, int materialID, GameEffect * effect )
	{
		if( index < (int)m_models.size() )
		{
			m_models[index]->SetOverrideEffect( materialID, effect);
		}
	}

	// Returns duration of new animation.  -1 if animation already playing, 0 if animation not found
	float SetAnimation( const char* animName );

	void SetColor (Vector4 color)
	{
		m_colorize = color;
	}

	void SetColorScale( Vector4 colorScale )
	{
		m_colorScale = colorScale;
	}
	
	void SetFlash(bool bSetting)
	{
		m_bFlash = bSetting;
	}

	void SetHighlight(PlayerId id)
	{
		if(id.Id < MAX_PLAYERS)
			m_HighlighTimer[id.Id] = 0.5f;
	}

	bool IsInvisible() const
	{
		return m_invisible;
	}
	void SetInvisible(byte state)
	{
		switch (state)
		{
		case 0:
			m_invisible = false;
			m_bFlash = false;
			break;
		case 1:
			m_invisible = true;
			m_bFlash = false;
			break;
		case 2:
			m_invisible = false;
			m_bFlash = true;
			break;
		default:
			ERROR("invalid state");
			break;
		}
	}

private:

	ModelXInstanceList m_models;
	std::vector<unsigned int> m_modelIndicies;
	std::vector<Matrix> m_modelTransforms;
	CRC m_currentAnimation;

	// Todo: team colors?
	// Todo: need to set colors for certain sub-models or materials?
	Vector4 m_colorize;//team colors

	bool m_invisible; // GhostShip
	bool m_bFlash;//flashes the color scale, used to highlight an object in a standard way
	float m_HighlighTimer[MAX_PLAYERS];//highlights the object as being the cusor focus
	Vector4 m_colorScale;//used to highlight and object, multiplied by the color
};


//=============================================================================
// Inline implementation
//=============================================================================
