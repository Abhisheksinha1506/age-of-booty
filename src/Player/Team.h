#pragma once
#include "TeamCargo.h"
#include "UI\StringTable.h"

//-----------------------------------------------------------------------------

typedef std::vector<TeamId> TeamList;

class Team
{
public:

	static void Initialize();

    static bool IsValid(TeamId id)
    {
		return (id.Id < TeamId::MaxNumTeams);
    }

	static bool IsActive(TeamId team);

    static TeamId AllocJoin(TeamId id);

    static TeamId AllocId();

	static int GetNumActiveTeams();

	static TeamList GetActiveTeams();

	static void Update();

	static void HandlePacket(const class UpdateCargoPacket& packet);
	static void HandlePacket(const class ResourceProductionPacket& packet);

protected:

	static TeamCargo* m_cargoList[TeamId::MaxNumTeams];

public:

    static Cargo* GetCargo(TeamId team);

	static TeamCargo* GetTeamCargo(TeamId team);

    static bool GiveCargo(TeamId team, ResourceType resource, int count, Point position);

//-----------------------------------------------------------------------------
protected:
	static int m_score[TeamId::MaxNumTeams];

public:
	static int GetScore(TeamId team);

    class TeamInfo
    {
	public:

		StringTablePointer m_name;
		
        D3DCOLOR m_color;
        //Todo?
        D3DCOLOR m_textColor; // contrasty color for text on colored plate

		IDirect3DTexture9* m_FlagTexture;	// "FlagTexture" (town flags)
		IDirect3DTexture9* m_SailTexture;	// "SailTexture" (ship sails)

		String<32> m_flagIcon;				// "FlagIcon" (choose adventure patches)
		String<64> m_xuiFlagName;			// "XuiFlagTexture" (hud messages and player details)
		String<64> m_xuiVictoryFlagName;	// "XuiVictoryTexture" (used in game over panel)
		String<64> m_hudScoreTexture;		// "HUDScoreTexture" (used in game score panel)
		String<64> m_rosterImage;			// "RosterImage" (player list in lobby)

		StringTablePointer m_victoryString;
		StringTablePointer m_victoryStringRandom;
		StringTablePointer m_youreOnTeamString;
		StringTablePointer m_gamertagIsOnTeamString;

		CharString<32> m_baseEffect;
		CharString<32> m_repairEffect;

		int m_townMiniMapIndex;
		int m_townUnderAttackMiniMapIndex;
		int m_shipMiniMapIndex;
		int m_shipUnderAttackMiniMapIndex;
		int m_lairMiniMapIndex;

        TeamInfo();

		void SetProperty( const char* cmd, const char* arg);
    };

	static TeamInfo* m_teamList[TeamId::MaxNumTeams];

    static TeamInfo* GetTeamInfo(TeamId team)
    {
        if (team.Id < countof(m_teamList))
        {
            return m_teamList[team.Id];
        }
        return NULL;
    }

	static const WCHAR* GetName (TeamId team);

    static D3DCOLOR GetColor(TeamId team)
    {
		TeamInfo* info = GetTeamInfo(team);
		if (info != NULL)
		{
			return info->m_color;
		}
        return D3DCOLOR(0xFFFFFFFF); // Color.White;
    }

	static IDirect3DTexture9 * GetFlagTexture( TeamId team )
	{
		TeamInfo* info = GetTeamInfo(team);
		if (info != NULL)
		{
			return info->m_FlagTexture;
		}
		return NULL;
	}

	static IDirect3DTexture9 * GetSailTexture( TeamId team )
	{
		TeamInfo* info = GetTeamInfo(team);
		if (info != NULL)
		{
			return info->m_SailTexture;
		}
		return NULL;
	}	
};
