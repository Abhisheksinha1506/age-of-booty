#pragma once
#include "World\ResourceType.h"

class Cargo
{
public:

	Cargo();
    Cargo(ResourceValues<int>); // Todo: Use ResourceType<int> instead
    Cargo(int seed);

	void Clear();
	void Add(ResourceType res, int count); // positive count
	void Subtract(ResourceType res, int count); // positive count
	void Add(const Cargo& cargo);
    bool AddClamped(const Cargo& cargo, int max, int* waste);
	void Subtract(const Cargo& cargo);
    void Pad();
	int GetTotal() const;
	int GetCount(ResourceType res) const;
	ResourceType GetResourceType() const;
	ResourceType PickRandomItem() const;
	bool CanAfford( const Cargo &loot ) const;

	// Todo: restrict use to packets?
	void Set(ResourceType res, int count);

public:
    static void GiveCargoParticleEffect(ResourceType res, Vector4 worldPos);

private:
	int m_list[ResourceType::MAX];
};
