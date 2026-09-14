#include "stdafx.h"
#include "Team.h"
#include "PlayerManager.h"
#include "UI\StringTable.h"
#include "Player.h"
#include "Facets\BuildingFacet.h"
#include "Util\Parse.h"
#include "Util\FilePreloader.h"

TeamCargo* Team::m_cargoList[TeamId::MaxNumTeams] = { NULL };
int Team::m_score[TeamId::MaxNumTeams] = { 0 };

#define S24(n) ((n)<<24)
#define S16(n) ((n)<<16)
#define S8(n) ((n)<<8)

#undef RGB

#define RGBA(r,g,b,a) D3DCOLOR(S24(a)|S16(r)|S8(g)|(b))
#define RGB(r,g,b) D3DCOLOR(S16(r)|S8(g)|(b))

#define RGB_BLACK	RGB(0,0,0)
#define RGB_WHITE	RGB(255,255,255)

#define RGB_TEAL	RGB(0,128,128)
#define RGB_PINK	RGB(246,173,198)	// Nadeshiko Pink (http://en.wikipedia.org/wiki/Pink#Nadeshiko_pink)
#define RGB_BROWN	RGB(150,75,0)
#define RGB_INDIGO	RGB(102,0,255)

//-----------------------------------------------------------------------------

Team::TeamInfo::TeamInfo()
{
	m_color = D3DCOLOR(0xFFFFFFFF); //Color.White;
	m_textColor = D3DCOLOR(0xFFFFFFFF); //Color.White;

	m_FlagTexture = NULL;
	m_SailTexture = NULL;

	m_townMiniMapIndex = 0;
	m_townUnderAttackMiniMapIndex = 0;
	m_shipMiniMapIndex = 0;
	m_shipUnderAttackMiniMapIndex = 0;
	m_lairMiniMapIndex = 0;
}

void Team::TeamInfo::SetProperty( const char* cmd, const char* arg)
{
	if( stricmp(cmd,"NameString")==0 )
	{
		m_name.SetId( arg );
	}
	else if( stricmp(cmd,"ColorRed")==0 )
	{
		byte r = Convert::ToByte( arg );
		m_color = (m_color & RGBA(0,255,255,255)) | RGBA(r,0,0,0);
	}
	else if( stricmp(cmd,"ColorGreen")==0 )
	{
		byte g = Convert::ToByte( arg );
		m_color = (m_color & RGBA(255,0,255,255)) | RGBA(0,g,0,0);
	}
	else if( stricmp(cmd,"ColorBlue")==0 )
	{
		byte b = Convert::ToByte( arg );
		m_color = (m_color & RGBA(255,255,0,255)) | RGBA(0,0,b,0);
	}
	else if( stricmp(cmd,"FlagIcon")==0 )
	{
		m_flagIcon = arg;
	}
	else if( stricmp(cmd,"FlagTexture")==0 )
	{
		m_FlagTexture = Global.GetResources().GetTexture( arg );
	}
	else if( stricmp(cmd,"SailTexture")==0 )
	{
		m_SailTexture = Global.GetResources().GetTexture( arg );
	}
	else if( stricmp(cmd,"XuiFlagTexture")==0 )
	{
		m_xuiFlagName = arg;
	}
	else if( stricmp(cmd,"XuiVictoryTexture")==0 )
	{
		m_xuiVictoryFlagName = arg;
	}
	else if( stricmp(cmd,"HUDScoreTexture")==0 )
	{
		m_hudScoreTexture = arg;
	}
	else if( stricmp(cmd,"RosterImage")==0 )
	{
		m_rosterImage = arg;
	}
	else if( stricmp(cmd,"VictoryString")==0 )
	{
		m_victoryString.SetId( arg );
	}
	else if( stricmp(cmd,"VictoryStringRandom")==0 )
	{
		m_victoryStringRandom.SetId( arg );
	}
	else if( stricmp(cmd,"YoureOnTeamString")==0 )
	{
		m_youreOnTeamString.SetId( arg );
	}
	else if( stricmp(cmd,"GamertagIsOnTeamString")==0 )
	{
		m_gamertagIsOnTeamString.SetId( arg );
	}
	else if( stricmp(cmd,"BaseEffect")==0 )
	{
		m_baseEffect = arg;
	}
	else if( stricmp(cmd,"RepairEffect")==0 )
	{
		m_repairEffect = arg;
	}
	else if( stricmp(cmd,"TownMiniMapIndex")==0 )
	{
		m_townMiniMapIndex = atoi(arg);
	}
	else if( stricmp(cmd,"TownUnderAttackMiniMapIndex")==0 )
	{
		m_townUnderAttackMiniMapIndex = atoi(arg);
	}
	else if( stricmp(cmd,"ShipMiniMapIndex")==0 )
	{
		m_shipMiniMapIndex = atoi(arg);
	}
	else if( stricmp(cmd,"ShipUnderAttackMiniMapIndex")==0 )
	{
		m_shipUnderAttackMiniMapIndex = atoi(arg);
	}
	else if( stricmp(cmd,"LairMiniMapIndex")==0 )
	{
		m_lairMiniMapIndex = atoi(arg);
	}
	else
	{
		ERROR("TeamInfo: unknown property?  %s = %s", cmd, arg);
	}
}

