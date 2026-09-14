#pragma once

class BaseFacet
{
public:

	// All children of BaseFacet need to define ClassId as first
	// thing in their class definition...
	//
	//    DEFINE_CLASS_ID( FacetClassName );
	//
	// Enforce use of macro with pure virtual GetClassId() function
	//
	virtual ClassId GetClassId() = 0;

	inline bool IsType(ClassId type)
	{
		return type == GetClassId();
	}

public: // Public member functions ============================================

	BaseFacet();
	virtual ~BaseFacet();

	void SetParent( BaseEntity *parent );
	BaseEntity* GetParent() const;

	virtual void Reset()
	{
		// ex. player returns to lobby and needs to restore all defaults
	}

	virtual void Update();

protected: // Protected member variables ======================================

	BaseEntity *m_parent;
};


//=============================================================================
// Inline implementation
//=============================================================================

inline BaseFacet::BaseFacet()
{
	m_parent = NULL;
}

inline BaseFacet::~BaseFacet()
{
	// Do Nothing
}

inline void BaseFacet::SetParent( BaseEntity *parent )
{
	m_parent = parent;
}

inline BaseEntity* BaseFacet::GetParent() const
{
	return m_parent;
}

inline void BaseFacet::Update()
{
	// BaseFacet does nothing in Update
}
