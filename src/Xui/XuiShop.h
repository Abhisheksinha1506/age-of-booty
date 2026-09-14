#pragma once

#include "CustomXuiClass.h"
#include "Facets\ShopFacet.h" // ShopState

//-----------------------------------------------------------------------------

struct ShopItem
{
	HXUIOBJ ItemButton;
	std::vector<HXUIOBJ> ItemCount;
};

struct ShopObjects
{
public:
	ShopObjects();
	void InitValues();
	void FindChildXuiObjects( HXUIOBJ node );

public:
	HXUIOBJ Root;
	
	// TODO: Is this okay?  What if the shop is destroyed?
	EntityId CurrentShop;
	ShopState State;
	HXUIOBJ ShopObject;

	ShopItem ShopItems[NUM_SHOP_GOODS];
	
	XuiStateObject m_canUpgradeDisplay;
};

//-----------------------------------------------------------------------------
