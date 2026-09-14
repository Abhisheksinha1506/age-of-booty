#pragma once

//ToDo: Inheritance?

#define MAX_DISPLAYNAME_LENGTH (24+1) //the maximum size of the display name for a file

//-----------------------------------------------------------------------------
// Maintain list of recently played maps (recycle slots)
#define MAX_SHARE_MAPS 20

#define SharePrefix "Share" // "share#.map"

struct ShareName
{
	static const int IndexPosition = 5; // strlen(SharePrefix)
	static const int StartingPosition = 1; //strlen(StartingPosition)

	static void Build(char result[MAX_PATH], int shareIndex)
	{
		assert(shareIndex >= StartingPosition && shareIndex <= MAX_SHARE_MAPS);
		sprintf(result, SharePrefix "%d.map", shareIndex);
	}
	static int Index(const char* name)
	{
		int index = atoi(name+IndexPosition);
		if (index >= StartingPosition && index <= MAX_SHARE_MAPS)
		{
			return index;
		}
		return -1; // invalid
	}
	static bool IsValid(const char* name)
	{
		if (strnicmp(name,SharePrefix,IndexPosition) == 0)
		{
			int index = Index(name);
			if (index != -1)
			{
				return true;
			}
		}
		return false;
	}
};

//-----------------------------------------------------------------------------

#define UserPrefix "User" //"User#.map"

struct UserName
{
	static const int IndexPosition = 4; // strlen( UserPrefix )
	static const int StartingPosition = 1; //starts naming user files at this number.

	static void BuildNextFilename(unsigned int userIndex, char result[XCONTENT_MAX_FILENAME_LENGTH]);

	// no limit to the number of user maps (positive integer)
	static void Build(char result[XCONTENT_MAX_FILENAME_LENGTH], int index)
	{
		assert(index >= StartingPosition);
		sprintf(result, UserPrefix "%d.map", index);
	}

	static int Index(const char* name)
	{
		int index = atoi(name+IndexPosition);
		if (index >= StartingPosition)
		{
			return index;
		}
		return -1; // invalid
	}

	static bool IsValid(const char* name)
	{
		if (strnicmp(name,UserPrefix,IndexPosition) == 0)
		{
			int index = Index(name);
			if (index != -1)
			{
				return true;
			}
		}
		return false;
	}

};

//-----------------------------------------------------------------------------

#define DownloadPrefix "DLC" //"DLC#.map"

struct DownloadName
{
	static const int IndexPosition = 3; // strlen( DownloadPrefix )
	static const int StartingPosition = 1; //starts naming user files at this number.

	static void BuildNextFilename(unsigned int userIndex, char result[XCONTENT_MAX_FILENAME_LENGTH]);

	static void Build(char result[XCONTENT_MAX_FILENAME_LENGTH], int index)
	{
		assert(index >= StartingPosition);
		sprintf(result, DownloadPrefix "%d.map", index);
	}

	static int Index(const char* name)
	{
		int index = atoi(name+IndexPosition);
		if (index >= StartingPosition)
		{
			return index;
		}
		return -1; // invalid
	}

	static bool IsValid(const char* name)
	{
		if (strnicmp(name,DownloadPrefix,IndexPosition) == 0)
		{
			int index = Index(name);
			if (index != -1)
			{
				return true;
			}
		}
		return false;
	}
};
