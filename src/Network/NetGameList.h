#pragma once

//-----------------------------------------------------------------------------

class NetGameList
{
public:

	struct Item
	{
		// GetTickCount() from when item added
		DWORD	m_tick;

		XNKID	m_sessionId;
		XNKEY	m_sessionKey;
		XNADDR	m_hostAddr;

		// Todo: host-name vs. game-type vs. map-name?
		WCHAR	m_gameName[32];

		// Todo: 0/8 players?
		DWORD	m_openPublicSlots;
		DWORD	m_openPrivateSlots;
		DWORD	m_filledPublicSlots;
		DWORD	m_filledPrivateSlots;

		const WCHAR* GetName() const
		{
			return m_gameName;
		}
		void SetName(const WCHAR* name)
		{
			wcscpy_s<32>(m_gameName,name);
		}
		void Set(const XSESSION_SEARCHRESULT &searchResults)
		{
		/*XXX
			m_sessionId = searchResults.info.sessionID;
			m_sessionKey = searchResults.info.keyExchangeKey;
			m_hostAddr = searchResults.info.hostAddress;

			m_openPublicSlots = searchResults.dwOpenPublicSlots;
			m_openPrivateSlots = searchResults.dwOpenPrivateSlots;
			m_filledPublicSlots = searchResults.dwFilledPublicSlots;
			m_filledPrivateSlots = searchResults.dwFilledPrivateSlots;
		*/
		}
		void Set(XNKID id, XNKEY key, XNADDR addr)
		{
			m_sessionId = id;
			m_sessionKey = key;
			m_hostAddr = addr;

			// TODO: Are there better defaults to use for number of open slots?
			//       Should there even be this version of Set?
			m_openPublicSlots = 0;
			m_openPrivateSlots = 0;
			m_filledPublicSlots = 0;
			m_filledPrivateSlots = 0;
		}
	};

	typedef std::vector<Item> ItemList;
	ItemList m_list;

	void Clear()
	{
		m_list.clear();
	}

	unsigned Size() const
	{
		return m_list.size();
	}
	const Item* Get(unsigned index) const
	{
		if (index < m_list.size())
		{
			return &m_list[index]; // do not hold onto this pointer
		}
		return NULL;
	}

	static bool Equal(const XNADDR& a,  const XNADDR& b)
	{
		return memcmp(&a,&b,sizeof(a)) == 0;
	}

	Item* Find(const XNADDR& host)
	{
		FOREACH(ItemList, m_list, it)
		{
			Item& item = *it;
			if (Equal(item.m_hostAddr, host))
			{
				return &item;
			}
		}
		return NULL;
	}

	void Remove(const XNADDR& host)
	{
		FOREACH(ItemList, m_list, it)
		{
			Item& item = *it;
			if (Equal(item.m_hostAddr, host))
			{
				m_list.erase(it);
			}
		}
	}

	void Add (const WCHAR* name, const XSESSION_SEARCHRESULT &result)
	{
	/*XXX
		Item* item = Find(result.info.hostAddress);
		if (item == NULL) // new game listing?
		{
			Item tmp;
			tmp.Set(result);
			m_list.push_back(tmp);
			item = Find(result.info.hostAddress);
		}
		// freshen the time & info
		item->m_tick = GetTickCount();
		item->Set(result);
		item->SetName(name);
	*/
	}

	void Add (const WCHAR* name, XNKID& sessionId, XNKEY& key, XNADDR& hostAddr)
	{
		Item* item = Find(hostAddr);
		if (item == NULL) // new game listing?
		{
			Item tmp;
			tmp.Set(sessionId, key, hostAddr);
			m_list.push_back(tmp);
			item = Find(hostAddr);
		}
		// freshen the time & info
		item->m_tick = GetTickCount();
		item->Set(sessionId, key, hostAddr);
		item->SetName(name);
	}

	void Expire (DWORD milliseconds)
	{
		DWORD time = GetTickCount();
		ItemList::iterator it = m_list.begin();
		while (it != m_list.end())
		{
			Item& item = *it;
			DWORD age = time - item.m_tick;
			if (age >= milliseconds)
			{
				it = m_list.erase(it);
			}
			else
			{
				++it;
			}
		}
	}

private:

};
