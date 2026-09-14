#pragma once

#include "BaseFacet.h"
#include "CombatData.h"
#include "Config.h"
#include "Player\Team.h"
#include "Signals.h"
#include "EntityManager.h"
#include "EntityHandle.h"
#include "ParticleSystem\EffectList.h"

class ParticleEffect;

    enum CombatResult
    {
        Invalid,
        Hit,
        Miss,
    };

typedef std::vector<EntityId> TargetList;

//-----------------------------------------------------------------------------

class CombatFacet;

    class UnresolvedAttack
    {
	public:

        EntityHandle Attacker;
        EntityHandle Defender;

        float Time;
        CombatResult Result;

        UnresolvedAttack(CombatFacet* attacker, CombatFacet* defender, float time, CombatResult result);
    };

//=============================================================================
// CombatFacet encapsulates everything about fighting between entities.
// Health, weapons, range, speed, accuracy.  This is the guts of our combat
// model and should only deal with the core mechanics of combat.
//=============================================================================
class CombatFacet : public BaseFacet
{
	DEFINE_CLASS_ID( CombatFacet );

public: // Public member functions ============================================

	CombatFacet();
	virtual ~CombatFacet();

	void Reset();

	void ClearEffects()
	{
		m_effectList.DestroyAll();
	}

	void SetHealth( int health );
	void SetMaxHealth( int maxHealth );
	void SetCannons( int numCannons );
	void SetSpeed( float speed );
	void SetTeam( TeamId team );

	int GetHealth() { return m_health; }
	int GetMaxHealth() { return m_maxHealth; }
	float GetHealthPercent() { return (m_maxHealth > 0) ? float(m_health)/m_maxHealth : 1.0f; }

	int GetCannons() { return m_cannons; }
	float GetCannonRange() { return (m_data != NULL) ? m_data->AttackRange : 0; }
	float GetSpeed() { return m_speed; }
	TeamId GetTeam() { return m_team; }

	// Invisible combat facets can still attack, but aren't targeted by enemies
	// Visibility is set to false when ghosted and set to true when unghosting
	// or after amnesty timer expires.
	void SetVisible(bool visible);
	bool HasAmnesty() { return m_amnestyTimer > 0.0f; }

	void Initialize(const CombatData& data);

    // shopping
    void AddMaxHealth(int a);

	void AddHealth(int h)
    {
        // Don't set health above MaxHealth
		int target_health = Math::Min<int>(m_health + h, m_maxHealth);
        SetHealth(target_health);
    }

    void RestoreHealth()
    {
        SetHealth( m_maxHealth );
    }

	void Update();

    bool IsFighting() const
    {
        return !m_targets.empty();
    }

	void HandlePacket(const class DamagePacket& attack);
	void HandlePacket(const class UnresolvedAttackPacket& packet);
	void HandlePacket(const class UpdateCombatFacetPacket& packet);
	void HandlePacket(const class SetHealthPacket& packet);

private:

	void UpdateEffects();
	void UpdateDamageFX(EffectArchetype* arch);

	static void FinishAttack(CombatFacet* attacker, CombatFacet* defender);

	// Server subtracts points of damage from health
    void DoDamage(int damage);

	float HitChance() { return (m_data != NULL) ? m_data->HitChance : 0.5f; }
    float EvadeChance() { return 0.0f; } // Todo: remove this concept?
    int DamagePerShot() { return 1; }
	float FiringAngle() { return (m_data != NULL) ? m_data->FiringAngle : 2*PI; }

	static CombatResult GetCombatResult(CombatFacet* attacker, CombatFacet* defender);

    /// <summary>
    /// Updates the facet's target list to contain all hostile combat
    /// entities in range
    /// </summary>
	void RefreshTargets();

    /// <summary>
    /// Updates m_unresolvedAttacks and resolves them as necessary
    /// </summary>
	void UpdateAttacks();

    void CheckDistress(CombatFacet* enemy);

	// public?
    void AddTarget(CombatFacet* entity);

	// public?
    void RemoveTarget(CombatFacet* entity);
    void RemoveTarget(EntityId ent);

	void CreateAttackEffects(const UnresolvedAttack& attack);

	void Attack(CombatFacet* target);

    void AddHealthOverTime(int health)
    {
        m_timeDelayHealth += health;
    }
    int GetHealthToAddOverTime()
    {
        return m_timeDelayHealth;
    }

public:

