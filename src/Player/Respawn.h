#pragma once

// return true if base is found
bool GetSpawnOrigin(Point& result, TeamId team);

// Game is starting
// Initial spawn no allowance for failure.
Point GetSpawnPosition(TeamId team, BaseEntity* ignore);

// Respawning
bool GetRespawnPosition(Point& result, TeamId team, BaseEntity* ignore);

Point GetWaterPort(BuildingFacet* lair);
