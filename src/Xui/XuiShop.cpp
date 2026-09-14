//-----------------------------------------------------------------------------
// Implements the xui hookup between the game and the ShipUpgrade screen
//
// ShipUpgrade.xur
//-----------------------------------------------------------------------------

#include "stdafx.h"
#include "XuiShop.h"
#include "Player\Cargo.h"
#include "Facets\PlayerFacet.h"
#include "Player\PlayerManager.h"


ShopObjects::ShopObjects()
{
	InitValues();
}

void ShopObjects::InitValues()
{
	Root = NULL;
	ShopObject = NULL;
	CurrentShop = EntityId::Invalid;
	
	for( int i = 0; i < NUM_SHOP_GOODS; i++ )
	{
		State.Good[i].CanBuy = false;
		State.Good[i].NumOwned = 0;
		ShopItems[i].ItemButton = NULL;
		ShopItems[i].ItemCount.clear();
	}
}

void ShopObjects::FindChildXuiObjects( HXUIOBJ node )
{
	HRESULT hr;
	HXUIOBJ child = NULL;
	XuiElementGetFirstChild( node, &child );
	while( child != NULL )
	{
		LPCWSTR l_name;
		hr = XuiElementGetId( child, &l_name );
		char name[256];
		wcstombs( name, l_name, 256 );
		if( SUCCEEDED(hr) )
		{
			if( strstr( name, "Item" ) == name )
			{
				// name starts with "Item"
				char *parse = name + 4;
				int item_number = atoi( parse );

				ASSERT_MESSAGE( (item_number >= 0) && (item_number < NUM_SHOP_GOODS), "Unexpected Xui element name" );
				if( (item_number >= 0) && (item_number < NUM_SHOP_GOODS) )
				{
					while( (*parse) >= '0' && (*parse) <= '9' )
					{
						parse++;
					}
					if( strstr( parse, "Button" ) == parse )
					{
						ShopItems[ item_number ].ItemButton = child;
					}
					else if( strstr( parse, "Num" ) == parse )
					{
						parse = parse + 3;
						int count = atoi( parse );
						if( count >= (int)ShopItems[item_number].ItemCount.size() )
						{
							ShopItems[item_number].ItemCount.resize( count + 1 );
						}
						ShopItems[ item_number ].ItemCount[ count ] = child;
					}
				}
			}
			else if( stricmp( name, "CanUpgradeDisplay" ) == 0 )
			{
				m_canUpgradeDisplay = child;
			}
		}

		// Recursively look at all objects under the passed in node
		FindChildXuiObjects( child );

		XuiElementGetNext( child, &child );
	}
}

//-----------------------------------------------------------------------------
