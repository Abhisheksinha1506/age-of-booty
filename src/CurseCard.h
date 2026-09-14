#pragma once

//-----------------------------------------------------------------------------

struct CardTypeEnum
{
	enum Enum
	{
		None,
		StealGold,		// steals gold
		StealWood,		// steals wood
		StealRum,		// steals rum
		PowderKeg,		// drops exploding crate
		GhostShip,		// invisibility
		Whirlpool,		// random teleporter
		MAX,
	};
};
typedef CardTypeEnum::Enum CardType;

//-----------------------------------------------------------------------------

struct CurseCard // deck of cursed cards
{
public: // static public functions

	//Returns a random card from the ones that are allowed
	//if all cards are disabled, it will return none
	static CurseCard GetRandomCard( Player *player );
	// Returns a card weighted towards what the player needs
	static CardType GetRandomStealCard( Player *player ); 
	static ResourceType GetResourceType( CardType type );
	static TeamId FindMost( ResourceType res, TeamId ignore );
	static int GetExpectedReward( ResourceType res, Player *ignore );

public: // public member functions

	enum Result
	{
		CardFailed = 0,
		CardUsed   = 1,
		CardCancel = 2,
	};

	CurseCard();
	CurseCard( CardType type );
	ResourceType GetResourceType() { return GetResourceType( Type ); }
    TeamId FindMost( TeamId ignore );
    int GetExpectedReward( Player *ignore );
	Result Activate( Player *player, TeamId target, Point cursorXY );

	void Clear()
	{
		Type = CardType::None;
	}
	bool IsValid() const
	{
		return Type != CardType::None;
	}
	void Initialize (byte packetValue)
	{
		assert(packetValue >= CardTypeEnum::None && packetValue <= CardTypeEnum::MAX);
		Type = CardType(packetValue);
	}

protected:

	bool UseStealCard( Player *player, TeamId target );                                   

public: // public member variables

	CardType Type;
};
