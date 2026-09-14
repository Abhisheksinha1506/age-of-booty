#include "stdafx.h"
#include "AvailableTownNameList.h"

#include "UI\StringTable.h"

AvailableTownNameList::AvailableTownNameList()
{
	Clear();
}

AvailableTownNameList::~AvailableTownNameList()
{
	Clear();
}

void AvailableTownNameList::Add( int nameId )
{
	if( nameId < 0 )
		return;

	// Maintain a sorted list of id values (low to high)
	bool placed = false;
	for( std::vector<int>::iterator it = m_nameList.begin(); it != m_nameList.end(); it++ )
	{
		if( (*it) > nameId )
		{
			m_nameList.insert(it, nameId);	// insert lower value before existing spot
			placed = true;
			return;
		}
		else if( (*it) == nameId )
		{
			WARNING("Adding a name that is already in the list?\n");
			placed = true; // already placed?
			return;
		}
	}
	if( !placed )
		m_nameList.push_back(nameId); // add to end of list
}

// return (true) if Id was in list and has been removed
bool AvailableTownNameList::Remove( int nameId )
{
	for( std::vector<int>::iterator it = m_nameList.begin(); it != m_nameList.end(); it++ )
	{
		if( (*it) == nameId )
		{
			m_nameList.erase( it );
			return true;
		}
	}
	return false;
}

void AvailableTownNameList::Clear( )
{
	m_nameList.clear();	
}

extern unsigned GetNumTownNames();

void AvailableTownNameList::Repopulate( )
{
	Clear();
	for (unsigned i=0; i<GetNumTownNames(); ++i)
	{
		m_nameList.push_back( i );
	}
}

int AvailableTownNameList::GetIdByIndex( int index )
{
	if( index < (int)m_nameList.size() )
		return m_nameList[index];

	return -1;
}

int AvailableTownNameList::UseRandomAvailableNameId( )
{
	if( m_nameList.size() > 0 )
	{
		int pick = Global.Random.Next( m_nameList.size() );
		int result = m_nameList[pick];
		Remove(result);
		return result;
	}
	
	return -1;
}

int AvailableTownNameList::GetNumberOfAvailableNames()
{
	return m_nameList.size();
}
