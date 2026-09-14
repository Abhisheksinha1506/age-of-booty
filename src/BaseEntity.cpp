#include "stdafx.h"
#include "BaseEntity.h"
#include "EntityManager.h"
#include "Facets\RenderableFacet.h"
#include "World\Map.h"
#include "World\World.h"
#include "Util\Convert.h"
#include "Network\Packets.h"
#include "Facets\FloatingFacet.h"
#include "Facets\ResourceFacet.h"
#include "ParticleSystem\ParticleManager.h"

#define RESOURCE_POINTER(Type,ptr,name) \
	static Type* ptr = NULL; \
	if (ptr == NULL) \
		ptr = Type::GetResource( CRC(name).Id );

//-----------------------------------------------------------------------------

BaseEntity::BaseEntity(Tile* archetype)
{
	m_id = EntityId::Invalid;
	m_dead = false;
	m_hexAngle = 0;
	m_orientation = Matrix::Identity;
	m_distortion = Matrix::Identity;
	m_tile = archetype;
}

BaseEntity::~BaseEntity()
{
	assert( EntityManager.Contains( this ) == false );

	// Delete all contained facets
	unsigned size = m_facetList.size();
	for( unsigned i = 0; i < size; i++ )
	{
		FacetItem& item = m_facetList[i];
		BaseFacet* facet = item.Facet;
		delete facet;
	}
	m_facetList.clear();
}

//-----------------------------------------------------------------------------

void BaseEntity::SetId( EntityId id )
{
	m_id = id;
}

//-----------------------------------------------------------------------------

BaseFacet* BaseEntity::GetFacet( ClassId type ) const
{
	unsigned size = m_facetList.size();
	if (size > 0)
	{
		const FacetItem* list = &m_facetList[0];
		for (unsigned i=0; i<size; ++i)
		{
			if( list[i].Class == type )
			{
				return list[i].Facet;
			}
		}
	}
	return NULL;
}

//-----------------------------------------------------------------------------

void BaseEntity::AddFacet(BaseFacet *facet)
{
	if (facet != NULL)
	{
		//TODO: Check for duplicate adds?
#ifdef _DEBUG
		ASSERT_MESSAGE( GetFacet( facet->GetClassId() ) == NULL, "duplicate facets?" );
#endif
		//TODO: Is it okay to have multiple facets of same type?
		facet->SetParent( this );
		m_facetList.push_back( FacetItem(facet) );
	}
}

//-----------------------------------------------------------------------------

TeamId BaseEntity::GetTeam()
{
	CombatFacet *combat = GetFacet<CombatFacet>();
	if (combat != NULL)
	{
		return combat->GetTeam();
	}
	return TeamId::Neutral;
}

void BaseEntity::SetTeam( TeamId team )
{
	CombatFacet *combat = GetFacet<CombatFacet>();
	if( combat != NULL )
	{
		combat->SetTeam( team );
	}
}

//-----------------------------------------------------------------------------

void BaseEntity::MoveTo(Point pos)
{
    SetHexPosition( World.Map.Limit(pos) );
}

void BaseEntity::SetHexPosition( Point pos )
{
	m_hexPosition = pos;
	// TODO: What happens if no map is loaded?
	m_worldPosition = World.Map.WorldPosFromTile( m_hexPosition );
}


void BaseEntity::SetWorldPosition( VECTOR_PARM pos )
{
	m_worldPosition = pos;
	// TODO: What happens if no map is loaded?
	m_hexPosition = World.Map.TilePosFromWorld( m_worldPosition );
}

// Just clean orientation (aka rotation) matrix
// Note: this does not include distortion affects
Matrix BaseEntity::GetOrientation()
{
	return m_orientation;
}

void BaseEntity::SetHexAngle( int hexAngle )
{
	ASSERT_MESSAGE( hexAngle >= 0 && hexAngle < 6, "hexAngle needs to be in the range (0..5)" );
	m_hexAngle = Math::Clamp( hexAngle, 0, 5 );
	float radians = GetHexAngleRadians();
	Matrix mat;
	Matrix::CreateFromAxisAngle( &mat, Vector4::UnitY, radians );
	SetOrientation( mat );
}

void BaseEntity::SetOrientation(const Matrix& mat)
{
	mat.GetOrientation(m_orientation);
}

