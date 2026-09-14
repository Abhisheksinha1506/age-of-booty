#include "stdafx.h"
#include "ModelX.h"
#include "Camera3d.h"
#include "AllocateHierarchy.h"
#include "Util\FileLoader.h"
#include "Modes\ViewMode.h"

UINT                    g_NumBoneMatricesMax = 0;
D3DXMATRIXA16*          g_pBoneMatrices = NULL;

static FXLHANDLE g_boneTechnique[5] = {0};

HRESULT SetupBoneMatrixPointers( LPD3DXFRAME pFrame, LPD3DXFRAME pRootFrame = NULL );

static Vector4 s_tint;//used to colorize particular facegroups with the team color
static Vector4 s_colorScale;//used to colorize the entire object
static Vector4 s_white(1,1,1,1);

MatrixHandle BasicView;
MatrixHandle BasicWorld;
MatrixHandle BasicProjection;
VectorHandle BasicEyePosition;
MatrixHandle SkinViewProj;
VectorHandle BasicTint;
VectorHandle SkinTint;
VectorHandle BasicAmbient;
VectorHandle SkinAmbient;


//-----------------------------------------------------------------------------
// ModelXInstance
//-----------------------------------------------------------------------------
ModelXInstance::ModelXInstance( ModelX *modelArchetype )
{
	ASSERT( modelArchetype->IsLoaded() );
	m_modelArchetype = modelArchetype;
	m_animController = modelArchetype->CloneAnimController();
	if ( m_animController )
	{
		m_animController->ResetTime();
	}
	m_currentAnimTrack = 0;
	m_lastAnimUpdateTime = Global.GetElapsedGameTime();
	SetAnimation( CRC("Idle") );
}

ModelXInstance::~ModelXInstance()
{
	if( m_animController != NULL )
	{
		m_animController->Release();
	}
}


void ModelXInstance::Draw( const Camera3d &camera, const Matrix *rotation, Vector4 tint, Vector4 colorScale )
{
	if( m_animController != NULL )
	{
		float current_time = Global.GetElapsedGameTime();
		
	#ifndef RETAIL_BUILD // no ViewMode in RETAIL_BUILD
		if( Global.GetActiveMode()->GetClassId() == ViewMode::StaticClassId() )
		{
			current_time = Global.GetTime();
		}
	#endif //RETAIL_BUILD

		// TODO: Optimization - Use cached frame matricies if no time has passed?
		{
			// Animation callback could be useful if we want to tie events to animations
			LPD3DXANIMATIONCALLBACKHANDLER AdvanceTimeCallback = NULL;

			float delta_time = current_time - m_lastAnimUpdateTime;
			delta_time = Math::Max( 0.0f, delta_time );
			m_animController->AdvanceTime( delta_time, AdvanceTimeCallback );
			m_lastAnimUpdateTime = current_time;
		}
	}
	m_modelArchetype->Draw( camera, rotation, this, tint, colorScale );
}

