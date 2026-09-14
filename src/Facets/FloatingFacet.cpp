#include "stdafx.h"
#include "FloatingFacet.h"

static const float SubmergeDefaultDepth = 45.0f;
static const float SubmergeSpringK = 0.005f; // Force = volume * SpringK (buouyancy calculation)
static const float SubmergeGravity = -950.0f;
static const float SubmergeDecay = 2.0f;

static const float LOOT_DROP_DELAY = 2.0f;

//-----------------------------------------------------------------------------

        // Note: default values are configured for the player ship
        // rocks different amounts in axis due to long vs. wide hull
        float m_leftRate = 1;
        float m_leftScale = (float)(0.03f * PI);

        float m_foreRate = 1;
        float m_foreScale = (float)(0.03f * PI);

        static float SinkDepth = 175;         // how far under to sink
        static float SinkPortion = 0.5f;

//-----------------------------------------------------------------------------

FloatingFacet::FloatingFacet()
{
	// Randomize tilt
	m_initAngleX = (float)(frand() * 2 * PI);
    m_initAngleY = (float)(frand() * 2 * PI);

	Reset();
}

FloatingFacet::~FloatingFacet()
{
}

//-----------------------------------------------------------------------------

void FloatingFacet::Reset()
{
	m_transform = Matrix::Identity;

	m_sinker = NULL;
	m_sinkState.Reset();

	m_submergeDepth = 0.0f;
	m_submergeVelocity = 0.0f;
	m_submerged = false;
}

//-----------------------------------------------------------------------------

void FloatingFacet::Update()
{
	m_transform = Matrix::Identity;

	if( IsSinking() )
    {
		// Sinking is highest priority
		UpdateSinking();
    }

	// Then coming up from being submerged
	UpdateSubmerging();

	// Bobbing is lowest priority
	UpdateBobbing();

	GetParent()->SetDistortion(m_transform);
}

//-----------------------------------------------------------------------------
// DeathSink
//-----------------------------------------------------------------------------

struct DeathSink : SinkController
{
	static void Init(SinkState& state)
	{
		state.m_dropLoot = true;
		state.m_sinkTime1 = Global.GetElapsedGameTime();
		float capsizeTime = Config.ShipRespawnTime;
		state.m_sinkTime2 = state.m_sinkTime1 + capsizeTime;
		state.m_sinkType = SinkType::Normal;
	}
	float GetSinkDepth(const SinkState& state)
	{
		float sink2 = state.m_sinkTime1 + Config.ShipSinkTime;
		float scale = (Global.GetElapsedGameTime() - state.m_sinkTime1) / (sink2 - state.m_sinkTime1);
		scale = Math::Clamp( scale, 0.0f, 1.0f );
		if( scale > SinkPortion )
		{
			float d = SinkPortion - scale;
			return d * SinkDepth;
		}
		return 0;
	}
	Matrix GetMatrix(const SinkState& state)
	{
		float scale = 1;
		if (state.m_sunk == false)
		{
			float delta = (state.m_sinkTime2 - state.m_sinkTime1);
			float now = Global.GetElapsedGameTime();
			scale = (delta > 0) ? ((now - state.m_sinkTime1) / delta) : 1;
		}
		float y = GetSinkDepth(state);
		Matrix sink = Matrix::CreateTranslation( 0, y, 0 );
		scale = Math::Clamp<float>(scale, 0,1);  // clamp scale [0..1]
		Matrix capsize;
		Matrix::CreateFromAxisAngle(&capsize, Matrix::Identity.GetK(), -scale * PiOver2);
		return capsize * sink;
	}
	float GetPassableProgress(const SinkState& state)
	{
		float elapsed_time = Global.GetElapsedGameTime() - state.m_sinkTime1;
		float progress = Math::Min( (elapsed_time / Config.ShipSinkTime), 1.0f );
		return progress;
	}
};

//-----------------------------------------------------------------------------
// WhirlSink
//-----------------------------------------------------------------------------

float WhirlSpinTime = 2.0f;
float WhirlSinkTime = 1.0f;
float WhirlPauseTime = 0.3f;

const float WhirlDepth = 250; // how tall is ship?

