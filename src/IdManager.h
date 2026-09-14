#pragma once


//-----------------------------------------------------------------------------

// WARNING: this was created to prevent a problem with static initializers.
// It was possible for a global PlayerId to be initialized before PlayerId::Invalid
// PlayerId's are somewhat unique because they use (-1) instead of (0) for invalid.
template <typename Type, int Value> struct IdCreator
{
	operator Type () const
	{
		return Type( Value );
	}
};

//-----------------------------------------------------------------------------

template <typename Type> struct IdBase
{
public:
	int Id;

	friend bool operator == (Type a, Type b) { return a.Id == b.Id; }
	friend bool operator != (Type a, Type b) { return a.Id != b.Id; }
	friend bool operator < (Type a, Type b) { return a.Id < b.Id; }
	friend bool operator > (Type a, Type b) { return a.Id > b.Id; }
	friend bool operator <= (Type a, Type b) { return a.Id <= b.Id; }
	friend bool operator >= (Type a, Type b) { return a.Id >= b.Id; }

protected:
	IdBase<Type>(int id) : Id(id) {}
};

//-----------------------------------------------------------------------------

struct EntityId : IdBase<EntityId>
{
	EntityId() : IdBase(InvalidValue) {}
	static EntityId FromInt(int id) { return EntityId(id); }

	// Ids used in static constructors require use of IdCreator<>
	static const int InvalidValue = -1;
	typedef IdCreator<EntityId,InvalidValue> InvalidId;
	static const InvalidId Invalid;

protected:
	friend InvalidId;
	EntityId(int id) : IdBase(id) {}
};

//-----------------------------------------------------------------------------

struct PlayerId : IdBase<PlayerId>
{
	PlayerId() : IdBase(InvalidValue) {}
	static PlayerId FromInt(int id) { return PlayerId(id); }

	// Ids used in static constructors require use of IdCreator<>
	static const int InvalidValue = -1;
	typedef IdCreator<PlayerId,InvalidValue> InvalidId;
	static const InvalidId Invalid;

protected:
	friend InvalidId;
	PlayerId(int id) : IdBase(id) {}
};

//-----------------------------------------------------------------------------

struct TeamId : IdBase<TeamId>
{
	static const int MaxNumTeams = 8+1;

	TeamId() : IdBase(NeutralValue) {}
	static TeamId FromInt(int id) { return TeamId(id); }

	bool IsPlayer() const { return Id < NeutralValue; }
	bool IsValid() const { return Id != InvalidValue; }

#if 1 // DEBUGGING
    // cycle to next team value... only used for debugging.
    TeamId NextTeam()
    {
        int next = ((int)Id + 1);
		if (next >= NeutralValue)
		{
			next = 0;
		}
        return TeamId( next );
    }
#endif

	// Ids used in static constructors require use of IdCreator<>
	static const int NeutralValue = MaxNumTeams-1;
	typedef IdCreator<TeamId,NeutralValue> NeutralId;
	static const NeutralId Neutral;

	static const int InvalidValue = 255;
	typedef IdCreator<TeamId,InvalidValue> InvalidId;
	static const InvalidId Invalid;

protected:
	friend NeutralId;
	friend InvalidId;
	TeamId(int id) : IdBase(id) {}
};

//-----------------------------------------------------------------------------

class IdManagerClass // Entity Id Manager
{
public: // Public member functions
	IdManagerClass();
	~IdManagerClass();

	void Reset();
	EntityId AllocId();

private: // Private member variables
	int m_nextId;
};


// Singleton IdManager instance
extern IdManagerClass IdManager;