// Returns duration of new animation
float ModelXInstance::SetAnimation( CRC name, float transtransitionTime )
{
	// Early out if no animation controller
	if( m_animController == NULL )
	{
		// Setting animation on a model instance that doesn't have animations
		return 0;
	}

	int anim_index = m_modelArchetype->GetAnimationSetIndex( name );
	if( anim_index < 0 )
	{
		WARNING( "Couldn't find animation: %s\n", name.Name );
		return 0;
	}

	float current_time = (float)m_animController->GetTime();

    DWORD new_track = ( m_currentAnimTrack == 0 ? 1 : 0 );

	// Set the animation on the new track
    LPD3DXANIMATIONSET pAS;
	m_animController->GetAnimationSet( anim_index, &pAS );
    m_animController->SetTrackAnimationSet( new_track, pAS );
	float duration = (float)pAS->GetPeriod();
    pAS->Release();

    m_animController->UnkeyAllTrackEvents( m_currentAnimTrack );
    m_animController->UnkeyAllTrackEvents( new_track );

//
// NOTE: CALLING KeyTrack*() with a StartTime or Duration of 0.0f will cause AdvanceTime() to hang.
//
// Why oh why?
//
	current_time = __max( 0.01f, current_time );
	transtransitionTime = __max( 0.01f, transtransitionTime );
#if 1
    m_animController->KeyTrackEnable( m_currentAnimTrack, FALSE, current_time + transtransitionTime );
    m_animController->KeyTrackSpeed( m_currentAnimTrack, 0.0f, current_time, transtransitionTime, D3DXTRANSITION_LINEAR );
    m_animController->KeyTrackWeight( m_currentAnimTrack, 0.0f, current_time, transtransitionTime, D3DXTRANSITION_LINEAR );
    m_animController->SetTrackEnable( new_track, TRUE );
    m_animController->KeyTrackSpeed( new_track, 1.0f, current_time, transtransitionTime, D3DXTRANSITION_LINEAR );
    m_animController->KeyTrackWeight( new_track, 1.0f, current_time, transtransitionTime, D3DXTRANSITION_LINEAR );
	m_animController->KeyTrackPosition( new_track, 0.0f, current_time );
#else
    m_animController->SetTrackEnable( m_currentAnimTrack, FALSE );
    m_animController->SetTrackSpeed( m_currentAnimTrack, 0.0f );
    m_animController->SetTrackWeight( m_currentAnimTrack, 0.0f );
    m_animController->SetTrackEnable( new_track, TRUE );
    m_animController->SetTrackSpeed( new_track, 1.0f  );
    m_animController->SetTrackWeight( new_track, 1.0f  );
	m_animController->SetTrackPosition( new_track, 0.0f );
#endif


    m_currentAnimTrack = new_track;

	return duration;
}

void ModelXInstance::SetOverrideTexture( int materialID, IDirect3DTexture9 * texture, int textureChannel)
{
	if(texture)
	{
		m_textureOverride[ GetOverideKey( materialID, textureChannel ) ] = texture;
	}
	else
	{
		m_textureOverride.erase( GetOverideKey( materialID, textureChannel ) );
	}
}

IDirect3DTexture9 * ModelXInstance::GetOverrideTexture( int materialID, int textureChannel )
{
	TextureMap_t::iterator iter = m_textureOverride.find( GetOverideKey( materialID, textureChannel ) );
	if( iter != m_textureOverride.end() )
	{
		return (*iter).second;
	}
	return NULL;
}

void ModelXInstance::SetOverrideEffect( int materialID, GameEffect * effect )
{
	if(effect)
	{
		m_effectOverride[ materialID ] = effect;
	}
	else
	{
		m_effectOverride.erase( materialID );
	}
}

GameEffect * ModelXInstance::GetOverrideEffect( int materialID )
{
	EffectMap_t::iterator iter = m_effectOverride.find( materialID );
	if( iter != m_effectOverride.end() )
	{
		return (*iter).second;
	}
	return NULL;
}

//-----------------------------------------------------------------------------
// FileTask
//-----------------------------------------------------------------------------

class LoadModelX : public FileTask
{
private:
	class ModelX* m_model;
public:
	LoadModelX(ModelX* m, const char* fname)
	{
		m_model = m;
		SetName(fname);
	}
	void Perform()
	{
		const char* fname = GetFilename();
		HANDLE hFile = CreateFileA( fname, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
		if (hFile != INVALID_HANDLE_VALUE)
		{
			DWORD fsize = GetFileSize(hFile, NULL);

			DWORD bytes = 0;
			void* buffer = malloc(fsize);
			if (buffer != NULL)
			{
				BOOL rd = ReadFile(hFile, buffer, fsize, &bytes, NULL);
				if ((rd==TRUE) && (fsize==bytes))
				{
					Debug::Print("LoadModel (%s) = %d bytes.\n", fname, fsize);

					// Todo: can more work be done by thread?
					m_model->ThreadLoad( buffer, bytes );

					this->SetBuffer(buffer,bytes);
					this->SetSuccess();
				}
				else
				{
					Debug::Print("Load (%s) ReadFile failed\n", fname);
					this->SetFailed();
					::free( buffer );
				}
			}
			else
			{
				Debug::Print("Load (%s) buffer alloc failed\n", fname);
				this->SetFailed();
				::free( buffer );
			}
			CloseHandle(hFile);
		}
		else
		{
			Debug::Print("Load (%s) CreateFile failed\n", fname);
			this->SetFailed();
		}
	}
	void TaskFinish()
	{
		m_model->FinishLoad( Buffer(), BufferSize() );
	}
	void TaskFailed()
	{
		WARNING( "Failed to load file \"%s\"", GetFilename() );
		Global.DirtyDiscError();
	}
};

//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------


class ModelXSkinnedRenderable : public IRenderable
{
public:
	ModelXSkinnedRenderable(LPD3DXMESH mesh, UINT iAttrib)
	{
		m_mesh = mesh;
		m_attrib = iAttrib;
	}

