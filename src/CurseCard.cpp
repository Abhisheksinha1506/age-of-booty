#include "stdafx.h"
#include "CurseCard.h"
#include "World\World.h"
#include "Facets\PlayerFacet.h"
#include "Player\Player.h"
#include "Player\PlayerManager.h"

//-----------------------------------------------------------------------------
// File scope helper class
//-----------------------------------------------------------------------------

class CardPicker
{
public:
    struct Node
    {
	public:
        Node( CardType type, float score ):m_type(type), m_score(score) {}
		float GetScore() { return m_score; }
		CardType GetType() { return m_type; }
	private:
		CardType m_type;
        float m_score; // higher = better
    };

    void Clear()
    {
        m_nodeList.clear();
    }

    void Add(CardType type, float score)
    {
		m_nodeList.push_back( Node(type, score) );
    }

    float GetTotal()
    {
        float total = 0;
		for( int i = 0; i < (int)m_nodeList.size(); i++ )
		{
			total += m_nodeList[i].GetScore();
		}
        return total;
    }

    CardType PickRandom()
    {
        float total = GetTotal();
		float value = (float)(total * Global.Random.NextDouble());
        float pos = 0;
		for( int i = 0; i < (int)m_nodeList.size(); i++ )
		{
			pos += m_nodeList[i].GetScore();
			if( value <= pos )
			{
				return m_nodeList[i].GetType();
			}
		}
		ASSERT_MESSAGE(false, "no card types?");
		return CardType::None;
    }

private:
	std::vector<Node> m_nodeList;
};

//-----------------------------------------------------------------------------
// Static functions
//-----------------------------------------------------------------------------

#if FALSE
CardType CurseCard::GetRandomStealCard( Player *player )
{
	CardType card_type = CardType::None;
	// TODO: this loop is very non-optimal
	Cargo curses_available(Config.CursesAvailable);

	CardType cards[] = { CardType::StealGold, CardType::StealWood, CardType::StealRum };

	Cargo *cargo = Team::GetCargo( player->GetTeam() );
	do
	{
		CardPicker picker;
		for (int i=0; i<countof(cards); ++i)
		{
			float value = 0;
			CardType type = cards[i];
			ResourceType res = GetResourceType(type);
			if (res != ResourceType::None)
			{
				int count = cargo->GetCount(res);
				// higher = better
				float t = (float)count / Config.MaxCargo;
				if (t < 0.25f)
					value = 6;
				else if (t < 0.5f)
					value = 4;
				else if (t < 0.75f)
					value = 2;
				else
					value = 1;
			}
			else
			{
				// Todo: alternate or average value?
				value = 1;
			}
			if (value > 0)
			{
				picker.Add(type, value);
			}
		}
		card_type = picker.PickRandom();
		if (card_type == CardType::None)
		{
			card_type = (CardType)Global.Random.Next( CardType::None + 1, CardType::MAX );
		}
		ASSERT(card_type != CardType::None);
		ASSERT(card_type != CardType::MAX);
	}
	while (curses_available.GetCount(GetResourceType(card_type)) == 0);

	return card_type;
}
#endif

//-----------------------------------------------------------------------------

CurseCard CurseCard::GetRandomCard( Player* player )
{
	int count = 0;
	CardType cards[6];

	if( Game.Settings.GhostShip ) cards[count++] = CardType::GhostShip;
	if( Game.Settings.PowderKeg ) cards[count++] = CardType::PowderKeg;
	if( Game.Settings.Whirlpool ) cards[count++] = CardType::Whirlpool;
	if( Game.Settings.Pilfery   )
	{
		cards[count++] = CardType::StealGold;
		cards[count++] = CardType::StealRum;
		cards[count++] = CardType::StealWood;
	}

	CardType card_type = CardType::None;
	if (count > 0)
	{
		int index = Global.Random.Next(count);
		card_type = cards[index];
	}
	return CurseCard( card_type );
}

//-----------------------------------------------------------------------------

ResourceType CurseCard::GetResourceType( CardType type )
{
switch( type )
{
	case CardType::StealGold: return ResourceType::Gold;
	case CardType::StealWood: return ResourceType::Wood;
	case CardType::StealRum: return ResourceType::Rum;
}
return ResourceType::None;
}

//-----------------------------------------------------------------------------