	int GetTargetHealth()
    {
        return m_health + GetHealthToAddOverTime();
    }

	const TargetList GetCurrentTargets() const;

	void SetTargetHealth( int targetHealth )
	{
		int current_target = GetTargetHealth();
		int health_to_add = targetHealth - current_target;
		if( health_to_add > 0 )
		{
			AddHealthOverTime( health_to_add );
		}
		else if( health_to_add < 0 )
		{
			StopAddingHealthOverTime();
			SetHealth( targetHealth );
		}
	}
	void StopAddingHealthOverTime()
    {
        m_timeDelayHealth = 0;
    }

	// Note: only call with SendWorldInfo() and these flags would cause double sends
	void InitWorld()
	{
		// Clear the send update flags
        m_sendFullUpdatePacket = false;
        m_sendHealthUpdatePacket = false;
	}

private:

	float GetBuildHealthTime() { return Config.TownBuildHealthTime; }

	float AttackRate()
	{
		int guns = GetCannons();
		if (guns < 1)
		{
			ERROR("no cannons?");
			guns = 1;
		}
		return Config.CannonSecondsPerShot / guns;
	}

    float GetCombatRange();

    /// <summary>
    /// return the values to define an optional firing cone
    /// --> coneAngle = full angle or 2*PI for a sphere
    /// </summary>
    void GetFiringData(__out Vector4& dir, __out float& coneAngle);

    bool InFiringRange(Vector4 target)
    {
        Vector4 fireDir;
        float coneAngle;
        GetFiringData(fireDir, coneAngle);
		Vector4 vec = target - GetParent()->GetWorldPosition();
        float dist = vec.Length();
        if (dist < 1)
        {
            return true; // too close?
        }
        if (dist < GetCombatRange())
        {
            float halfAngle = coneAngle / 2;
			if (halfAngle >= PI)
            {
                return true;
            }
            else
            {
				float cosAngle = Vector4::Dot(vec, fireDir) / dist;
				float cosCone = (float)Math::Cos(halfAngle);
                if (cosAngle+0.01f > cosCone)
                {
                    return true;
                }
            }
        }
        return false;
    }

    /// <summary>
    /// Resolves a single attack
    /// </summary>
    /// <param name="attacker">Entity attacking</param>
    /// <param name="defender">Entity being attacked</param>
    static void ResolveAttack(const UnresolvedAttack& attack);

    void WonCombat(CombatFacet* opponent)
    {
        WonCombatSignal sig(this, opponent);
        GetParent()->Signal(sig);
    }

    void LostCombat(CombatFacet* opponent)
    {
        LostCombatSignal sig(this, opponent);
        GetParent()->Signal(sig);
    }

private: // Private member variables ==========================================

	// Values that need to be sent across the network
	const CombatData* m_data; // pointer to tileset data
	int m_health;
	int m_maxHealth;
	int m_cannons;
	float m_speed;
	TeamId m_team;
	TargetList m_targets;
	float m_nextAttack;

	bool m_visible;			// Cache of Ghosted state. Faster than getting Player Facet all the time
	float m_amnestyTimer;	// How long before enemies can shoot me?

    // Flag indicating more then just health has changed in this facet
    // and a full update should be sent to all clients.  Should only be
    // set on the server.
    bool m_sendFullUpdatePacket;
    bool m_sendHealthUpdatePacket;

	// (true) = object cannot be damaged
	// ie. PirateBases are invulnerable
	bool m_invulnerable;

    int m_timeDelayHealth;        // Extra health that's in the process of being built
    float m_nextHealthTick;    // Game time to add next health tick
    //int m_timeDelayCannons;       // Same thing for cannons
    //float m_nextCannonTick;

    float m_lastAttackOnBuilding;

	SharpVector<UnresolvedAttack> m_unresolvedAttacks;

	EffectList m_effectList;
};


inline UnresolvedAttack::UnresolvedAttack(CombatFacet* attacker, CombatFacet* defender, float time, CombatResult result)
{
	Attacker.SetEntity( attacker->GetParent() );
	Defender.SetEntity( defender->GetParent() );
    Time = time;
    Result = result;
}

inline void CombatFacet::AddMaxHealth(int a)
{
    SetMaxHealth(m_maxHealth + a);
}
