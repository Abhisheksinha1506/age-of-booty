#pragma once

#include "IdManager.h"
#include "Util\ClassId.h"
#include "Util\BaseSignal.h"
#include "BaseFacet.h"
#include "Player\Team.h"

class Tile;
class Type;
class BaseFacet;
class Camera3d;

struct FacetItem
{
	ClassId		Class;
	BaseFacet*	Facet;

	FacetItem(BaseFacet* facet)
	{
		Facet = facet;
		Class = facet->GetClassId();
	}
};

typedef std::vector<FacetItem> FacetList;

//-----------------------------------------------------------------------------
// TODO: Move this enum somewhere else.  I don't like it here, but
//       the packet that uses it is handled by BaseEntity.
struct FxTypeEnum
{
	enum Enum
	{
		ResourceProduction,
		BombExplosion,
		VillageDeath,
		TownDeath,
	};
};
typedef FxTypeEnum::Enum FxType;

//-----------------------------------------------------------------------------

// Todo: change SignalHandler to functor?
class BaseEntity : public SignalHandler
{
public:

	BaseEntity(Tile* archetype);
	~BaseEntity();

	void ResetFacets();

	// Returns the first facet of the given type in this entity.  Generally,
	// this function should not be called.  Use GetFacet<SpecificFacet>()
	// instead, for a type safe way to do the same thing with less typing.
	BaseFacet* GetFacet( ClassId type ) const;
	template <class Type> Type* GetFacet() const;

    void AddFacet(BaseFacet *facet);

	void Update();

	void SetId( EntityId id );
	EntityId GetId();

	TeamId GetTeam();
	void SetTeam( TeamId team );
	void MakeNeutral();

	// TODO: Does it make sense to keep track of Hex Grid position independent
	//       of world position?
	void SetHexPosition( Point pos );
	Point GetHexPosition() const;
	void SetWorldPosition( VECTOR_PARM pos );
	VECTOR GetWorldPosition();			// Position of entity in 3d world space
	Matrix GetOrientation();			// Just orientation (rotation)
	Matrix GetTransform();	// Full transform matrix (Orientation * Position)
	void GetTransform(Matrix& result);	// Full transform matrix (Orientation * Position)

	const Matrix& GetDistortion();
	void SetDistortion(const Matrix& mat);

	float GetHexAngleRadians()
	{
		float radians = m_hexAngle * PI * 0.3333333333333f;
		return radians;
	}
	// TODO: this should return Hex::Direction?
	int GetHexAngle() { return m_hexAngle; }
	void SetHexAngle( int hexAngle ); // Sets Orientation based on hex angles (0..5) which maps to the range (0 .. 2Pi)
	void SetOrientation(const Matrix& mat); // Just orientation (rotation)

	void Draw( const Camera3d &camera );
	virtual void DeserializeAscii( FILE *file );

    virtual void MoveTo(Point pos);

	// Is this entity flagged for deletion.  NOT the same as health == 0
	bool IsDead() const;
	void SetDead();

	void HandlePacket(const class UpdateEntityPacket& packet);
	void HandlePacket(const class VisualFxPacket& packet);

	const Tile* GetTile()
	{
		return m_tile;
	}

	// Todo: only allows a single callback?
	BaseFunctor0 OnDamage;

protected:

	void CreateFX(class EffectArchetype* arch);

private:

	EntityId m_id;
	bool m_dead;
	FacetList m_facetList;
	const Tile* m_tile; // entity description

	// m_worldPosition and m_hexPosition should always be in sync.
	// To maintain this correlation, don't set either of these directly,
	// instead call SetHexPosition or SetWorldPosition
	// TODO: Is it better to keep a cached copy of m_hexPosition or should
	//       we recompute it whenever we need it? (The conversion is not cheap)
	VECTOR m_worldPosition;
	Point m_hexPosition;

	int m_hexAngle;       // 0..5 "angle" of which direction the hex is facing (should be in sync with m_orientation for static models)
	Matrix m_orientation; // rotation matrix, translation is not used.
	Matrix m_distortion;		// optional temporary distortion
};



//=============================================================================
// Inline implementation
//=============================================================================

template <class Type>
inline Type* BaseEntity::GetFacet() const
{
	BaseFacet* facet = GetFacet( Type::StaticClassId() );
	return reinterpret_cast<Type*>(facet);
}

inline EntityId BaseEntity::GetId()
{
	return m_id;
}

inline void BaseEntity::MakeNeutral()
{
	SetTeam( TeamId::Neutral );
}

inline Point BaseEntity::GetHexPosition() const
{
	return m_hexPosition;
}


inline VECTOR BaseEntity::GetWorldPosition()
{
	return m_worldPosition;
}

inline const Matrix& BaseEntity::GetDistortion()
{
	return m_distortion;
}

inline void BaseEntity::SetDistortion(const Matrix& mat)
{
	m_distortion = mat;
}

inline bool BaseEntity::IsDead() const
{
	return m_dead;
}

inline void BaseEntity::SetDead()
{
	m_dead = true;
}

//-----------------------------------------------------------------------------

// allow the possibility of a NULL entity pointer
template <class Type> Type* GetFacet (BaseEntity* entity)
{
	if (entity != NULL)
	{
		return entity->GetFacet<Type>();
	}
	return NULL;
}
