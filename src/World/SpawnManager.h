#pragma once

// Singleton
extern class SpawnManagerClass SpawnManager;

//-----------------------------------------------------------------------------

class SpawnManagerClass
{
public:

	SpawnManagerClass()
	{
		assert(this == &SpawnManager); // Enforce single instance!
		m_nextSpawn = 0;
	}

	// return (true) if object spawned
	bool TrySpawnCrate();
	bool TrySpawnFrigate();
	bool TrySpawnVillage();

	void HandlePacket(class SpawnVillagePacket& packet);
	BaseEntity* HandlePacket(class SpawnCratePacket& packet);
	void HandlePacket(class SpawnEntityPacket& packet);

	void Update();

	// call this after harvest/pickups to prevent immediate respawn
	void DelaySpawn();

private:

	float m_nextSpawn; // next Global.GetTime() to try and spawn entities

};