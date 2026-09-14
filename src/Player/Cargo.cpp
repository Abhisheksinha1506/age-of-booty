#include "stdafx.h"
#include "Cargo.h"


//-----------------------------------------------------------------------------

Cargo::Cargo()
{
	Clear();
}

//-----------------------------------------------------------------------------
/// <summary>
/// cost list order is assumed to be Gold,Wood,Rum
/// </summary>
Cargo::Cargo(ResourceValues<int> cost)
{
	Clear();
	for( int i = 0; i < ResourceType::MAX; i++ )
	{
		ResourceType res_type = (ResourceType)i;
		m_list[ res_type ] = cost.Get( res_type );
	}
}

Cargo::Cargo(int nSeed)
{
    Clear();
    if (nSeed > 0)
    {
		Add(ResourceType::Gold, nSeed);
	    Add(ResourceType::Wood, nSeed);
	    Add(ResourceType::Rum, nSeed);
    }
}

//-----------------------------------------------------------------------------

void Cargo::Clear()
{
	memset(m_list,0,sizeof(m_list));
}

//-----------------------------------------------------------------------------

void Cargo::Set(ResourceType res, int count)
{
	if (res >= ResourceType::None && res < ResourceType::MAX)
	{
		m_list[res] = count;
	}
	else
	{
		ERROR("invalid resource\n");
	}
}

//-----------------------------------------------------------------------------

void Cargo::Add(ResourceType res, int count)
{
	ASSERT( res >= ResourceType::None && res < ResourceType::MAX );
	ASSERT(count >= 0);
	if (count > 0)
	{
		m_list[res] += count; // maximum only enforced by AddClamped
	}
}
void Cargo::Subtract(ResourceType res, int count)
{
	ASSERT( res >= ResourceType::None && res < ResourceType::MAX );
	ASSERT(count >= 0);
	m_list[res] = Math::Max( 0, m_list[res] - count );
}

//-----------------------------------------------------------------------------

void Cargo::Add(const Cargo& cargo)
{
	for( int res = 0; res < ResourceType::MAX; res++ )
	{
		Add( (ResourceType)res, cargo.m_list[res] );
	}
}

//-----------------------------------------------------------------------------
/// <summary>
/// Adds passed in loot to this, but only up to max of each type.
/// Negative max means unclamped.
/// Returns true if this changed, false if everything was clamped so
/// nothing changed
/// </summary>
bool Cargo::AddClamped(const Cargo& cargo, int max, int* waste)
{
    if (max < 0)
    {
        max = 255; // Todo: MAX_INT?
    }

    int before = GetTotal();

	for( int res = 0; res < ResourceType::MAX; res++ )
	{
		// Don't add (or remove) anything if we're already over the limit
		// we currently allow this as a valid initial condition for upgrades
		if (m_list[res] < max)
		{
			Add( (ResourceType)res, cargo.m_list[res] );
			m_list[res] = Math::Clamp( m_list[res], 0, max );
		}
	}

    int after = GetTotal();

    if (waste != NULL)
    {
        *waste = (before + cargo.GetTotal()) - after;
    }

    bool changed = (before != after);
    return changed;
}

//-----------------------------------------------------------------------------

void Cargo::Subtract(const Cargo& cargo)
{
	for( int res = 0; res < ResourceType::MAX; res++ )
	{
		Subtract( (ResourceType)res, cargo.m_list[res] );
	}
}

//-----------------------------------------------------------------------------


/// <summary>
/// Adds an extra unit of loot to all non-zero resources contained within.
/// </summary>
void Cargo::Pad()
{
	for( int res = 0; res < ResourceType::MAX; res++ )
	{
        if (m_list[res] > 0)
        {
            ++m_list[res];
        }
	}
}


//-----------------------------------------------------------------------------

int Cargo::GetTotal() const
{
	int total = 0;
	for( int res = 0; res < ResourceType::MAX; res++ )
	{
		total += m_list[res];
	}
	return total;
}

//-----------------------------------------------------------------------------

int Cargo::GetCount(ResourceType res) const
{
	ASSERT( res >= ResourceType::None && res < ResourceType::MAX );
	return m_list[res];
}

//-----------------------------------------------------------------------------

ResourceType Cargo::GetResourceType() const
{
	// Todo: what if multiple resources?
	for( int res = 0; res < ResourceType::MAX; res++ )
	{
		if( m_list[res] > 0 )
		{
			return (ResourceType)res;
		}
	}
	return ResourceType::None;
}

//-----------------------------------------------------------------------------

ResourceType Cargo::PickRandomItem() const
{
	int num_choices = 0;
	ResourceType choices[  ResourceType::MAX ];
	for( int res = 0; res < ResourceType::MAX; res++ )
	{
		if( m_list[res] > 0 )
		{
			choices[ num_choices++ ] = ResourceType(res);
		}
	}
	if (num_choices > 0)
	{
		int i = Global.Random.Next( num_choices );
		return choices[i];
	}
	return ResourceType::None;
}

//-----------------------------------------------------------------------------

bool Cargo::CanAfford( const Cargo &loot ) const
{
	bool can_afford = true;
	for( int res = 0; res < ResourceType::MAX; res++ )
    {
		if( GetCount((ResourceType)res) < loot.GetCount((ResourceType)res))
        {
            can_afford = false;
            break;
        }
    }
    return can_afford;
}

//-----------------------------------------------------------------------------
// Static public functions
//-----------------------------------------------------------------------------
void Cargo::GiveCargoParticleEffect(ResourceType res, Vector4 worldPos)
{
	EFFECT_ARCHETYPE(fxWood,"WoodGathered");
	EFFECT_ARCHETYPE(fxRum,"RumGathered");
	EFFECT_ARCHETYPE(fxGold,"GoldGathered");
	EFFECT_ARCHETYPE(fxCard,"CardGathered");

	EffectArchetype* arch = NULL;
	switch(res)
	{
	case ResourceTypeEnum::Wood:
		arch = fxWood;
		break;
	case ResourceTypeEnum::Gold:
		arch = fxGold;
		break;
	case ResourceTypeEnum::Rum:
		arch = fxRum;
		break;
	case ResourceTypeEnum::Card:
		arch = fxCard;
		break;
	}
	if (arch != NULL)
	{
		ParticleEffect* fx = ParticleManager.CreateEffect(arch);
		if (fx != NULL)
		{
			Matrix mat = Matrix::Identity;
			mat.SetTranslation( worldPos );
			fx->SetTransform(mat);
		}
	}
}
