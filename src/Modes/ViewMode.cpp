#include "stdafx.h"
#include "ViewMode.h"

#ifndef RETAIL_BUILD
#include "TitleMode.h"
#include "Render\Camera3d.h"
#include "Render\ModelX.h"
#include "World\Tileset.h"
#include "ATG\AtgInput.h"
#include "World\World.h"

static float m_fAngle = 0.0f;
ModelXInstanceList m_models;
bool m_ignoreNextInput = true;
AnimationList m_anims;

void ViewMode::UpdateCamera()
{
	D3DDevice* device = Global.GetDevice();
	Viewport vport;
	device->GetViewport(&vport);
	m_camera.SetViewport( vport );
	m_camera.Update();
}

//-----------------------------------------------------------------------------

ViewMode::ViewMode()
{
	m_spin = false;
	m_meshIndex = 0;
	m_animIndex = 0;
}

ViewMode::~ViewMode()
{
}

//-----------------------------------------------------------------------------

void ViewMode::Begin()
{
	GameMode::Begin();

	std::vector<Tile*> tiles;
	Tileset.GetTiles( tiles );

	m_models.clear();

	for (unsigned i=0; i<tiles.size(); i++)
	{
		Tile* tile = tiles[i];
		for( unsigned j = 0; j < tile->m_models.size(); j++ )
		{
			m_models.push_back( new ModelXInstance(tile->m_models[j]) );
		}
	}

	m_camera.SnapToTarget( VECTOR::Zero );
}

void ViewMode::End()
{
}

//-----------------------------------------------------------------------------

void ViewMode::Update()
{
	float time = (float)Global.GetTimer().GetAppTime();

	UpdateCamera();

    // Spin the world matrix
	if (m_spin)
	{
		m_fAngle += Global.GetDT() * XM_PIDIV2;
	}
	m_spinMatrix = XMMatrixRotationAxis( Vector4::UnitY, m_fAngle );

    // Get the current gamepad status
    ATG::GAMEPAD* pGamepad = ATG::Input::GetMergedInput();
	static WORD wLastButtons = 0;
	static WORD wPressedButtons = 0;
	// Ignore first quarter second of input because of quirks with GetMergedInput
	if( m_ignoreNextInput )
	{
		wPressedButtons = 0;
		m_ignoreNextInput = false;
	}
	else
	{
		wPressedButtons = (wLastButtons ^ pGamepad->wLastButtons) & pGamepad->wLastButtons;
	}
	wLastButtons = pGamepad->wLastButtons;

    // The Back button
	if( wPressedButtons & XINPUT_GAMEPAD_BACK )
    {
		Global.ChangeGameMode( TitleMode::StaticClassId() );
		m_ignoreNextInput = true;
		return;
    }
    // The Start button
    if( wPressedButtons & XINPUT_GAMEPAD_START )
    {
		m_fAngle = 0.0f;
		m_spin = !m_spin;
    }

	static float ZoomRate = 1;
	static float MoveRate = 250;

	static float thresh = 6000;
	float step = ZoomRate * Global.GetDT();

	// Zoom in/out with right-stick
	if (pGamepad->sThumbRY < -thresh)
	{
		m_camera.SetViewRange( m_camera.GetViewRange() + step );
	}
	else if (pGamepad->sThumbRY > thresh)
	{
		m_camera.SetViewRange( m_camera.GetViewRange() - step );
	}

	// Rotate with right-stick
	if (abs(pGamepad->sThumbRX) > thresh)
	{
		m_fAngle += pGamepad->sThumbRX * 0.0001f * Global.GetDT();
	}

	// Move camera around with left-stick
	step = MoveRate * Global.GetDT();
	VECTOR pos = m_camera.GetTarget();
	if (pGamepad->sThumbLX < -thresh)
	{
		pos.x -= step;
	}
	else if (pGamepad->sThumbLX > thresh)
	{
		pos.x += step;
	}
	if (pGamepad->sThumbLY < -thresh)
	{
		pos.z += step;
	}
	else if (pGamepad->sThumbLY > thresh)
	{
		pos.z -= step;
	}
//	m_camera.SetTarget(pos);
    m_camera.PanToTarget(pos);
	m_camera.Update();

	int old_mesh_index = m_meshIndex;
	int old_anim_index = m_animIndex;

    if( wPressedButtons & XINPUT_GAMEPAD_A )
    {
		if (m_meshIndex+1 < (int)m_models.size())
		{
			m_meshIndex++;
		}
	}
    if( wPressedButtons & XINPUT_GAMEPAD_B )
    {
		if (m_meshIndex > 0)
		{
			m_meshIndex--;
		}
	}

	if( m_meshIndex != old_mesh_index )
	{
		ModelXInstance *model = m_models[m_meshIndex];
		if( model != NULL )
		{
			m_anims = model->GetAnimations();
		}
		else
		{
			m_anims.clear();
		}
		m_animIndex = 0;
	}

	if( wPressedButtons & XINPUT_GAMEPAD_X )
	{
		if( m_anims.size() > 0 )
		{
			m_animIndex = (m_animIndex + 1) % m_anims.size();
		}
		else
		{
			m_animIndex = 0;
		}
	}

	if( (m_meshIndex != old_mesh_index) || (m_animIndex != old_anim_index) )
	{
		if( m_animIndex < (int)m_anims.size() )
		{
			ModelXInstance *model = m_models[m_meshIndex];
			if( model != NULL )
			{
				model->SetAnimation( m_anims[m_animIndex] );
			}
		}
	}

	if (wPressedButtons & XINPUT_GAMEPAD_Y)
	{
#if 0
		// Particles are drawn in the order they're created, so trail
		// is newed up first so it will draw behind cannon
		Emitter trail = new Emitter(ParticleSystem.Instance, 50 * num_shots);
		SprayEmitter cannon = new SprayEmitter(ParticleSystem.Instance, num_shots, trajectory, 0);
		Emitter explosion = new Emitter(ParticleSystem.Instance, 250 * num_shots);

		cannon.ImageStrip = new ImageStrip(TextureCache.Get("Textures/Cannonball.tga"));
		cannon.Position = source;
		cannon.ParticleSpeed = velocity;
		cannon.ParticleSpeedRange = 25f;
		//cannon.ParticleColor = Color.BurlyWood;
		cannon.ParticleLifespan = time;
		cannon.ParticleScale = 10;
		cannon.ParticleOpacity = 1f;
		cannon.ApplyModifier(new GravityModifier(Vector3.Up * ProjectileGravity));
		cannon.ApplyController(new TimedTriggerController(0.1f));
		cannon.AutoDelete = true;
		cannon.EmitterLifespan = (0.1f * num_shots) - 0.05f;

		trail.ParticleLifespan = 0.25f;
		trail.ParticleSpeed = 25f;
		trail.ApplyModifier(new ColorModifier(Color.Goldenrod, Color.Honeydew));
		trail.ApplyModifier(new ScaleModifier(8f, 0f));
		trail.ApplyController(new TrailController(cannon, 0.02f));
		trail.AutoDelete = true;
		trail.EmitterLifespan = cannon.ParticleLifespan + 3.0f;

		explosion.ImageStrip = new ImageStrip(TextureCache.Get("Textures/ExplosionParticle.tga"));
		explosion.DischargeQuantity = 250;
		explosion.ParticleSpeed = 155f;
		explosion.ParticleSpeedRange = 300f;
		explosion.ParticleLifespan = 1;
		explosion.ParticleLifespanRange = 0.5f;
		explosion.ApplyModifier(new OpacityModifier(0.3f, 0.15f, 0.7f, 0f));
		explosion.ApplyModifier(new AtmosphereModifier(0.2f));
		explosion.ApplyController(new ExplosionController(cannon));
		explosion.AutoDelete = true;
		explosion.EmitterLifespan = cannon.ParticleLifespan + 3.0f;
		if (attack.Result == CombatResult.Hit)
		{
			// Firey explosion
			explosion.ApplyModifier(new ColorModifier(Color.Yellow, Color.Red));
			explosion.ApplyModifier(new ScaleModifier(20f, 25f, 0.7f, 30f));
			explosion.ApplyModifier(new GravityModifier(Vector3.Up * 125));
		}
		else if (attack.Result == CombatResult.Miss)
		{
			// Splash in water
			explosion.ApplyModifier(new ColorModifier(Color.White, Color.Blue));
			explosion.ApplyModifier(new ScaleModifier(20f, 25f, 0.7f, 30f));
			explosion.ApplyModifier(new GravityModifier(Vector3.Up * ProjectileGravity * 5));
		}
#endif
	}
}

