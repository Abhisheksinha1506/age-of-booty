#pragma once

struct MiniStatPanel;

//-----------------------------------------------------------------------------

struct MiniStatsManager
{
	int m_nextIndex;
	std::vector<MiniStatPanel*> m_panels;

	MiniStatsManager()
	{
		m_nextIndex = 0;
	}

	~MiniStatsManager();

	void DestroyAll();

	void HideAll(); // formerly DestroyAll()

	void RefreshDisplay( Player* player, Camera3d* setCamera );

private:

	MiniStatPanel* Show( Player* player, BaseEntity *ent, bool clampToScreen, Camera3d *camera );

};

