#pragma once
#include "Facets\BuildingFacet.h"
#include "World.h"

//-----------------------------------------------------------------------------

struct HexScanner
{
	int m_distance;
	Point m_position;
	std::vector< PointKey > m_visited;
	std::vector< PointKey > m_edgeList;

	HexScanner()
	{
		m_distance = 0;
	}

	void Clear()
	{
		m_distance = 0;
		m_visited.clear();
		m_edgeList.clear();
	}

	int NumEdges() const
	{
		return m_edgeList.size();
	}

	void AddEdge(const Point& pos)
	{
		PointKey key(pos);
		m_edgeList.push_back( key );
		m_visited.push_back( key );
	}

	bool Visited(const Point& pos)
	{
		PointKey key(pos);
		for(unsigned i=0; i<m_visited.size(); ++i)
		{
			if (m_visited[i] == key)
			{
				return true;
			}
		}
		return false;
	}

	void FindEdges(const Point& pos)
	{
		Clear();
		m_position = pos;
		m_visited.push_back( PointKey(pos) );
		ForEachHexDirection(dir)
		{
			Point pt = Hex::Add(pos,dir);
			if (World.IsSailable(pt))
			{
				AddEdge(pt);
			}
		}
		m_distance = 1;
	}

	bool FindNext()
	{
		m_distance += 1;
		std::vector< PointKey > oldEdges = m_edgeList;
		m_edgeList.clear();
		for (unsigned i=0; i<oldEdges.size(); ++i)
		{
			Point pos = oldEdges[i].ToPoint();
			ForEachHexDirection(dir)
			{
				Point pt = Hex::Add(pos,dir);
				if (World.IsSailable(pt) && !Visited(pt))
				{
					AddEdge(pt);
				}
			}
		}
		return (NumEdges() > 0);
	}
};

