#pragma once

//-----------------------------------------------------------------------------

class Good // aka ShopGood
{
public:

	enum Type
	{
		None,
        ShipArmor,
        ShipCannon,
        ShipSpeed,
        TownUpgrade,
		Max,

		NUM_UPGRADES = ShipSpeed-ShipArmor+1,
	};

	Good( Type good = Type::None  )
	{
		SetGood( good );
	}

	void SetGood( Type good )
	{
		m_type = good;
	}

	Good::Type GetType() const
	{
		return m_type;
	}

	Cargo GetCost() const
	{
		return CostOf( m_type );
	}

	bool operator== (const Good& other) const
	{
		return (m_type == other.m_type);
	}

	byte ToByte() const
	{
		return (byte)m_type;
	}
	static Good FromByte(byte index)
	{
		Type type = (index < Max) ? Type(index) : None;
		return Good(type);
	}

	static int UpgradeToIndex (Type type)
	{
		ASSERT(ShipArmor==1 && ShipCannon==2 && ShipSpeed==3);
		if (type >= ShipArmor && type <= ShipSpeed)
		{
			int index = (int)type - ShipArmor;
			return index;
		}
		return -1; // Invalid
	}
	static Type UpgradeFromIndex (int index)
	{
		ASSERT(ShipArmor==1 && ShipCannon==2 && ShipSpeed==3);
		if (index >= 0 && index < NUM_UPGRADES)
		{
			Type result = Type(ShipArmor + index);
			return result;
		}
		return None;
	}

public:

	static Cargo CostOf(Type good);

private:

	Type m_type;
};
