#pragma once

struct VictoryCondition;
struct LossCondition;
struct TeamSetup;
struct ChallengeSetup;
struct AdventureSetup;

#define NUM_STARTSCREEN_ART 4
#define NUM_STARTSCREEN_TXT 5

class AdventureClass
{
public:
	AdventureClass();

	bool UseAltRules();

	bool UpdateRules();

	void LoadAdventures();	// Parses the text file

	unsigned GetNumAdventures();

	unsigned GetNumChallenges( int adventureID );

	int GetCurrentAdventure();

	int GetCurrentChallenge();

	ChallengeSetup* GetChallengeSetup( int adventureID, int challengeID );

	AdventureSetup* GetAdventureSetup( int adventureID );

	TeamId GetChallengePlayerTeam( int adventureID, int challengeID );

	TeamId GetChallengeEnemyTeam( int adventureID, int challengeID, int slotID );

	bool GetCompleted( int userIndex, int adventureID, int challengeID );

	// returns true if adventure is ready to start
	bool StartAdventure( int adventureIndex, int challengeIndex, int player_controller_index );

	void EndAdventure( Player * player, bool bVictorious );

	void CleanUp();

private:

	bool TestVictoryCondtion( TeamId team_id, TeamSetup * team_setup, VictoryCondition & condition );
	
	void SetVictoryForTeam( TeamId team_id );

	int m_CurrentAdventure;
	int m_CurrentChallenge;

	void *m_rawTextFile;
	DWORD m_rawTextFileSize;
};

extern AdventureClass Adventure;

struct ChallengeSetup
{
	ChallengeSetup()
	{
		m_mapId = MapId::Invalid;
		m_challengename = NULL;
		m_difficultystring = NULL;
		m_description = NULL;
		m_challengeIndex = -1;
		m_bUseAltRules = false;
		m_teams.clear();
	}

	bool IsEasy()
	{
		 return m_difficultystring == StringTable::Lookup( IDS_MenuAdventure_DifficultyEasy );
	}

	bool IsMedium()
	{
		 return m_difficultystring == StringTable::Lookup( IDS_MenuAdventure_DifficultyMedium );
	}

	bool IsHard()
	{
		 return m_difficultystring == StringTable::Lookup( IDS_MenuAdventure_DifficultyHard );
	}

	MapId GetMapId() const
	{
		return m_mapId;
	}

	int GetChallengeIndex() const
	{
		return m_challengeIndex;
	}

	const wchar_t* GetChallengeName() const;
	const wchar_t* GetDifficultyString() const;
	const wchar_t* GetDescription() const;
	const WCHAR* GetFlavorArtPath() const;
	const WCHAR* GetTrophyIconPath() const;
	const WCHAR* GetEmptyTrophyIconPath() const;
	const WCHAR* GetLockedIconPath() const;

	const WCHAR* GetStartScreenImagePath(unsigned index) const;
	const WCHAR* GetStartScreenText(unsigned index) const;

	std::map<TeamId,TeamSetup*>		m_teams;

private:
	friend class AdventureClass;

	MapId m_mapId;
	const wchar_t *					m_challengename;
	int								m_challengeIndex;
	const wchar_t *					m_difficultystring;
	const wchar_t *					m_description;
	bool							m_bUseAltRules;

	//start screen info
    String<MAX_PATH>				m_startScreenImgs[NUM_STARTSCREEN_ART];
	CharString<128>					m_startScreenTxts[NUM_STARTSCREEN_TXT]; // store ID string so text can use dynamic #parse values

	String<MAX_PATH>				m_flavorArt;
	String<MAX_PATH>				m_trophyIcon;
	String<MAX_PATH>				m_trophyIconEmpty;
	String<MAX_PATH>				m_lockedIcon;
};

typedef std::map<int,ChallengeSetup*> ChallengeList;
struct AdventureSetup
{
	AdventureSetup() 
	{
		m_mapname = NULL;
		m_availableInTrialVersion= false;
	}

	const wchar_t *					m_mapname;
	ChallengeList					m_challenges;
	bool							m_availableInTrialVersion;
};
