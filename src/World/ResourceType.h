#pragma once
#include "Audio.h"

struct ResourceTypeEnum
{
	enum Enum
	{
		None,
		Rum,    // sugar cane
		Gold,
		Wood,
		Card,   // special item
		MAX,
	};
};
typedef ResourceTypeEnum::Enum ResourceType;

//-----------------------------------------------------------------------------

template <typename Type> struct ResourceValues
{
	Type m_valueList[ ResourceType::MAX ];

	ResourceValues(Type value)
	{
		Clear(value);
	}
	void Clear(Type value)
	{
		for (unsigned i=0; i<ResourceType::MAX; ++i)
		{
			m_valueList[i] = value;
		}
	}
	void Set(ResourceType res, Type value)
	{
		ASSERT(res >= 0 && res < countof(m_valueList));
		m_valueList[res] = value;
	}
	Type Get(ResourceType res)
	{
		ASSERT(res >= 0 && res < countof(m_valueList));
		return m_valueList[res];
	}
};

//-----------------------------------------------------------------------------

class ResourceManager
{
public:

    static public ResourceType RandomResource(float cardChance, ResourceValues<int>& goodWeights);

    static byte ToIndex(ResourceType res)
    {
        int index = (int)res;
		ASSERT(index >= 0 && index < 256);
        return (byte)index;
    }
    static ResourceType FromIndex(byte index)
    {
		ASSERT(index<(byte)ResourceType::MAX);
        return (ResourceType)index;
    }

	// Todo: use localized strings!
	static const WCHAR* GetText(ResourceType res);

	static AudioCue::Id GetSound(ResourceType type)
    {
        switch (type)
        {
			case ResourceType::Rum: return AudioCue::PickupRum;
			case ResourceType::Gold: return AudioCue::PickupGold;
			case ResourceType::Wood: return AudioCue::PickupWood;
			case ResourceType::Card: return AudioCue::PickupCard;
        }
		return AudioCue::Invalid;
    }

	static ResourceType FromText(const char* arg)
	{
		if (stricmp(arg,"Rum")==0) return ResourceType::Rum;
		if (stricmp(arg,"Gold")==0) return ResourceType::Gold;
		if (stricmp(arg,"Wood")==0) return ResourceType::Wood;
		if (stricmp(arg,"Card")==0) return ResourceType::Card;
		return ResourceType::None;
	}
};
