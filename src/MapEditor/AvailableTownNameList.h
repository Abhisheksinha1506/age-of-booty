#pragma once

///<summary>
///Basically a wrapper for a vector for name IDs which adds the following functionality:
/// - Ensures only 1 nameId exists in the vector at any given time.
/// - Ensures that nameIds stay in numerical order for easy iteration.
/// - Is able to return the string from the string table associated with any nameId
/// - Allows searching through the nameList using GetFirstName and GetNextName
///</summary>
class AvailableTownNameList
{
public:

	AvailableTownNameList();
	virtual ~AvailableTownNameList();

	void Add( int nameId ); //adds a nameId to the list
	bool Remove( int nameId ); //removes a nameId from the list
	void Clear( ); //clears the list
	void Repopulate( ); //Clear the list, then fills it with all possible town names.

	int GetIdByIndex( int index );

	int GetNumberOfAvailableNames();
	
	int UseRandomAvailableNameId( );

private:
	std::vector< int > m_nameList;
};