#pragma once
#include "Util\BaseSignal.h"
#include "FloatingFacet.h" // SinkType::Enum

class BaseFacet;
class CombatFacet;
class CargoFacet;
class PlayerFacet;
class ResourceFacet;
class Player;

//-----------------------------------------------------------------------------

class SignInEventSignal : public BaseSignal
{
	DEFINE_CLASS_ID(SignInEventSignal)

public:
	
	enum Enum
	{
		Invalid,
		SignIn,
		SignOut,
		ConnectToLive,
		DisconnectFromLive
	};

	Enum m_id;
	BYTE m_controllerId;

    SignInEventSignal(Enum id, BYTE controllerId)
    {
        m_id = id;
		m_controllerId = controllerId;
    }

	bool IsSignIn() const
	{
		return m_id == SignIn;
	}
	bool IsSignOut() const
	{
		return m_id == SignOut;
	}
	bool IsConnectToLive() const
	{
		return m_id == ConnectToLive;
	}
	bool IsDisconnectFromLive() const
	{
		return m_id == DisconnectFromLive;
	}
};

//-----------------------------------------------------------------------------

class PlayerEventSignal : public BaseSignal
{
	DEFINE_CLASS_ID(PlayerEventSignal)

public:
	
	enum Enum
	{
		Invalid,
		Add,
		Remove,
	};

	Enum m_id;
	PlayerId m_playerId;

    PlayerEventSignal(Enum id, PlayerId pid)
    {
        m_id = id;
		m_playerId = pid;
    }

	bool IsAdd() const
	{
		return m_id == Add;
	}
	bool IsRemove() const
	{
		return m_id == Remove;
	}
};

//-----------------------------------------------------------------------------

class WonCombatSignal : public BaseSignal
{
	DEFINE_CLASS_ID(WonCombatSignal)

public:
	
	BaseFacet* Source;
    CombatFacet* Opponent;

    WonCombatSignal(BaseFacet* facet, CombatFacet* opp)
    {
        Source = facet;
        Opponent = opp;
    }
};

//-----------------------------------------------------------------------------

class LostCombatSignal : public BaseSignal
{
	DEFINE_CLASS_ID(LostCombatSignal)

public:
	
	BaseFacet* Source;
    CombatFacet* Opponent;

    LostCombatSignal(BaseFacet* facet, CombatFacet* opp)
    {
        Source = facet;
        Opponent = opp;
    }
};

//-----------------------------------------------------------------------------

class FinishDeathSignal : public BaseSignal
{
	DEFINE_CLASS_ID(FinishDeathSignal)

public:
	
    FinishDeathSignal()
    {
    }
};

//-----------------------------------------------------------------------------

// Todo: wrap all signals with this namespace?
namespace Signal
{
	class BeginSink : public BaseSignal
    {
		DEFINE_CLASS_ID(BeginSink)

	public:

		SinkType::Enum Style;

		BeginSink(SinkType::Enum style)
		{
			Style = style;
		}
    };
	
	class EndSink : public BaseSignal
    {
		DEFINE_CLASS_ID(EndSink)

	public:

		SinkType::Enum Style;

		EndSink(SinkType::Enum style)
		{
			Style = style;
		}
    };

	class DropLoot : public BaseSignal
	{
		DEFINE_CLASS_ID(DropLoot)

	public:
		
		DropLoot() {}
    };

	class CargoChanged : public BaseSignal
	{
		DEFINE_CLASS_ID(CargoChanged)

	public:
		TeamId Team;
		//the number of each resource added or subtracted.  0 = no change, less than 0 is a loss
		//of cargo, greater than 0 is a gain of cargo
		int WoodChange;
		int GoldChange;
		int RumChange;

		CargoChanged( TeamId id, int wood, int gold, int rum ) 
		{ 
			Team = id; 
			WoodChange = wood;
			GoldChange = gold;
			RumChange = rum;
		}
	};

	class CargoStolen : public BaseSignal
	{
		DEFINE_CLASS_ID(CargoStolen)

	public:
		TeamId Team;
		ResourceType ResourceStolen;
		int NumStolen;

		CargoStolen( TeamId id, ResourceType res, int count )
		{
			Team = id;
			ResourceStolen = res;
			NumStolen = count;
		}
	};

	class ResourceHover : public BaseSignal
	{
		DEFINE_CLASS_ID(ResourceHover)

	public:

		PlayerFacet* Player;
		BaseEntity* Resource;

		ResourceHover( PlayerFacet *player, BaseEntity* res )
		{
			Player = player;
			Resource = res;
		}
	};

	class ShopChanged : public BaseSignal
	{
		DEFINE_CLASS_ID(ShopChanged)

	public:
		PlayerFacet *Player;
		Vector2 ScreenPos;

		ShopChanged( PlayerFacet *player, Vector2 screenPos )
		{
			Player = player;
			ScreenPos = screenPos;
		}
	};

	class SetMenu : public BaseSignal
	{
		DEFINE_CLASS_ID(SetMenu)

	public:
		Player *Player;
		const char *Menu;

		SetMenu( ::Player *player, const char* menu )
		{
			Player = player;
			Menu = menu;
		}
	};

	class TitleSafeAreaChanged : public BaseSignal
	{
		DEFINE_CLASS_ID(TitleSafeAreaChanged)

	public:
		TitleSafeAreaChanged()
		{
		}
	};

	class GameHint : public BaseSignal
	{
		DEFINE_CLASS_ID(GameHint)

	public:
		PlayerId Player;
		unsigned int TitleId;
		unsigned int MessageId;
		const WCHAR* ImagePath;

		GameHint( ::PlayerId player, unsigned int titleId, unsigned int messageId, const WCHAR* imagePath )
		{
			Player = player;
			TitleId = titleId;
			MessageId = messageId;
			ImagePath = imagePath;
		}
	};
}