//-----------------------------------------------------------------------------

Team::TeamInfo* Team::m_teamList[ TeamId::MaxNumTeams ] = { NULL };

void Team::Initialize()
{
	ASSERT( StringTable::IsReady() );

	TickTimer ticks;
	ticks.Start();

	PreloadedFile file( TEAM_TXT_FILE );
	if( file.IsLoaded() )
	{
		char buffer[256];

		TeamInfo* newTeam = NULL;

		while( file.fgets(buffer, sizeof(buffer)) )
		{
			char line[256];
			StripWhitespace(line,sizeof(line),buffer);

			if (line[0])
			{
				if (line[0] == '/' && line[1] == '/')
				{
					continue; // ignore comment lines
				}

				Parse::StrList words = Parse::Split(line, 256, " \t,");

				Parse::StrList::iterator it = words.begin();
				if( it != words.end() )
				{
					const char* cmd = *it;
					++it;

					const char* arg = (it != words.end()) ? *it++ : "";

					// skip equal symbols
					if (arg[0] == '=')
					{
						arg = *it++;
					}

					if (newTeam == NULL)
					{
						if( stricmp(cmd,"Team")==0 )
						{
							int teamIndex = atoi(arg);
							if(teamIndex >= 0 && teamIndex < TeamId::MaxNumTeams)
							{
								ASSERT(newTeam == NULL);
								newTeam = new TeamInfo();
								m_teamList[teamIndex] = newTeam;
							}
							else
							{
								ERROR("Invalid team index.");
							}
						}
						else
						{
							ERROR("Unexpected block (%s) in team file.", cmd);
						}
					}
					else
					{
						if( stricmp(cmd,"TeamEnd")==0 )
						{
							newTeam = NULL;
						}
						else
						{
							newTeam->SetProperty(cmd,arg);
						}
					}
				}
			}
		}
	}
	else
	{
		WARNING( "Team.txt file missing." );
		Global.DirtyDiscError();
	}

	ticks.Stop("Team::Initialize");
}

//-----------------------------------------------------------------------------

TeamId Team::AllocJoin( TeamId id )
{
	ASSERT_MESSAGE(id != TeamId::Neutral, "players cannot be neutral");
	if (id == TeamId::Invalid)
	{
#if 1
		// Todo: dump everyone on the same team and let them sort it out in the lobby?
		// Todo: don't allow multiple computer players on the same team?
		return TeamId::FromInt(0);
#else
		// Auto-assign team if TeamId::Invalid team was supplied
		int max_teams = Global.GetMap().GetNumTeamsSupported();
		int num_used = GetNumActiveTeams();
		if( num_used < max_teams )
		{
			return AllocId(); // join the next empty team
		}

		TeamId team_to_join = TeamId::Invalid;
		int min_team_size = 65535;
		for( int i = 0; i < TeamId::MaxNumTeams; i++ )
		{
			TeamId team = TeamId::FromInt(i);
			if( IsActive(team) && (i < max_teams) )
			{
				int num_on_this_team = PlayerManager.NumPlayersOnTeam( team );
				if( num_on_this_team < min_team_size )
				{
					min_team_size = num_on_this_team;
					team_to_join = team;
				}
			}
		}

		if( team_to_join == TeamId::Invalid )
		{
			team_to_join = AllocId();
		}
		return team_to_join;
#endif
	}
	return id;
}

//-----------------------------------------------------------------------------

bool Team::IsActive(TeamId team)
{
	if (team == TeamId::Neutral)
	{
		return true;
	}
	return PlayerManager.NumPlayersOnTeam(team) > 0;
}

//-----------------------------------------------------------------------------

TeamList Team::GetActiveTeams()
{
	TeamList result;
	for (int id=0; id<TeamId::MaxNumTeams; ++id)
	{
		if (TeamId::FromInt(id) != TeamId::Neutral)
		{
			TeamId team = TeamId::FromInt(id);
			if (IsActive( team ))
			{
				result.push_back( team );
			}
		}
	}
	return result;
}

//-----------------------------------------------------------------------------

const WCHAR* Team::GetName (TeamId team)
{
    TeamInfo* info = GetTeamInfo(team);
    if (info != NULL)
    {
        return info->m_name.c_str();
    }
	if (team == TeamId::Neutral)
    {
		return StringTable::Lookup( IDS_NEUTRAL );
    }
	return StringTable::Lookup( IDS_UNKNOWN );
}

//-----------------------------------------------------------------------------

