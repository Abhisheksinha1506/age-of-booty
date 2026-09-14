#pragma once

//-----------------------------------------------------------------------------
// WeightList
//-----------------------------------------------------------------------------

template <typename Type> struct WeightList
{
	struct Item
	{
		Type Value;
		int Weight;
	};

	typedef std::vector< Item > List;

	bool Empty() const
	{
		return m_list.empty();
	}

	unsigned Count() const
	{
		return m_list.size();
	}

	void Add(Type data, int weight)
	{
		Item it;
		it.Value = data;
		it.Weight = weight;
		m_list.push_back(it);
	}

	int TotalWeight()
	{
		int total = 0;
		for (List::iterator it=m_list.begin(); it!=m_list.end(); ++it)
		{
			ASSERT(it->Weight > 0); // weight must be positive for this application
			total += it->Weight;
		}
		return total;
	}

	// returns a random item according to the weights
	bool Pick(Type& result)
	{
		if (!m_list.empty())
		{
			int total = TotalWeight();
			int pick = Global.Random.Next(total);
			int pos = 0;
			for (List::iterator it=m_list.begin(); it!=m_list.end(); ++it)
			{
				int next = pos + it->Weight;
				if (pick < next)
				{
					result = it->Value;
					return true;
				}
				pos = next;
			}
		}
		return false;
	}

	bool PickHighest(Type& result)
	{
		List choices;
		int bestWeight = INT_MIN;
		for (List::iterator it=m_list.begin(); it!=m_list.end(); ++it)
		{
			Item& item = *it;
			if (item.Weight > bestWeight)
			{
				bestWeight = item.Weight;
				choices.clear();
				choices.push_back( item );
			}
			else if (item.Weight == bestWeight)
			{
				choices.push_back( item );
			}
		}
		if (!choices.empty())
		{
			int index = Global.Random.Next( choices.size() );
			result = choices[index].Value;
			return true;
		}
		return false;
	}

	bool Remove(Type data)
	{
		for (List::iterator it=m_list.begin(); it!=m_list.end(); ++it)
		{
			if (it->Value == data)
			{
				m_list.erase(it);
				return true;
			}
		}
		return false;
	}

protected:

	List m_list;
};

//-----------------------------------------------------------------------------
// List of points and weights to help choose best locations.
//-----------------------------------------------------------------------------

struct PointEvaluator : WeightList<Point>
{
public:

	int Find(const Point& hexPos)
	{
		for (unsigned i=0; i<m_list.size(); ++i)
		{
			if (m_list[i].Value.Equals(hexPos))
			{
				return i;
			}
		}
		return -1; // invalid index
	}

	void Add(const Point& hexPos, int weight)
	{
		// verify that spot is not already in list
		ASSERT( Find(hexPos) == -1 );
		WeightList::Add(hexPos,weight);
	}

#if 0
	bool PickMin (Point& result)
	{
		return false;
	}
#endif

	// select the position with the highest weight
	// if there are multiple positions with the same weight, select one at random.
	bool PickMax (Point& result)
	{
		return WeightList::PickHighest(result);
	}
};