struct WhirlSink : SinkController
{
	static void Init(SinkState& state)
	{
		Tile* tile = Tileset.FindTile(Tile::WHIRLPOOL);
		if (tile != NULL)
		{
			WhirlSpinTime = tile->m_time3;
			WhirlSinkTime = tile->m_time4;
			WhirlPauseTime = tile->m_time5;
		}

		state.m_dropLoot = false;
		state.m_sinkTime1 = Global.GetElapsedGameTime();
		state.m_sinkTime2 = state.m_sinkTime1 + WhirlSpinTime + WhirlSinkTime + WhirlPauseTime;
		state.m_sinkType = SinkType::Whirl;
	}
	float GetSinkDepth(const SinkState& state)
	{
		float sink1 = state.m_sinkTime1 + WhirlSpinTime;
		float sink2 = sink1 + WhirlSinkTime;
		float scale = (Global.GetElapsedGameTime() - sink1) / (sink2 - sink1);
		if (scale > 0)
		{
			scale = Math::Clamp( scale, 0.0f, 1.0f );
			return scale * -WhirlDepth;
		}
		return 0;
	}
	Matrix GetMatrix(const SinkState& state)
	{
		float scale = 1; // spin scale = (0..1)
		if (state.m_sunk == false)
		{
			float delta = (state.m_sinkTime2 - state.m_sinkTime1);
			float now = Global.GetElapsedGameTime();
			scale = (delta > 0) ? ((now - state.m_sinkTime1) / delta) : 1;
			scale = Math::Clamp<float>(scale, 0,1);  // clamp scale [0..1]
		}
		float angle = 3*PI*scale*scale;
		Matrix twist = Matrix::CreateRotationY(angle);
		float depth = GetSinkDepth(state);
		twist.SetTranslation(0,depth,0);
		return twist;
	}
	float GetPassableProgress(const SinkState& state)
	{
		float start = state.m_sinkTime1 + WhirlSpinTime;
		float elapsed_time = Global.GetElapsedGameTime() - start;
		float scale = (elapsed_time/WhirlSinkTime);
		float progress = Math::Clamp<float>( scale, 0,1 );
		return progress;
	}
};

//-----------------------------------------------------------------------------

void FloatingFacet::Sink(SinkType::Enum style)
{
	EFFECT_ARCHETYPE(shipDeathFX,"ShipDeath");
	EFFECT_ARCHETYPE(whirlpoolFX,"WhirlpoolEffect");

	EffectArchetype* arch = NULL;

	switch (style)
	{
	case SinkType::Normal:
		{
			static DeathSink dsink;
			m_sinker = &dsink;
			DeathSink::Init(m_sinkState);
			arch = shipDeathFX;
			break;
		}
	case SinkType::Whirl:
		{
			static WhirlSink wsink;
			m_sinker = &wsink;
			WhirlSink::Init(m_sinkState);
			arch = whirlpoolFX;
			break;
		}
	default:
		ERROR("SinkType not supported?\n");
		break;
	}

	if (arch != NULL)
	{
		ParticleEffect* fx = ParticleManager.CreateEffect(arch);
		if (fx != NULL)
		{
			Matrix mat = Matrix::Identity;
			mat.SetTranslation( GetParent()->GetWorldPosition() );
			fx->SetTransform(mat);
		}
	}
}

//-----------------------------------------------------------------------------

void FloatingFacet::Unsink()
{
	if( m_sinkState.m_sinkType == SinkType::Whirl )
	{
		EFFECT_ARCHETYPE(whirlpoolFX,"WhirlpoolEffect");
		ParticleEffect* fx = ParticleManager.CreateEffect(whirlpoolFX);
		if (fx != NULL)
		{
			Matrix mat = Matrix::Identity;
			mat.SetTranslation( GetParent()->GetWorldPosition() );
			fx->SetTransform(mat);
		}
	}

	m_sinker = NULL;
	m_sinkState.Reset();
}

//-----------------------------------------------------------------------------

void FloatingFacet::Submerge()
{
	m_submergeDepth = -(SubmergeDefaultDepth);
	m_submergeVelocity = 0.0f;
	m_submerged = true;

	// Manually update the facet here to make sure m_transform is up to date
	Update();
}

//-----------------------------------------------------------------------------

float FloatingFacet::GetSinkingDepth()
{
	if( IsSinking() )
	{
		return m_sinker->GetSinkDepth( m_sinkState );
	}
	return 0.0f;
}

//-----------------------------------------------------------------------------

bool FloatingFacet::IsPassable()
{
	bool passable = false;
	if( IsSinking() )
	{
		float progress = m_sinker->GetPassableProgress(m_sinkState);
		passable = (progress >= 0.99f);
	}
	return passable;
}

float FloatingFacet::GetPassableProgress()
{
	float progress = 0.0f;
	if( IsSinking() )
	{
		progress = m_sinker->GetPassableProgress(m_sinkState);
	}
	return progress;
}

//-----------------------------------------------------------------------------
// Private functions
//-----------------------------------------------------------------------------

