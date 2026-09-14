#include "stdafx.h"
#include "ResourceFacet.h"
#include "BuildingFacet.h"
#include "Network\Packets.h"
#include "Facets\RenderableFacet.h"
#include "World\TileSet.h"
#include "Util\Timing.h"

//-----------------------------------------------------------------------------

ResourceFacet::ResourceFacet(BuildingFacet* owner, ResourceType res)
{
	m_owner = owner;
	m_resource = res;
	m_numWorkers = 0;
	m_buildTime = 0;
	m_lastOwner = TeamId::Invalid;
	m_returnToIdleTime = 0;
	m_requested = false;
}

ResourceFacet::~ResourceFacet()
{
	// Cancel timing callback just in case
	CancelTimer();
}

//-----------------------------------------------------------------------------

void ResourceFacet::RequestTimer()
{
	if (!m_requested)
	{
		Functor<ResourceFacet> func( this, &ResourceFacet::AnimationCallback );
		Timing.PerFrame.Request( func );
		m_requested = true;
	}
}

void ResourceFacet::CancelTimer()
{
	if (m_requested)
	{
		Functor<ResourceFacet> func( this, &ResourceFacet::AnimationCallback );
		Timing.PerFrame.Cancel( func );
		m_requested = false;
	}
}

//-----------------------------------------------------------------------------

void ResourceFacet::PlayProductionAnimation()
{
	RenderableFacet *renderable = GetParent()->GetFacet<RenderableFacet>();
	if( renderable != NULL )
	{
		float anim_duration = renderable->SetAnimation( "Produce" );

		if( anim_duration > 0 )
		{
			m_returnToIdleTime = anim_duration;
	
			RequestTimer();
		}
	}

}

//-----------------------------------------------------------------------------

void ResourceFacet::AnimationCallback()
{
	// Update animations...
	if( m_returnToIdleTime >= 0 )
	{
		m_returnToIdleTime -= Global.GetDT();
		if( m_returnToIdleTime < 0 )
		{
			m_returnToIdleTime = -1;
			RenderableFacet *renderable = GetParent()->GetFacet<RenderableFacet>();
			renderable->SetAnimation( "Idle" );

			CancelTimer();
		}
	}
}

//-----------------------------------------------------------------------------

TeamId ResourceFacet::GetTeam()
{
	if (m_owner != NULL)
	{
		return m_owner->GetParent()->GetTeam();
	}
	return TeamId::Invalid;
}

//-----------------------------------------------------------------------------

void ResourceFacet::Update()
{
	// Resource Facets are no longer directly responsible for producing goods, TeamCargo handles it.
#if 0
    if (!Network.IsServer())
    {
        return; // no production on clients
    }

    if ((m_numWorkers > 0) && (m_owner != NULL))
    {
		TeamId team = GetTeam();
		if( m_lastOwner != team )
		{
			// If owner changed, reset build time
			m_buildTime = 0;
			m_lastOwner = team;
		}
        if (team.IsPlayer())
        {
            if (m_buildTime <= 0)
            {
                m_buildTime = Config.BuildTime / m_numWorkers;
            }
			m_buildTime -= Global.GetDT();
            if (m_buildTime <= 0)
            {
				Point pos = GetParent()->GetHexPosition();
				if (Team::GiveCargo(team, m_resource, 1, pos))
                {
                }
                m_buildTime += Config.BuildTime / m_numWorkers;

				Router.TriggerVisualFX( GetParent(), FxType::ResourceProduction );
			}
        }
    }
#endif
}

//-----------------------------------------------------------------------------

void ResourceFacet::HandlePacket(const UpdateWorkersPacket& packet, bool worker)
{
	//Point pos = GetParent()->GetHexPosition();
	//Point ent = packet.m_entityXY;
	//ASSERT((pos.X == ent.X) && (pos.Y == ent.Y));
	m_numWorkers = worker ? 1 : 0;

	RenderableFacet* rf = GetParent()->GetFacet<RenderableFacet>();
	if (rf != NULL)
	{
		int num_models = rf->GetNumModels();
		int model_index = (m_numWorkers == 0) ? 0 : 1;
		if( model_index > (num_models - 1) )
		{
			ERROR( "ResourceFacet doesn't have enough models to change appearance" );
			model_index = num_models - 1;
		}
		rf->SetModelIndex( model_index );
		rf->SetAnimation( "Idle" );
		m_returnToIdleTime = -1;
	}
	else
	{
		ERROR("ResourceFacet:: failed to change appearance.\n");
	}
}