// Full transform matrix (Orientation * Position) including distortion
Matrix BaseEntity::GetTransform()
{
	Matrix result = m_distortion * m_orientation;
	VECTOR translation = result.GetTranslation();
	result.SetTranslation( translation + GetWorldPosition() );
	return result;
}
void BaseEntity::GetTransform(Matrix& result)
{
	result = m_distortion * m_orientation;
	VECTOR translation = result.GetTranslation();
	result.SetTranslation( translation + GetWorldPosition() );
}

//-----------------------------------------------------------------------------

void BaseEntity::Update()
{
	FacetList::iterator it;
	for (it=m_facetList.begin(); it!=m_facetList.end(); ++it)
	{
		BaseFacet* facet = it->Facet;
		facet->Update();
	}
}

//-----------------------------------------------------------------------------

void BaseEntity::Draw( const Camera3d &camera )
{
	// TODO: Do we need to worry about multiple RenderableFacets on one entity?
	RenderableFacet *renderable = GetFacet<RenderableFacet>();
	if( renderable != NULL )
	{
		Matrix xform;
		GetTransform(xform);
		renderable->Draw( camera, &xform );
	}
}

//-----------------------------------------------------------------------------

void BaseEntity::DeserializeAscii( FILE *file )
{
	// TODO: Use a better way to read text files.
	const int BufferSize = 1024;
	char buffer[BufferSize];

	int x = Convert::ToInt( fgets( buffer, BufferSize, file ) );
	int y = Convert::ToInt( fgets( buffer, BufferSize, file ) );
	SetHexPosition( Point(x, y) );
}

//-----------------------------------------------------------------------------

void BaseEntity::HandlePacket(const UpdateEntityPacket& packet)
{
	SinkType::Enum style = (SinkType::Enum)(byte)packet.m_sink;
	switch (style)
	{
		case SinkType::Normal:
		{
			PlayerFacet *pf = GetFacet<PlayerFacet>();
			if( pf )
			{
				Player *player = pf->GetPlayer();
				player->ControllerVibration( VibrationEvent::ShipSunk );
			}
		}
		//intentionally falling through
		case SinkType::Whirl:
		{
			//we do not play the whirl vibration here because this would start the vibration
			//as the player begins to sink.  We want to use the vibration as a warning, so it
			//begins before this point.
			Signal::BeginSink sig( style );
			Signal(sig);
			break;
		}
		case SinkType::UnSink: // different from EndSink()
		{
			FloatingFacet *facet = this->GetFacet<FloatingFacet>();
			if( facet != NULL )
			{
				facet->Unsink();
			}
			break;
		}
	}
}

//-----------------------------------------------------------------------------

void BaseEntity::CreateFX(EffectArchetype* arch)
{
	ParticleEffect* fx = ParticleManager.CreateEffect(arch);
	if (fx != NULL)
	{
		Matrix xform;
		this->GetTransform(xform);
		fx->SetTransform( xform );
		// effect pointer is owned by the manager
	}
}

void BaseEntity::HandlePacket(const VisualFxPacket& packet)
{
	FxType fx_type = (FxType)packet.m_fxType.ToByte();
	switch( fx_type )
	{
	case FxType::ResourceProduction:
		{
			ResourceFacet *resource = GetFacet<ResourceFacet>();
			if( resource != NULL )
			{
				resource->PlayProductionAnimation();
			}
		}
		break;
	case FxType::BombExplosion:
		{
			EFFECT_ARCHETYPE(arch,"BombEffect");
			CreateFX(arch);
			if (Network.IsServer())
			{
				Router.SoundCue(AudioCue::BombExplosion, TeamId::Invalid, GetHexPosition());
			}
		}
		break;
	case FxType::VillageDeath:
		{
			EFFECT_ARCHETYPE(arch,"VillageDeath");
			CreateFX(arch);
		}
		break;
	case FxType::TownDeath:
		{
			EFFECT_ARCHETYPE(arch,"TownDeath");
			CreateFX(arch);
		}
		break;
	default:
		ERROR( "Visual Effect type not implemented" );
		break;
	}
}

//-----------------------------------------------------------------------------

void BaseEntity::ResetFacets()
{
	for( unsigned i = 0; i < m_facetList.size(); i++ )
	{
		BaseFacet* facet = m_facetList[i].Facet;
		facet->Reset();
	}
}
