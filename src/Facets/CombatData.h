#pragma once

#define MAX_HEALTH			30	// ie. no health value for ship/town etc. can go above this
#define MAX_CANNONS			4
#define MAX_SPEED			10
#define MAX_COMBAT_RANGE	5

struct CombatData
{
	int		InitialHealth;
	int		MaxHealth;
	int		InitialCannons;
	float	InitialMoveRate;
	float	AttackRange;
	float	HitChance;		// 0 .. 1.0
	float	FiringAngle;
	bool	Invulnerable;

	void SetDefaults()
	{
		InitialHealth = 1;
		MaxHealth = 1;
		InitialCannons = 0;
		InitialMoveRate = 0;
		AttackRange = 0;
		HitChance = 0;
		FiringAngle = 2*PI;
		Invulnerable = false;
	}

	void SetInvulnerable(bool flag)
	{
		Invulnerable = false;
	}

	void SetHealth(int health)
	{
		if (health >= 0 && health < MAX_HEALTH)
		{
			InitialHealth = health;
		}
		else
		{
			ERROR("Invalid health value: %d\n", health);
		}
	}
	void SetMaxHealth(int health)
	{
		if (health >= 0 && health < MAX_HEALTH)
		{
			MaxHealth = health;
		}
		else
		{
			ERROR("Invalid health value: %d\n", health);
		}
	}

	void SetNumCannons(int guns)
	{
		if (guns >= 0 && guns <= MAX_CANNONS)
		{
			InitialCannons = guns;
		}
		else
		{
			ERROR("Invalid cannon value: %d\n", guns);
		}
	}

	void SetMoveRate(float speed)
	{
		if (speed >= 0 && speed <= MAX_SPEED)
		{
			InitialMoveRate = speed;
		}
		else
		{
			ERROR("Invalid speed value: %g\n", speed);
		}
	}

	void SetAttachRange(float range)
	{
		if (range > 0 && range <= MAX_COMBAT_RANGE)
		{
			AttackRange = range;
		}
		else
		{
			ERROR("Invalid range value: %g\n", range);
		}
	}

	void SetHitChance(float hit)
	{
		if (hit > 0 && hit <= 1.0f)
		{
			HitChance = hit;
		}
		else
		{
			ERROR("Invalid HitChance value: %g\n", hit);
		}
	}

	void SetFiringAngle(float angle)
	{
		if (angle > 0 && angle <= 6.285f)
		{
			FiringAngle = angle;
		}
		else
		{
			ERROR("Invalid FiringAngle value: %g\n", angle);
		}
	}
};
