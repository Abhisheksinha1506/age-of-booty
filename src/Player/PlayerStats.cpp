#include "stdafx.h"
#include "PlayerStats.h"
#include "Facets\Signals.h"
#include "Facets\PlayerFacet.h"
#include "Player.h"
#include "Network\Packets.h"

using namespace Signal;
static void PlayerStats_SignalHandler( class SignalHandler *self, BaseSignal &sig );

//-----------------------------------------------------------------------------

PlayerStats::PlayerStats()
{
	Reset();
}

//-----------------------------------------------------------------------------

void PlayerStats::Reset()
{
	ZeroMemory( m_stats, sizeof(m_stats) );
}

//-----------------------------------------------------------------------------

int PlayerStats::GetStat( StatType stat )
{
	unsigned index = (unsigned)stat;
	ASSERT( index < StatType::NUM_STATS );
	if( index < StatType::NUM_STATS )
	{
		return m_stats[index];
	}
	return 0;
}

//-----------------------------------------------------------------------------

void PlayerStats::HandlePacket(const UpdateStatsPacket& packet)
{
	unsigned index = (unsigned)packet.m_stat;
	if( index < StatType::NUM_STATS )
	{
		m_stats[index] = packet.m_value;
	}
	else
	{
		ERROR("UpdateStats: Invalid stat index?\n");
	}
}

//-----------------------------------------------------------------------------

void PlayerStats::DebugSpew()
{
	Debug::Print( "Ship Shots - %d\n", m_stats[StatType::ShipShots] );
	Debug::Print( "Town Shots - %d\n", m_stats[StatType::TownShots] );
	Debug::Print( "Ship Repairs - %d\n", m_stats[StatType::ShipRepairs] );
}