#include "Util\PointEvaluator.h" // WeightList

TeamId CurseCard::FindMost( ResourceType res, TeamId ignore )
{
	TeamId result = TeamId::Invalid;
	if (res != ResourceType::None)
	{
		WeightList<TeamId> eval;
		TeamList list = Team::GetActiveTeams();
		for (unsigned i=0; i<list.size(); ++i)
		{
			TeamId team = list[i];
			if (team != ignore)
			{
				Cargo* cargo = Team::GetCargo(team);
				int loot = cargo->GetCount(res);
				int score = Team::GetScore(team);
				// in case of tie, steal from whoever has the point lead
				int weight = loot * 100 + score;
				eval.Add( team, weight );
			}
		}
		if (!eval.PickHighest(result))
		{
			assert(result == TeamId::Invalid);
		}
	}
	return result;
}

TeamId CurseCard::FindMost( TeamId ignore )
{
    return CurseCard::FindMost(GetResourceType(), ignore);
}

//-----------------------------------------------------------------------------

int CurseCard::GetExpectedReward( ResourceType res, Player *ignore )
{
    int count = 0;
    if (ignore != NULL)
    {
        TeamId target = FindMost( res, ignore->GetTeam() );
		Cargo* cargo = Team::GetCargo( target );
		if (cargo != NULL)
		{
            int steal = cargo->GetCount( res );
            count = Math::Min( Config.CurseSteal, steal );
        }
    }
	else
	{
		ERROR("no player?");
	}
    return count;
}

int CurseCard::GetExpectedReward( Player *ignore )
{
    int count = 0;
    if(Type != CardType::None)
    {
        count = CurseCard::GetExpectedReward(GetResourceType(), ignore);
    }
    return count;
}

//-----------------------------------------------------------------------------
// Public member functions
//-----------------------------------------------------------------------------

CurseCard::CurseCard()
{
	Type = CardType::None;
}

CurseCard::CurseCard( CardType type )
{
	Type = type;
}

//-----------------------------------------------------------------------------

bool CurseCard::UseStealCard( Player *player, TeamId target )
{
    bool work = false;
	ResourceType res = GetResourceType();
	Cargo *cargo = Team::GetCargo( target );
	if (cargo != NULL)
	{
		int count = cargo->GetCount(res);
		if (count > 0)
		{
			Cargo steal;
			Cargo targetCargo;
			targetCargo.Add(*cargo);
			count = Math::Min(count, Config.CurseSteal);
			count = Math::Min(count, targetCargo.GetCount(res));
			steal.Add(res, count); // note: steals this amount even if you can't store it all
			targetCargo.Subtract(steal);
			Router.UpdateCargo( target, &targetCargo );
			player->GiveCargo(steal);
			Router.CargoStolenFX(target, res, count);
			Router.SoundCue( AudioCue::ResourceLost, target, AUDIO_POSITION_NONE );
			work = true;
		}
	}
	return work;
}

CurseCard::Result CurseCard::Activate( Player *player, TeamId target, Point cursorPos )
{
	CurseCard::Result result = CurseCard::CardFailed;
	if (Network.IsServer())
	{
		switch(Type)
		{
		case CardType::StealRum:
		case CardType::StealGold:
		case CardType::StealWood:
			if (UseStealCard(player,target))
			{
				result = CurseCard::CardUsed;
			}
			else
			{
				result = CurseCard::CardFailed;
			}
			break;
		case CardType::PowderKeg:
			result = CurseCard::CardCancel;
			if (World.IsSailable(cursorPos)) // water and not blocked
			{
				if (World.IsVacant(cursorPos)) // no ships or crates
				{
					Router.SpawnBomb( cursorPos, player->GetPlayerId() );
					result = CurseCard::CardUsed;
				}
			}
			break;
		case CardType::GhostShip:
			player->SetGhostShip();
			result = CurseCard::CardUsed;
			break;
		case CardType::Whirlpool:
			result = CurseCard::CardCancel;
			if (World.IsSailable(cursorPos))
			{
				Router.SpawnWhirlpool(cursorPos, player->GetPlayerId());
				Router.SoundCue( AudioCue::WhirlpoolPlaced, TeamId::Invalid, cursorPos );
				result = CurseCard::CardUsed;
			}
			break;
		}
	}
    return result;
}