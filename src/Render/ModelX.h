#pragma once

#include "GameEffect.h"
#include "Camera3d.h"
#include "Util\Events.h"
#include "Util\CRC.h"
#include <map>

#define MAX_NUM_MATERIALS 16
#define DEFAULT_ANIMATION_TRANSITION_TIME 0.25f

struct ModelMatrixFixupEnum
{
	enum Enum
	{
		None,
		LeftToRightHanded_X,
		LeftToRightHanded_Y,
		LeftToRightHanded_Z,
		TEMP_TOWN_TRANSFORM,
		Other
	};
};
typedef ModelMatrixFixupEnum::Enum ModelMatrixFixup;

typedef std::vector<class ModelX*> ModelXList;
typedef std::vector<class ModelXInstance*> ModelXInstanceList;
typedef std::vector<CRC> AnimationList;

//-----------------------------------------------------------------------------

class ModelXInstance
{
public:
	ModelXInstance( class ModelX *modelArchetype );
	~ModelXInstance();

	void Draw( const Camera3d &camera, const Matrix *rotation );
	void Draw( const Camera3d &camera, const Matrix *rotation, Vector4 tint , Vector4 colorScale );

	// returns the duration of the new animation or zero on failure
	float SetAnimation( CRC name, float transtransitionTime = DEFAULT_ANIMATION_TRANSITION_TIME );
	AnimationList GetAnimations();

	void SetOverrideTexture( int materialID, IDirect3DTexture9 * texture, int textureChannel); //set null to remove.
	IDirect3DTexture9 * GetOverrideTexture( int materialID , int textureChannel);

	void SetOverrideEffect( int materialID, GameEffect * effect );
	GameEffect * GetOverrideEffect( int materialID );

	ATG::Sphere GetBoundingSphere();

private:
	ID3DXAnimationController *m_animController;
	ModelX *m_modelArchetype;
	int m_currentAnimTrack;
	float m_lastAnimUpdateTime;

	int GetOverideKey( int materialID , int textureChannel ) { return materialID | ( textureChannel << 16 ); };

	typedef std::map< int, IDirect3DTexture9 *> TextureMap_t; // the key is encoded
	TextureMap_t m_textureOverride;

	typedef std::map< int, GameEffect *> EffectMap_t;
	EffectMap_t m_effectOverride;
};

//-----------------------------------------------------------------------------

class ModelX
{
public:		// Functions ------------------------------------------------------

	ModelX();
	virtual ~ModelX();

	bool IsLoaded() const;
	void SetEffect(GameEffect* fx);

	// queues the file to be loaded by background thread
	bool Load( const char *modelName );

	// called by loading thread
	bool ThreadLoad( const void* buffer, unsigned bufferSize );
	// called by main thread
	bool FinishLoad( const void* buffer, unsigned bufferSize );

	void Draw( const Camera3d &camera, const Matrix *rotation, ModelXInstance * instance, Vector4 tint , Vector4 colorScale );
	void Draw( const Camera3d &camera, const Matrix *rotation);

	ID3DXAnimationController* CloneAnimController();
	int GetAnimationSetIndex( CRC animationName );
	AnimationList GetAnimations();

	bool IsMaterialTinted( int materialIndex ) { return m_tintMaterial[materialIndex]; }

	ATG::Sphere GetBoundingSphere()
	{
		ATG::Sphere sphere;
		sphere.Center.x = m_boundingSphereCenter.x;
		sphere.Center.y = m_boundingSphereCenter.y;
		sphere.Center.z = m_boundingSphereCenter.z;
		sphere.Radius = m_boundingSphereRadius;
		return sphere;
	}

private:	// Functions ------------------------------------------------------
	void Update();
	void DrawFrame( const Camera3d &camera, ModelXInstance * instance, LPD3DXFRAME pFrame );
	void DrawMeshContainer( const Camera3d &camera, ModelXInstance * instance, LPD3DXMESHCONTAINER pMeshContainerBase, LPD3DXFRAME pFrameBase );
	void UpdateFrameMatrices( LPD3DXFRAME pFrameBase, LPD3DXMATRIX pParentMatrix );

protected:	// Variables ------------------------------------------------------

#ifndef RETAIL_BUILD
	CharString<128> m_filename;
#endif

	GameEffect* m_effect;
	bool m_loaded;

	Vector3 m_boundingSphereCenter;		// Center of bounding sphere of object
	float m_boundingSphereRadius;		// Radius of bounding sphere of object

	LPD3DXFRAME m_frameRoot;
	ID3DXAnimationController* m_animController;
	std::map<CRC, int> m_animLookup;

	Matrix m_world;

	bool m_tintMaterial[ MAX_NUM_MATERIALS ];
};


//=============================================================================
// ModelX Inline implementation
//=============================================================================
inline bool ModelX::IsLoaded() const
{
	return m_loaded;
}

inline void ModelX::SetEffect(GameEffect* fx)
{
	m_effect = fx;
}

inline void ModelX::Draw( const Camera3d &camera, const Matrix *rotation)
{
	static Vector4 White(1,1,1,1);
	Draw( camera,  rotation, NULL, White, White );
}


//=============================================================================
// ModelXInstance Inline implementation
//=============================================================================
inline void ModelXInstance::Draw( const Camera3d &camera, const Matrix *rotation )
{
	static Vector4 white(1,1,1,1);
	Draw( camera, rotation, white, white );
}

inline ATG::Sphere ModelXInstance::GetBoundingSphere()
{
	return m_modelArchetype->GetBoundingSphere();
}

inline AnimationList ModelXInstance::GetAnimations()
{
	return m_modelArchetype->GetAnimations();
}