bool Team::GiveCargo(TeamId team, ResourceType resource, int count, Point position)
{
    if (team.IsPlayer())
    {
        Cargo* teamCargo = GetCargo(team);
		ASSERT(teamCargo != NULL);
        int c1 = teamCargo->GetCount(resource);      // count before trying to give resource
        Cargo* cargo = new Cargo();
        cargo->Add(resource, count);
        Player* player = NULL;
		PlayerList plist = PlayerManager.FindPlayers(team);
        if (plist.size() > 0)
        {
            player = plist[0];
            player->GiveCargo(*cargo);
        }
        int c2 = teamCargo->GetCount(resource);      // count after trying to give resource

        // Decrement ResourceCount if a resource was given
        // if (c1 == c2) then no resource was given
        if (c2 != c1)
        {
            Router.PickupCargoFX(player, resource, position);
            return true;
        }
    }
    return false;
}

//-----------------------------------------------------------------------------

Cargo* Team::GetCargo(TeamId team)
{
	TeamCargo* tc = GetTeamCargo( team );
	if (tc != NULL)
	{
		return tc->GetCargo();
	}
	return NULL;
}

//-----------------------------------------------------------------------------

TeamCargo* Team::GetTeamCargo(TeamId team)
{
	if( team.IsValid())
	{
		TeamCargo* cargo = m_cargoList[team.Id];
		if( cargo == NULL )
		{
			cargo = new TeamCargo(team);
			m_cargoList[team.Id] = cargo;
		}
		return cargo;
	}
	return NULL;
}

//-----------------------------------------------------------------------------

#include "Network\Packets.h"

void Team::HandlePacket(const class UpdateCargoPacket& packet)
{
	TeamId team = packet.m_teamId;
	Cargo* cargo = Team::GetCargo( team );
	if (cargo != NULL)
	{
		int woodChange = packet.Wood - cargo->GetCount( ResourceType::Wood );
		int goldChange = packet.Gold - cargo->GetCount( ResourceType::Gold );
		int rumChange  = packet.Rum  - cargo->GetCount( ResourceType::Rum );

		cargo->Set( ResourceType::Wood, packet.Wood );
		cargo->Set( ResourceType::Gold, packet.Gold );
		cargo->Set( ResourceType::Rum, packet.Rum );

		// Send signal after cargo is changed so CanAfford checks are valid.
		Signal::CargoChanged signal(team, woodChange, goldChange, rumChange ); 
		Xui.Signal(signal);
	}
	else
	{
		ERROR("UpdateCargo: Invalid team?\n");
	}
}

//-----------------------------------------------------------------------------

void Team::HandlePacket(const class ResourceProductionPacket &packet)
{
	TeamId team = packet.m_teamId;
	ResourceType type = packet.m_resourceType;
	TeamCargo *cargo = GetTeamCargo( team );
	if( cargo )
	{
		cargo->GenerateResource(type);
	}
}

//-----------------------------------------------------------------------------

int Team::GetScore(TeamId team)
{
	if( team.IsValid() == false )
		return 0;

	if( (team.Id < 0) || (team.Id >= TeamId::MaxNumTeams) )
	{
		ERROR( "Why did we get passed a team id with its value out of range?" );
		return 0;
	}
	else
	{
		ZeroMemory( &m_score, sizeof(m_score) );

		// Go through all the buildings looking for owned towns.
		// Add one point per town
		BuildingList &buildings = EntityManager.GetBuildings();
		FOREACH( BuildingList, buildings, it )
		{
			BuildingFacet *bldg = *it;
			TeamId owner = bldg->GetTeamOwner();
			if( (bldg->GetShape() == BuildingFacet::ShapeEnum::Town) && (owner != TeamId::Invalid) )
			{
				m_score[owner.Id]++;
			}
		}
		return m_score[team.Id];
	}
}

//-----------------------------------------------------------------------------

TeamId Team::AllocId()
{
	ASSERT(Network.IsServer());
	if (Network.IsServer())
	{
		for (int i = 0; i < TeamId::NeutralValue; i++)
		{
			TeamId team = TeamId::FromInt(i);
			if (!IsActive(team))
			{
				return team;
			}
		}
	}
	return TeamId::Invalid;
}

//-----------------------------------------------------------------------------

int Team::GetNumActiveTeams()
{
	int active_count = 0;
	for( int i = 0; i < TeamId::NeutralValue; i++ )
	{
		if( IsActive( TeamId::FromInt(i) ))
		{
			active_count++;
		}
	}
	return active_count;
}

//-----------------------------------------------------------------------------

void Team::Update()
{
	for( int i = 0; i < TeamId::NeutralValue; i++ )
	{
		TeamId id = TeamId::FromInt(i);
		if( IsActive(id) )
		{
			TeamCargo *cargo = m_cargoList[id.Id];
			if( cargo == NULL )
			{
				cargo = new TeamCargo(id);
				m_cargoList[id.Id] = cargo;
			}
			cargo->Update();
		}
	}
}
