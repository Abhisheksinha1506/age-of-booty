#pragma once
#include "BaseFacet.h"
#include "ShopGood.h"

#define NUM_SHOP_GOODS 3

//-----------------------------------------------------------------------------

// Describes a player's view of a shop in terms of what
// is available to purchase and what is already owned.
struct ShopState
{
	struct GoodState
	{
		GoodState()
		{
			CanBuy = false;
			NumOwned = 0;
		}
		bool CanBuy;
		int NumOwned;
	};

	GoodState Good[NUM_SHOP_GOODS];
};

//-----------------------------------------------------------------------------

class ShopFacet : public BaseFacet
{
	DEFINE_CLASS_ID( ShopFacet );

public: // Public member functions --------------------------------------------
	ShopFacet();

	void Reset(); // Resets ShopFacet back to its default state of not selling anything
	void SetGood( int goodIndex, Good good );
	void SetAdjacencyRequired( bool adjacencyRequired );
	void SetXuiSceneName( const char *xuiScene );
	const char* GetXuiSceneName();

    virtual void Update();

	int GetNumGoods();
	Good GetGood( int goodIndex );

	// return (true) if the player location is valid for shopping
	bool InShoppingLocation(Player* player);

	bool WillSellGood(Good good, Player *player);

	bool WillSellTo(BaseEntity *entity);

	ShopState GetShopState( Player *player );

private: // Private member functions ------------------------------------------
	int GetNumGoodOwned( Player *player, Good good );

private: // Private member variables ------------------------------------------
	Good m_goods[NUM_SHOP_GOODS];
	bool m_requireBuyerAdjacency;
	char m_XuiScene[256];
};


//-----------------------------------------------------------------------------
// Inline implementation
//-----------------------------------------------------------------------------

// ShopFacet ------------------------------------------------------------------
inline void ShopFacet::SetAdjacencyRequired( bool adjacencyRequired )
{
	m_requireBuyerAdjacency = adjacencyRequired;
}

inline void ShopFacet::Update()
{
	// Nothing to update
}