	virtual void Render()
	{
		if( m_mesh )
		{
			// draw the subset with the current world matrix palette and material state
			m_mesh->DrawSubset( m_attrib );
		}
	}

private:
	LPD3DXMESH m_mesh;
	UINT m_attrib;
};


class ModelXStaticRenderable : public IRenderable
{
public:
	ModelXStaticRenderable(ModelX *model, ModelXInstance * instance, D3DXMESHCONTAINER_DERIVED *meshContainer, int iMaterial)
	{
		m_model = model;
		m_meshContainer = meshContainer;
		m_instance = instance;
		m_iMaterial = iMaterial;
	}

	virtual void Render()
	{
		m_meshContainer->MeshData.pMesh->DrawSubset(m_iMaterial);
	}

private:
	ModelX *m_model;
	D3DXMESHCONTAINER_DERIVED *m_meshContainer;
	ModelXInstance * m_instance;
	int m_iMaterial;
};


//-----------------------------------------------------------------------------
// ModelX
//-----------------------------------------------------------------------------

int gModelLoads = 0;
int gModelFrees = 0;

ModelX::ModelX()
{
	m_effect = NULL;
	m_loaded = false;

	m_boundingSphereCenter = Vector3::Zero;
	m_boundingSphereRadius = 0.0f;

	m_frameRoot = NULL;
	m_animController = NULL;

	ZeroMemory( m_tintMaterial, sizeof(bool) * countof(m_tintMaterial) );

	m_world = Matrix::Identity;
}

void FreeFrameRecursive( LPD3DXFRAME frame )
{
	AllocateHierarchy Alloc;

	LPD3DXFRAME f = frame;
	while ( f )
	{
		if ( f->pMeshContainer )
		{
			Alloc.DestroyMeshContainer( f->pMeshContainer );
		}

		if ( f->pFrameFirstChild )
		{
			FreeFrameRecursive( f->pFrameFirstChild );
		}

		LPD3DXFRAME nextFrame = f->pFrameSibling;

		Alloc.DestroyFrame( f );

		f = nextFrame;
	}
}

ModelX::~ModelX()
{
	gModelFrees++;

//	Functor<ModelX> func(this, &ModelX::OnTimerCallback);
//	Timing.PerFrame.Cancel( func );

	// Todo: release effect?
	m_effect = NULL;
	m_loaded = false;

	if ( m_frameRoot )
	{
		FreeFrameRecursive( m_frameRoot );
		m_frameRoot = NULL;
	}
}

//-----------------------------------------------------------------------------

bool ModelX::Load(const char* modelName)
{
	Debug::Print( "Queue load %s\n", modelName );

	char filename[MAX_PATH];
	sprintf(filename,"Models\\%s.x",modelName);

	// Todo: avoid dynamic alloc?
	LoadModelX* task = new LoadModelX(this, filename);

	bool ok = FileLoader.AddTask( task );
	if (!ok)
	{
		return false;
	}

#ifndef RETAIL_BUILD
	m_filename = filename;
#endif

	ZeroMemory( m_tintMaterial, sizeof(bool) * countof(m_tintMaterial) );

	// TODO: Move this out into data.  Tileset maybe?  Ideally this info should
	//       be attached to the material.
	if( (stricmp(modelName, "Pirates_Lair") == 0 ) )
	{
		m_tintMaterial[1] = true;
	}

	return true;
}

//-----------------------------------------------------------------------------

bool ModelX::ThreadLoad( const void* buffer, unsigned bufferSize )
{
	// Todo: can't do any more work here unless thread owns device?

	// ERR[D3D]: To properly transition the D3D device object between threads,
	// the other thread will have to call ReleaseThreadOwnership and
	// the current thread will have to call AcquireThreadOwnership.

	return true;
}

bool ModelX::FinishLoad( const void* buffer, unsigned bufferSize )
{
	TickTimer ticks;
	ticks.Start();

	if (buffer == NULL)
	{
		// Load failed.
		return false;
	}

	DisableFPUExceptions();

	D3DDevice *device = Global.GetDevice();

	GameEffect *skin = Global.GetSkinnedEffect();
	g_boneTechnique[0] = skin->GetTechniqueHandle( "OneBone" );	// just in case something has zero bones...
	g_boneTechnique[1] = skin->GetTechniqueHandle( "OneBone" );
	g_boneTechnique[2] = skin->GetTechniqueHandle( "TwoBones" );
	g_boneTechnique[3] = skin->GetTechniqueHandle( "ThreeBones" );
	g_boneTechnique[4] = skin->GetTechniqueHandle( "FourBones" );

	AllocateHierarchy Alloc;

	HRESULT hr = D3DXLoadMeshHierarchyFromXInMemory( buffer, bufferSize, D3DXMESH_MANAGED, device,
											 &Alloc, NULL, &m_frameRoot, &m_animController );

	ASSERT( SUCCEEDED(hr) );
	if( SUCCEEDED(hr) )
	{
		hr = SetupBoneMatrixPointers( m_frameRoot );
		ASSERT( SUCCEEDED(hr) );
		if( SUCCEEDED(hr) )
		{
			hr = D3DXFrameCalculateBoundingSphere( m_frameRoot, &m_boundingSphereCenter, &m_boundingSphereRadius );
			ASSERT( SUCCEEDED(hr) );
		}
	}

	m_loaded = SUCCEEDED(hr);

#ifndef RETAIL_BUILD
	const char* fname = m_filename.c_str();
#else
	const char* fname = "file"; // generic text
#endif
	char msg[256];
	sprintf(msg, "Finish loading %s (%d)", fname, bufferSize);
	ticks.Stop( msg );

#ifndef NDEBUG
	EnableFPUExceptions();
#endif

	gModelLoads++;

	return m_loaded;
}

//-----------------------------------------------------------------------------

void ModelX::Update()
{
	// Todo: handle not finished loading?
	if (m_frameRoot)
	{
		// If this model has animations, they are advanced by the ModelXInstance

		UpdateFrameMatrices( m_frameRoot, NULL );
	}
}

//--------------------------------------------------------------------------------------
// Called to render a mesh in the hierarchy
//--------------------------------------------------------------------------------------
void ModelX::DrawMeshContainer( const Camera3d &camera, ModelXInstance * instance, LPD3DXMESHCONTAINER pMeshContainerBase, LPD3DXFRAME pFrameBase )
{
    HRESULT hr;
	IDirect3DDevice9 *pd3dDevice = Global.GetDevice();
    D3DXMESHCONTAINER_DERIVED *pMeshContainer = (D3DXMESHCONTAINER_DERIVED*)pMeshContainerBase;
    D3DXFRAME_DERIVED *pFrame = (D3DXFRAME_DERIVED*)pFrameBase;
    UINT iAttrib;
    LPD3DXBONECOMBINATION pBoneComb;

    UINT iMatrixIndex;
    UINT iPaletteEntry;
    D3DXMATRIXA16 matTemp;

	// first check for skinning
    if (pMeshContainer->pSkinInfo != NULL)
    {
		GameEffect *skin_effect = Global.GetSkinnedEffect();
        pBoneComb = reinterpret_cast<LPD3DXBONECOMBINATION>(pMeshContainer->pBoneCombinationBuf->GetBufferPointer());
        for (iAttrib = 0; iAttrib < pMeshContainer->NumAttributeGroups; iAttrib++)
        { 
            // first calculate all the world matrices
            for (iPaletteEntry = 0; iPaletteEntry < pMeshContainer->NumPaletteEntries; ++iPaletteEntry)
            {
                iMatrixIndex = pBoneComb[iAttrib].BoneId[iPaletteEntry];
                if (iMatrixIndex != UINT_MAX)
                {
					D3DXMATRIX* boneMatrix = &g_pBoneMatrices[iPaletteEntry];
                    D3DXMatrixMultiply(boneMatrix, &pMeshContainer->pBoneOffsetMatrices[iMatrixIndex], pMeshContainer->ppBoneMatrixPtrs[iMatrixIndex]);
					D3DXMatrixMultiply(boneMatrix, boneMatrix, (D3DXMATRIX*)&m_world);
                }
            }
			skin_effect->SetMatrixArray( "mWorldMatrixArray", g_pBoneMatrices, pMeshContainer->NumPaletteEntries );

            // Sum of all ambient and emissive contribution
			int material_index = pBoneComb[iAttrib].AttribId;
            D3DXCOLOR color1(pMeshContainer->pMaterials[material_index].MatD3D.Ambient);
            D3DXCOLOR color2(.25, .25, .25, 1.0);
            D3DXCOLOR ambEmm;
            D3DXColorModulate(&ambEmm, &color1, &color2);
            ambEmm += D3DXCOLOR(pMeshContainer->pMaterials[material_index].MatD3D.Emissive);
			ambEmm.a = __min( ambEmm.a, 1 );

            // set material color properties 
			skin_effect->SetVectorByName( "MaterialDiffuse", *(Vector4*)&(pMeshContainer->pMaterials[material_index].MatD3D.Diffuse));
			skin_effect->SetVectorByName( "MaterialAmbient", *(Vector4*)&ambEmm );

			if( IsMaterialTinted( material_index ) )
			{
				SkinTint.SetVector( s_tint * s_colorScale );
				SkinAmbient.SetVector( Config.TintedAmbientVector * s_colorScale );
			}
			else
			{
				SkinTint.SetVector( s_colorScale);
				SkinAmbient.SetVector( Config.DefaultAmbientVector * s_colorScale );
			}

            // setup the material of the mesh subset - REMEMBER to use the original pre-skinning attribute id to get the correct material id
			IDirect3DTexture9 * overrideTexture = NULL;
			if(instance)
				overrideTexture = instance->GetOverrideTexture( material_index, 0 );
			if( overrideTexture )
			{
				//V( pd3dDevice->SetTexture( 0, overrideTexture ) );
				skin_effect->SetTexture( overrideTexture );
			}
			else
			{
				//V( pd3dDevice->SetTexture( 0, pMeshContainer->ppTextures[material_index] ) );
				skin_effect->SetTexture( pMeshContainer->ppTextures[material_index] );
			}

            // Pick the technique based on number of bone weights per vertex
			int num_bones = pMeshContainer->NumInfl;
			ASSERT( num_bones >= 1 && num_bones <= 4 );
			FXLHANDLE technique = g_boneTechnique[num_bones];

            // Start the effect now all parameters have been updated
			ModelXSkinnedRenderable renderable( pMeshContainer->MeshData.pMesh, iAttrib );
			IRenderable *r = &renderable;

			int render_flags = 0;
			skin_effect->Render(r, technique, render_flags);
        }
    }
    else  
    {
		for( UINT iMaterial = 0; iMaterial < pMeshContainer->NumMaterials; iMaterial++ )
		{
			GameEffect * overrideEffect = NULL;
			if( instance )
				overrideEffect = instance->GetOverrideEffect( iMaterial );
			if ( overrideEffect )
			{
				//override effects need to follow the same basic layout at basic, but we need to do things by string
				if( IsMaterialTinted(iMaterial) )
				{
					overrideEffect->SetVectorByName( "Colorize", s_tint * s_colorScale );
					overrideEffect->SetVectorByName( "AmbientColor", Config.TintedAmbientVector * s_colorScale );
				}
				else
				{
					overrideEffect->SetVectorByName( "Colorize", s_colorScale );
					overrideEffect->SetVectorByName( "AmbientColor", Config.DefaultAmbientVector * s_colorScale );
				}

				//using the texture channel index is not ideal, we should be using the texture by name.
				for(int textureChannel = 0; textureChannel < 4; ++textureChannel )
				{
					IDirect3DTexture9 * overrideTexture = NULL;
					if(instance)
						overrideTexture = instance->GetOverrideTexture( iMaterial, textureChannel );
					if( overrideTexture )
					{
						//pd3dDevice->SetTexture( textureChannel, overrideTexture );
						overrideEffect->SetTexture( overrideTexture );
					}
					else if (textureChannel == 0) //use the model provided texture
					{
						//pd3dDevice->SetTexture( textureChannel, pMeshContainer->ppTextures[iMaterial] );
						overrideEffect->SetTexture( pMeshContainer->ppTextures[iMaterial] );
					}
					else
					{
						pd3dDevice->SetTexture( textureChannel, NULL );
					}
				}
				XMMATRIX xmw = pFrame->CombinedTransformationMatrix;
				xmw = xmw * m_world;
				overrideEffect->SetMatrixByName( "World", &xmw );

				XMMATRIX view = camera.ViewMatrix();
				XMMATRIX proj = camera.ProjectionMatrix();

				overrideEffect->SetMatrixByName( "View", &view );
				overrideEffect->SetMatrixByName( "Projection", &proj );
				overrideEffect->SetVectorByName( "EyePosition", camera.GetPosition() );
				overrideEffect->SetFloatByName( "AnimTime", fmod( Global.GetElapsedGameTime(), 100.0f ) );

				overrideEffect->Commit();

				ModelXStaticRenderable renderable( this, instance, pMeshContainer, iMaterial );
				IRenderable *r = &renderable;
				overrideEffect->Render( r );
			}
			else
			{
				GameEffect *fx = Global.GetBasicEffect();

				if( IsMaterialTinted(iMaterial) )
				{
					BasicTint.SetVector( s_tint * s_colorScale );
					BasicAmbient.SetVector( Config.TintedAmbientVector * s_colorScale );
				}
				else
				{
					BasicTint.SetVector( s_colorScale );
					BasicAmbient.SetVector( Config.DefaultAmbientVector * s_colorScale );
				}
				
				IDirect3DTexture9 * overrideTexture = NULL;
				if(instance)
					overrideTexture = instance->GetOverrideTexture( iMaterial, 0 );
				if( overrideTexture )
				{
					//pd3dDevice->SetTexture( 0, overrideTexture );
					fx->SetTexture( overrideTexture );
				}
				else
				{
					//pd3dDevice->SetTexture( 0, pMeshContainer->ppTextures[iMaterial] );
					fx->SetTexture( pMeshContainer->ppTextures[iMaterial] );
				}

				XMMATRIX xmw = pFrame->CombinedTransformationMatrix;
				xmw = xmw * m_world;
		//fx->SetMatrix( "World", xmw );
				BasicWorld.Update(fx, "World");
				BasicWorld.SetMatrix( &xmw );

				ModelXStaticRenderable renderable( this, instance, pMeshContainer, iMaterial );
				IRenderable *r = &renderable;
				fx->Render( r );
			}
		}
    }
}


//--------------------------------------------------------------------------------------
// Called to render a frame in the hierarchy
//--------------------------------------------------------------------------------------
void ModelX::DrawFrame( const Camera3d &camera, ModelXInstance * instance, LPD3DXFRAME pFrame )
{
    LPD3DXMESHCONTAINER pMeshContainer;

    pMeshContainer = pFrame->pMeshContainer;
    while (pMeshContainer != NULL)
    {
        DrawMeshContainer( camera, instance, pMeshContainer, pFrame );

        pMeshContainer = pMeshContainer->pNextMeshContainer;
    }

    if (pFrame->pFrameSibling != NULL)
    {
        DrawFrame( camera, instance, pFrame->pFrameSibling);
    }

    if (pFrame->pFrameFirstChild != NULL)
    {
        DrawFrame( camera, instance, pFrame->pFrameFirstChild );
    }
}

//-----------------------------------------------------------------------------

void ModelX::Draw( const Camera3d &camera, const Matrix *transform, ModelXInstance * instance, Vector4 tint , Vector4 colorScale )
{
	if (m_frameRoot == NULL)
	{
		return; // Todo: model is not finished loading?
	}

	Update();
	D3DDevice *device = Global.GetDevice();

	// TODO: Can we avoid setting up both the basic effect and the skin effect?
	// Note: ATG stores texture in D3D state registers
	GameEffect *fx = Global.GetBasicEffect();
	GameEffect *skin_effect = Global.GetSkinnedEffect();

	// Todo: if we sort draws by effect... can we avoid redundant parameter sets?
	BasicView.Update(fx, "View");
	BasicProjection.Update(fx, "Projection");
	BasicEyePosition.Update(fx, "EyePosition");
	BasicTint.Update(fx, "Colorize");
	BasicAmbient.Update(fx, "AmbientColor");

	m_world = *transform;
	XMMATRIX view = camera.ViewMatrix();
	XMMATRIX proj = camera.ProjectionMatrix();
	XMMATRIX vp = view * proj;

	BasicView.SetMatrix(&view);
	BasicProjection.SetMatrix(&proj);
	BasicEyePosition.SetVector( camera.GetPosition() );

	SkinViewProj.Update( skin_effect, "mViewProj" );
	SkinTint.Update( skin_effect, "Colorize" );
	SkinAmbient.Update( skin_effect, "AmbientColor" );
	SkinViewProj.SetMatrix( &vp );

	// Both the static mesh and skinned mesh rendering look at s_tint
	// to decide what color to tint what is being drawn
	s_tint = tint;
	s_colorScale = colorScale;

    // Begin the scene
//XXX    if( SUCCEEDED( device->BeginScene() ) )
    {
		DrawFrame( camera, instance, m_frameRoot );
//XXX        device->EndScene();
    }
}

//-----------------------------------------------------------------------------

ID3DXAnimationController* ModelX::CloneAnimController()
{
	ID3DXAnimationController* clone = NULL;

	if( m_animController != NULL )
	{
		m_animController->CloneAnimationController(
			m_animController->GetMaxNumAnimationOutputs(),
			m_animController->GetMaxNumAnimationSets(),
			m_animController->GetMaxNumTracks(),
			m_animController->GetMaxNumEvents(),
			&clone );
	}

	return clone;
}

//--------------------------------------------------------------------------------------

int ModelX::GetAnimationSetIndex( CRC animationName )
{
	if( m_animController == NULL )
	{
		return -1;
	}
	
	std::map<CRC,int>::iterator it = m_animLookup.find( animationName );
	if( it != m_animLookup.end() )
	{
		return it->second;
	}

    HRESULT hr;
    LPD3DXANIMATIONSET pAS;
    int dwRet = -1;

    for( DWORD i = 0; i < m_animController->GetNumAnimationSets(); ++ i )
    {
        hr = m_animController->GetAnimationSet( i, & pAS );
        if( FAILED( hr ) )
            continue;

		
        if( pAS->GetName() && (strcmp(pAS->GetName(), animationName.Name) == 0) )
        {
            dwRet = i;
            pAS->Release();
            break;
        }

        pAS->Release();
    }

	m_animLookup[ animationName ] = dwRet;

    return dwRet;
}

AnimationList ModelX::GetAnimations()
{
	AnimationList anims;
	if( m_animController == NULL )
	{
		// Early out if no animation controller
		return anims;
	}

	HRESULT hr;
    LPD3DXANIMATIONSET pAS;
    for( DWORD i = 0; i < m_animController->GetNumAnimationSets(); ++ i )
    {
        hr = m_animController->GetAnimationSet( i, & pAS );
        if( FAILED( hr ) )
            continue;

		CRC name_crc = pAS->GetName();
		m_animLookup[ name_crc ] = i;
		anims.push_back( name_crc );

        pAS->Release();
    }
	return anims;
}

//--------------------------------------------------------------------------------------
// Called to setup the pointers for a given bone to its transformation matrix
//--------------------------------------------------------------------------------------
HRESULT SetupBoneMatrixPointersOnMesh( LPD3DXMESHCONTAINER pMeshContainerBase, LPD3DXFRAME pRootFrame )
{
    UINT iBone, cBones;
    D3DXFRAME_DERIVED *pFrame;

    D3DXMESHCONTAINER_DERIVED *pMeshContainer = (D3DXMESHCONTAINER_DERIVED*)pMeshContainerBase;

    // if there is a skinmesh, then setup the bone matrices
    if (pMeshContainer->pSkinInfo != NULL)
    {
        cBones = pMeshContainer->pSkinInfo->GetNumBones();

        pMeshContainer->ppBoneMatrixPtrs = new D3DXMATRIX*[cBones];
        if (pMeshContainer->ppBoneMatrixPtrs == NULL)
            return E_OUTOFMEMORY;

        for (iBone = 0; iBone < cBones; iBone++)
        {
            pFrame = (D3DXFRAME_DERIVED*)D3DXFrameFind( pRootFrame, pMeshContainer->pSkinInfo->GetBoneName(iBone) );
            if (pFrame == NULL)
                return E_FAIL;

            pMeshContainer->ppBoneMatrixPtrs[iBone] = &pFrame->CombinedTransformationMatrix;
        }
    }

    return S_OK;
}


//--------------------------------------------------------------------------------------
// Called to setup the pointers for a given bone to its transformation matrix
//--------------------------------------------------------------------------------------
HRESULT SetupBoneMatrixPointers( LPD3DXFRAME pFrame, LPD3DXFRAME pRootFrame )
{
	if( pRootFrame == NULL )
	{
		pRootFrame = pFrame;
	}

    HRESULT hr;

    if (pFrame->pMeshContainer != NULL)
    {
        hr = SetupBoneMatrixPointersOnMesh(pFrame->pMeshContainer, pRootFrame);
        if (FAILED(hr))
            return hr;
    }

    if (pFrame->pFrameSibling != NULL)
    {
        hr = SetupBoneMatrixPointers(pFrame->pFrameSibling, pRootFrame);
        if (FAILED(hr))
            return hr;
    }

    if (pFrame->pFrameFirstChild != NULL)
    {
        hr = SetupBoneMatrixPointers(pFrame->pFrameFirstChild, pRootFrame);
        if (FAILED(hr))
            return hr;
    }

    return S_OK;
}


//--------------------------------------------------------------------------------------
// update the frame matrices
//--------------------------------------------------------------------------------------

void ModelX::UpdateFrameMatrices( LPD3DXFRAME pFrameBase, LPD3DXMATRIX pParentMatrix )
{
    D3DXFRAME_DERIVED *pFrame = (D3DXFRAME_DERIVED*)pFrameBase;

    if (pParentMatrix != NULL)
        D3DXMatrixMultiply(&pFrame->CombinedTransformationMatrix, &pFrame->TransformationMatrix, pParentMatrix);
    else
        pFrame->CombinedTransformationMatrix = pFrame->TransformationMatrix;

    if (pFrame->pFrameSibling != NULL)
    {
        UpdateFrameMatrices(pFrame->pFrameSibling, pParentMatrix);
    }

    if (pFrame->pFrameFirstChild != NULL)
    {
        UpdateFrameMatrices(pFrame->pFrameFirstChild, &pFrame->CombinedTransformationMatrix);
    }
}
