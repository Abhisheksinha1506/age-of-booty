#include "stdafx.h"
#include "ShopFacet.h"
#include "PlayerFacet.h"
#include "Player\Player.h"
#include "Facets\ResourceFacet.h"
#include "Facets\BuildingFacet.h"
#include "World\Map.h"
#include "World\PortFinder.h"

//-----------------------------------------------------------------------------
// ShopFacet:: Public member functions
//-----------------------------------------------------------------------------

ShopFacet::ShopFacet()
{
	Reset();
}

void ShopFacet::Reset()
{
	for( int i = 0; i < NUM_SHOP_GOODS; i++ )
	{
		m_goods[i].SetGood( Good::None );
	}
	m_requireBuyerAdjacency = false;
	SetXuiSceneName( NULL );
}

void ShopFacet::SetGood( int goodIndex, Good good )
{
	ASSERT( goodIndex >= 0 && goodIndex < NUM_SHOP_GOODS );
	if( (goodIndex < 0) || (goodIndex >= NUM_SHOP_GOODS) )
		return;

	m_goods[ goodIndex ].SetGood( good.GetType() );
}

void ShopFacet::SetXuiSceneName( const char *xuiScene )
{
	if( xuiScene != NULL )
	{
		strncpy( m_XuiScene, xuiScene, 256 );
	}
	else
	{
		m_XuiScene[0] = 0;
	}
}

const char* ShopFacet::GetXuiSceneName()
{
	return m_XuiScene;
}

int ShopFacet::GetNumGoods()
{
    return NUM_SHOP_GOODS;
}

Good ShopFacet::GetGood( int goodIndex )
{
    if( (goodIndex >= 0) && (goodIndex < GetNumGoods()) )
    {
        return m_goods[goodIndex];
    }
	return Good( Good::None );
}

bool ShopFacet::InShoppingLocation(Player* player)
{
	if (player != NULL)
	{
		// If the player hasn't moved yet, allow them to buy from their current location.
		if ( player->GetPlayerFacet()->HasMoved() )
		{
			if (m_requireBuyerAdjacency == true)
			{
				PortFinder ports;
				ports.Find( GetParent() );
				if (!ports.Contains( player->GetHexPosition() ))
				{
					return false;
				}
			}
		}
		return true;
	}
	return false;
}


/// <summary>
/// Returns true if this shop will offer to sell the specific good
/// to the given player.  Takes into account whether the player can
/// afford it and the player's game state.
/// </summary>
bool ShopFacet::WillSellGood(Good good, Player *player)
{
	if ((good == Good::None) || (player->CanAfford(good) == false))
        return false;

	if (WillSellTo(player->GetShip()) == false)
        return false;

	// If the player hasn't moved yet, allow them to buy from their current location.
	if ( !InShoppingLocation(player) )
	{
		return false;
	}
	
	return player->BuyLoot(this, good, false);    // false = Test if player can buy loot
}

/// <summary>
/// Returns true if this shop will consider selling anything to the
/// passed in entity and returns false otherwise.
/// </summary>
bool ShopFacet::WillSellTo(BaseEntity *entity)
{
	BaseEntity *parent = GetParent();
	TeamId mine = parent->GetTeam();

	// Special case if shop is attached to a ResourceFacet
	ResourceFacet *resource = parent->GetFacet<ResourceFacet>();
	if( resource != NULL )
	{
		mine = resource->GetTeam();
	}

    TeamId theirs = entity->GetTeam();

    // Otherwise, shops only sell to people in the same Team.
    return (mine == theirs);
}

//-----------------------------------------------------------------------------

ShopState ShopFacet::GetShopState( Player *player )
{
	ShopState state;
	for( int i = 0; i < GetNumGoods(); i++ )
	{
		Good good = GetGood(i);
		ShopState::GoodState& gstate = state.Good[i];
		if( good.GetType() == Good::None )
		{
			gstate.CanBuy = false;
			gstate.NumOwned = 0;
		}
		else
		{
			gstate.CanBuy = WillSellGood( good, player );
			gstate.NumOwned = GetNumGoodOwned( player, good );
		}
	}
	return state;
}

//-----------------------------------------------------------------------------
// Private member functions
//-----------------------------------------------------------------------------
int ShopFacet::GetNumGoodOwned( Player *player, Good good )
{
	int num_good = 0;
	switch( good.GetType() )
	{
		case Good::None:
			break;
		case Good::ShipArmor:
		case Good::ShipCannon:
		case Good::ShipSpeed:
			num_good = player->GetNumUpgrades( good.GetType() );
			break;
		case Good::TownUpgrade:
		{
			BuildingFacet *building = GetParent()->GetFacet<BuildingFacet>();
			if( building != NULL )
			{
				num_good = building->GetNumUpgrades();
			}
			break;
		}
		default:
			ERROR( "Unknown Good!" );
			break;
	}
	return num_good;
}


//-----------------------------------------------------------------------------
// ShoppingGood:: Static member functions
//-----------------------------------------------------------------------------
Cargo Good::CostOf(Good::Type good)
{
// Todo: optimize by returning references to static Cargo instances?
	switch (good)
	{
		case Good::ShipArmor: // upgrade
		case Good::ShipCannon: // upgrade
		case Good::ShipSpeed: return Cargo( Config.ShipUpgradeCost );
		case Good::TownUpgrade: return Cargo( Config.TownUpgradeCost );
	}
	ASSERT_MESSAGE(false, "invalid good type");
	return Cargo();
}