void FloatingFacet::UpdateSinking()
{
	if (m_sinker == NULL)
	{
		return;
	}

	float now = Global.GetElapsedGameTime();

	// Sinking entity can drop loot before its done sinking
	if (m_sinkState.m_dropLoot)
	{
		float elapsed = now - m_sinkState.m_sinkTime1;
		if( elapsed >= LOOT_DROP_DELAY )
		{
			m_sinkState.m_dropLoot = false;
			GetParent()->Signal( Signal::DropLoot() );
		}
	}

	if (m_sinkState.m_sunk == false) // called EndSink() yet?
	{
		float delta = (m_sinkState.m_sinkTime2 - m_sinkState.m_sinkTime1);
		float scale = (delta > 0) ? ((now - m_sinkState.m_sinkTime1) / delta) : 1;
		if( scale >= 1.0f )
		{
			m_sinkState.m_sunk = true;

			// Make sure we have the chance to drop loot before EndSink
			if (m_sinkState.m_dropLoot)
			{
				GetParent()->Signal( Signal::DropLoot() );
				m_sinkState.m_dropLoot = false;
			}

			GetParent()->Signal( Signal::EndSink(m_sinkState.m_sinkType) );
		}
	}

	// Note: pointer can become NULL during this function!
	if (m_sinker != NULL)
	{
		// Waiting for Unsink()
		Matrix sink = m_sinker->GetMatrix(m_sinkState);
		m_transform = m_transform * sink;
	}
}

//-----------------------------------------------------------------------------

void FloatingFacet::UpdateSubmerging()
{
	// Early out if buoyancy has stabilized
	if( m_submergeVelocity == 0.0f && m_submergeDepth == 0.0f )
	{
		return;
	}

	float dt = Global.GetDT();
	if (m_submerged)
	{
		if (m_submergeDepth < 0)
		{
			float disp = Displacement();
			float force = disp * SubmergeSpringK * dt;
			
			m_submergeVelocity += force;
		}
		else
		{
			m_submerged = false;

			// TODO: Splash when crate comes out of the water
			/*
			float radius = 25;
			CircleEmitter em = new CircleEmitter(ParticleSystem.Instance, 200, radius, true);
			//SprayEmitter em = new SprayEmitter(ParticleSystem.Instance, 200, Vector3.UnitY, (float)Math.PI / 4);
			em.Position = WorldPosition;
			em.Position.Y = 0;
			em.ParticleLifespan = 2f;
			em.ParticleSpeed = 50f;
			em.DischargeQuantity = 8;
			em.ParticleScale = 2;
			em.ApplyModifier(new ColorModifier(Color.White, Color.SkyBlue));
			em.ApplyModifier(new GravityModifier(Vector3.Down * 1f));
			em.ApplyModifier(new OpacityModifier(0.3f, 0f));
			em.ApplyController(new TimedTriggerController(0.02f));
			em.EmitterLifespan = 2.0f;
			em.AutoDelete = true;
			*/
		}
	}
	else
	{
		if (m_submergeDepth < 0)
		{
			float disp = Displacement();
			float force = disp * SubmergeSpringK * dt;
			m_submergeVelocity += force;
		}
		else
		{
			float force = SubmergeGravity * dt;
			m_submergeVelocity += force;
		}
		if (m_submergeDepth < 0.1f * SubmergeDefaultDepth)
		{
			// try to stabilize near surface
			m_submergeVelocity -= (m_submergeVelocity * SubmergeDecay * dt);
		}
	}


	m_submergeDepth += m_submergeVelocity * dt;
	m_submergeDepth = Math::Clamp( m_submergeDepth, -SubmergeDefaultDepth, SubmergeDefaultDepth );	

	Vector4 translation = m_transform.GetTranslation();
	translation.y += m_submergeDepth;
	m_transform.SetTranslation( translation );
}

//-----------------------------------------------------------------------------

void FloatingFacet::UpdateBobbing()
{
	float t = Global.GetElapsedGameTime();
	float tx = t + m_initAngleX;
	float ty = t + m_initAngleY;
	const Matrix& mat = Matrix::Identity; //GetParent()->GetOrientation();
	Matrix shake1;
	float sh1 = (float)(m_foreScale * Math::Sin(tx * m_foreRate));
	Matrix::CreateFromAxisAngle(&shake1, mat.GetK(), sh1);
	Matrix shake2;
	float sh2 = (float)(m_leftScale * Math::Sin(ty * m_leftRate));
	Matrix::CreateFromAxisAngle(&shake2, mat.GetI(), sh2);
	m_transform *= shake1 * shake2;
}

//-----------------------------------------------------------------------------

float FloatingFacet::Displacement()
{
	if (m_submergeDepth < 0) // underwater?
	{
		// Assume box is ExExE
		float depth = Math::Min(-m_submergeDepth, SubmergeDefaultDepth);
		float volume = SubmergeDefaultDepth * SubmergeDefaultDepth * depth;
		return volume;
	}
	return 0;
}
