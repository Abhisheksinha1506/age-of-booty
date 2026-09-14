#pragma once

//-----------------------------------------------------------------------------
// Interface
//-----------------------------------------------------------------------------

struct IPanel
{
	virtual ~IPanel()
	{
	}
	virtual void Destroy() = 0;
	virtual bool Match( void* ) = 0;
};

//-----------------------------------------------------------------------------

class PanelList
{
private:

	//PlayerId m_playerId;

	std::vector< IPanel* > m_panels;

public:

	PanelList()
	{
	}
	~PanelList()
	{
		DestroyAll();
	}

	/*
	void SetPlayerId(PlayerId pid)
	{
		m_playerId = pid;
	}
	PlayerId GetPlayerId()
	{
		return m_playerId;
	}
	*/

	IPanel* FindPanel( void* key )
	{
		for (unsigned i=0; i<m_panels.size(); ++i)
		{
			IPanel* panel = m_panels[i];
			if (panel->Match( key ))
			{
				return panel;
			}
		}
		return NULL;
	}

	void DestroyAll()
	{
		for (unsigned i=0; i<m_panels.size(); ++i)
		{
			IPanel* panel = m_panels[i];
			delete panel;
		}
		m_panels.clear();
	}

	bool FindPanel( IPanel* panel )
	{
		for (unsigned i=0; i<m_panels.size(); ++i)
		{
			if (panel == m_panels[i])
			{
				return true;
			}
		}
		return false;
	}

	void AddPanel( IPanel* panel )
	{
		if (panel != NULL)
		{
			assert(FindPanel(panel) == false);
			m_panels.push_back( panel );
		}
	}
};
