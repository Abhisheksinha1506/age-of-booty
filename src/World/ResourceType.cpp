#include "stdafx.h"
#include "ResourceType.h"

ResourceType ResourceManager::RandomResource(float cardChance, ResourceValues<int>& goodWeights)
{
	if (!Network.IsServer())
	{
		ERROR("server function called on client?\n");
	}

    // See if we should return a card instead of a real resource
	if (cardChance > 0)
	{
		// Todo: cardChance vs. Game.Settings.Curses?
		int curseRoll = int(cardChance*100); // Game.Settings.Curses
		if (curseRoll > 0)
		{
			int roll = Global.Random.Next(0,100); // returns (0..99)
			if (roll < curseRoll)
			{
				return ResourceType::Card;
			}
		}
	}

    // Decide which resource to give based on passed in weights
	int weights[ResourceType::MAX];
	for( int index = 0; index < ResourceType::MAX; index++ )
	{
		weights[index] = goodWeights.Get( (ResourceType)index );
	}
    Cargo tmp(goodWeights);
    int sum = tmp.GetTotal();
    int roll = Global.Random.Next(sum);

    int i = 0;
    while(roll >= 0)
    {
		ASSERT(i < ResourceType::MAX);
        roll -= weights[i];
        if (roll >= 0)
        {
            i++;
        }
    }
    
	ASSERT( i < ResourceType::MAX );
	return (ResourceType)i ;
}

//-----------------------------------------------------------------------------

#include "UI\Strings.h"
#include "UI\StringTable.h"

const WCHAR* ResourceManager::GetText(ResourceType res)
{
    switch (res)
    {
		// Todo: cache strings?
        case ResourceType::Gold: return StringTable::Lookup(IDS_GOLD);
        case ResourceType::Rum: return StringTable::Lookup(IDS_RUM);
        case ResourceType::Wood: return StringTable::Lookup(IDS_WOOD);
        case ResourceType::Card: return StringTable::Lookup(IDS_CARD);
    }
    return NULL;
}
