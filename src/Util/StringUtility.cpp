/*
StringUtility.cpp
Copyright (c) Certain Affinity, Inc. 2008. All rights reserved.
Wednesday January 23, 2008 10:45am Stefan S.

*/

/* ---------- headers */

#include "stdafx.h"
#include "Util\String.h"
#include "UI\StringTable.h"
#include "Util\Parse.h"

/* ---------- public code */

WCHAR *InterfaceStringBuildFromBuffer(
	WCHAR *dest,
	long destSize,
	const WCHAR *source)
{
	assert(dest!=NULL);
	assert(destSize>0);
	assert(source!=NULL);
	
	wcsncpy_s(dest, destSize, source, _TRUNCATE);
	ParseInterfaceText(dest, destSize);
	
	return dest;
}

WCHAR *InterfaceStringBuildFromId(
	WCHAR *dest,
	long destSize,
	DWORD stringId)
{
	const WCHAR *formatString= StringTable::Lookup(stringId);
	
	if (formatString!=NULL)
	{
		wcsncpy_s(dest, destSize, formatString, _TRUNCATE);
		ParseInterfaceText(dest, destSize);
	}
	else
	{
		WARNING("###warning: missing expected interface string #%ld", stringId);
		dest[0]= L'\0';
	}
	
	return dest;
}

// buffer == string to search & modify
// bufferSize == maximum # of characters (not bytes) in buffer, including terminating null character
// searchString == the string to search for
// replaceString == the string that should replace all instances of searchString
// returns: the # of occurrences replaced
long StringSearchAndReplace(
	WCHAR *buffer,
	long bufferSize,
	const WCHAR *searchString,
	const WCHAR *replaceString)
{
	assert(buffer!=NULL);
	assert(bufferSize>0);
	assert(searchString!=NULL);
	assert(replaceString!=NULL);
	
	long replaceCount= 0;
	const long searchLength= lstrlenW(searchString);
	const long replaceLength= lstrlenW(replaceString);
	const long originalBufferLength= lstrlenW(buffer)+1; // include terminator
	
	if (replaceLength <= searchLength)
	{
		WCHAR *searchBuffer= buffer, *location;
		long searchBufferLength= originalBufferLength;
		
		while ((location= wcsstr(searchBuffer, searchString)) != NULL)
		{
			// replace searchString w/ replaceString
			if (replaceLength>0)
			{
				memcpy(location, replaceString, replaceLength*sizeof(searchBuffer[0]));
			}
			if (searchLength!=replaceLength)
			{
				// move everything past the old search string backward
				long moveSizeBytes= (searchBufferLength-(long)(location-searchBuffer)-searchLength)*sizeof(searchBuffer[0]);
				
				if (moveSizeBytes>0)
				{
					memmove(location+replaceLength, location+searchLength, moveSizeBytes);
				}
			}
			searchBuffer= location+replaceLength;
			replaceCount++;
			searchBufferLength= originalBufferLength-(long)(searchBuffer-buffer)-replaceCount*(searchLength-replaceLength);
		}
	}
	else // replaceLength > searchLength
	{
		WCHAR *searchBuffer= buffer, *location;
		const long difference= replaceLength-searchLength;
		long availableCharacters= bufferSize-originalBufferLength;
		
		while (((replaceLength-searchLength)<availableCharacters) &&
			((location= wcsstr(searchBuffer, searchString)) != NULL))
		{
			// move everything past the old search string forward
			long moveSizeBytes= (searchLength-difference)*sizeof(searchBuffer[0]);
			
			if (moveSizeBytes>0)
			{
				memmove(location+replaceLength, location+searchLength, moveSizeBytes);
			}
			// replace @ location
			memcpy(location, replaceString, replaceLength*sizeof(searchBuffer[0]));
			searchBuffer= location+replaceLength;
			availableCharacters-= difference;
			replaceCount++;
		}
		
		// if we went past the original null-terminator...
		if ((buffer+originalBufferLength)<=searchBuffer)
		{
			// terminate this string
			if ((long)(searchBuffer-buffer)<bufferSize)
			{
				searchBuffer[0]= L'\0';
			}
			else
			{
				buffer[bufferSize-1]= L'\0';
			}
		}
	}
	
	return replaceCount;
}

// secure formatted string printing
long wsnzprintf(
	WCHAR *buffer,
	size_t count,
	const WCHAR *format,
	...)
{
	assert(buffer!=NULL);
	assert(count>0);
	assert(format!=NULL);
	
	va_list argList;
	va_start(argList, format);
	long result= _vsnwprintf(buffer, count, format, argList);
	buffer[count-1]= L'\0';
	va_end(argList);

	return result;
}

// Simple, unsecure wide version of strcmp
int wstrcmp( const WCHAR* str1, const WCHAR* str2 )
{
	while( (*str1) && ((*str1) == (*str2)) )
	{
		str1++;
		str2++;
	}
	return ((*str1) - (*str2));
}
