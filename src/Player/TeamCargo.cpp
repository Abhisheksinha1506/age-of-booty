#include "stdafx.h"
#include "TeamCargo.h"
#include "Network\Packets.h"
#include "World\World.h"


TeamCargo::TeamCargo(TeamId id)
:m_productionProgress(0)
{
	m_id = id;
	Reset();
}

void TeamCargo::Reset()
{
	for(int i=0; i<ResourceType::MAX; i++ )
	{
		m_inProduction[i] = false;
	}
	m_productionProgress.Clear(0);
	m_cargo.Clear();
}

Cargo* TeamCargo::GetCargo()
{
	return &m_cargo;
}

void TeamCargo::Update()
{
	ResourceValues<int> res_count = EntityManager.GetTeamResourceProductionCounts(m_id);

	float production_per_worker = (1.0f / Config.BuildTime) * Global.GetDT();
	for( int i = 0; i < ResourceType::MAX; i++ )
	{
		ResourceType type = ResourceType(i);
		int count = res_count.Get( type );
		m_inProduction[i] = count > 0;
		if( !m_inProduction[i] )
		{
			m_productionProgress.Set( type, 0.0f );
		}
		else
		{
			int numResource = GetCargo()->GetCount( type );
			if( numResource < Config.MaxCargo )
			{
				float progress = m_productionProgress.Get( type );
				progress += count * production_per_worker;

				int built = (int)progress;
				if( built != 0 )
				{
					if( Network.IsServer() )
					{
						progress -= built;

						// No specific hex for town production
						Point production_hex = Point::Invalid;

						//GiveCargo sends the updated cargo to all players.
						Team::GiveCargo( m_id, type, built, production_hex );
						//ResourceProductionPacket is used to keep all the players' production meters
						//in sync with the server.  Clients will run their own animations but will wait
						//for this signal from the server to complete.
						Network.SendToAll( ResourceProductionPacket( m_id, type ) );
					}
					else
					{
						//clients will wait for notification from server before resetting production meter.
						progress = 1.0f;
					}
				}

				m_productionProgress.Set( type, progress );
			}
		}
	}
}

void TeamCargo::GenerateResource(ResourceType res)
{
	m_productionProgress.Set( res, 0.0f );
}
