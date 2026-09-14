#pragma once

class HudEvent
{
public:

    enum EventType
    {
        Invalid,
        PlayerDefeated,
        TownDefeated,	// brought to zero health
		TownCaptured,	// team flag raised to top
		VillageSpawned,
        VillageDefeated,
        FrigateDefeated,
		CrateSpawned,
        CrateFound,
        VictoryPointMilestone,
        CurseSteal,
        CardFailed,
        TownAttacked,
        PlayerAttacked,

		GameBegin,
		GameEnd,

		PickupCurse, // Value = CardType
		PlayerUpgraded, // Value = Good::ShipArmor, etc.
		TownUpgraded, // Player, Town

		FirstBlood, // Town was at 100% health and just received damage.
    };

	HudEvent(EventType id=Invalid, BaseEntity* atk=NULL, BaseEntity* def=NULL, unsigned value=0)
	{
		Message = id;
		Attacker = atk;
		Defender = def;
		Value = value;
	};

public:

	EventType Message;
	BaseEntity* Attacker;
	BaseEntity* Defender;
	unsigned Value;

};