//-----------------------------------------------------------------------------

void ViewMode::DrawFull()
{
	D3DDevice* device = Global.GetDevice();

	device->SetViewport( &Global.GetMainViewport() );
	device->Clear( 0, NULL, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, D3DCOLOR_XRGB(0,0,200), 1.0f, 0 );

	if( SUCCEEDED( device->BeginScene() ) )
	{
		DrawWorld();
		DrawUI();

		device->EndScene();
	}

	device->Present( NULL, NULL, NULL, NULL );
}


void ViewMode::DrawWorld()
{
	D3DDevice* device = Global.GetDevice();
	device->SetRenderState(  D3DRS_CULLMODE, D3DCULL_CW );

	m_camera.SetupView();

	Camera3d* old_camera = Global.SetActiveCamera( &m_camera );

    // Draw the geometry
	ModelXInstance* mesh = m_models[m_meshIndex];
	if (mesh != NULL)
	{
		if (false)
		{
			World.Map.Draw(m_camera);
#if 0
			static int dim = 8;
			static float step = 48;
			for (int x=-dim; x<=dim; x++)
			{
				for (int y=-dim; y<dim; y++)
				{
					mesh->m_matWorld = XMMatrixTranslation(x*step,0,y*step);
					mesh->Draw(m_camera,NULL);
				}
			}
#endif
		}
		else
		{
			Matrix spin(m_spinMatrix);
			mesh->Draw(m_camera,&spin);
		}
	}

#if 0
	extern const WCHAR* Version;
	ATG::Font* font = Global.GetFont();
	WCHAR* fps = Global.GetTimer().GetFrameRate();
    font->Begin();
    font->SetScaleFactors( 1.0f, 1.0f );
    font->DrawText( 0, 0, 0xffffffff,  Version );
    font->SetScaleFactors( 1.0f, 1.0f );
    font->DrawText( 0, 0, 0xffffff00, fps, ATGFONT_RIGHT );
    font->End();
#endif

	Global.SetActiveCamera( old_camera );
}

//-----------------------------------------------------------------------------
#endif
