#include "stdafx.h"
#include "MapName.h"

#include "SaveManager.h"

void UserName::BuildNextFilename(unsigned int userIndex, char result[XCONTENT_MAX_FILENAME_LENGTH])
{
	result[0] = 0; // empty = invalid file

	if (MapManager.HasSearched() == false)
	{
		ERROR("Must search for existing maps to determine next file index.");
		return;
	}

	MapInfoList list;
	MapManager.GetUserMaps( list );

	bool bSuccess = false;

	//go through each number allowed as a filename index
	int maxNumber = StartingPosition + list.size() + 1; // plus 1 to ensure a numeric hole
	for( int findNumber=StartingPosition ; findNumber < maxNumber; findNumber++ )
	{
		//if you did not find a hole
		bool bHoleFound = true;

		//each pass check each file
		for( unsigned int i=0; i<list.size(); i++)
		{
			const char* fname = list[i]->GetFilename();
			int index = Index( fname );
			if( index == findNumber )
			{
				bHoleFound = false;
				break;
			}
		}

		if( bHoleFound )
		{
			Build( result, findNumber );
			break;
		}

		//not found, look for the next number
	}
}