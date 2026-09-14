#pragma once
#include "Cargo.h"

class TeamCargo
{
public:

	TeamCargo(TeamId id);

	// Clear production values and cargo (TeamId is not affected)
	void Reset();

	Cargo* GetCargo();
	void Update();
	const ResourceValues<float>& GetProductionProgress() { return m_productionProgress; }
	void GenerateResource( ResourceType res );
	bool IsInProduction( ResourceType res ) { return m_inProduction[ res ]; }

private:

	TeamId m_id;
	Cargo m_cargo;

	// Measures production of each type of resource from 0.0 to 1.0
	ResourceValues<float> m_productionProgress;
	// Returns true if is in production, false if otherwise (0.0 is not specific enough)
	bool m_inProduction[ ResourceType::MAX ];
};
