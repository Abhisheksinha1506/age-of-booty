#pragma once

// Per-user storage files have a size limit of 64k
const int MAX_USER_STORAGE_FILE_SIZE = 64 * 1024;
#define MAX_NUM_PER_TITLE_FILES ((int)50)


struct StorageClass
{
	static HRESULT WriteToUserStorage( DWORD user, DWORD slot, DWORD bufferSize, const BYTE *buffer );
	static HRESULT ReadFromUserStorage( DWORD user, DWORD slot, DWORD bufferSize, BYTE *buffer );
	static HRESULT ReadFromTitleStorage( DWORD user, const WCHAR* filename, DWORD bufferSize, BYTE *buffer );

	// Triggers reading of Title Storage file info from Live
	static HRESULT LoadFileSizesFromTitleStorage( DWORD user );
	// Returns true if LoadFileSizesFromTitleStorage has been called and completed successfully
	static bool AreTitleStorageFileSizesLoaded();

	// Gets size of a file from Title Storage.
	// Must be called after LoadFileSizesFromTitleStorage completed
	// If file info was found, (*result) is set and returns S_OK
	// otherwise returns S_FALSE and (*result) is unchanged
	static HRESULT GetTitleStorageFileInfo( DWORD user, const WCHAR* filename, XSTORAGE_FILE_INFO *result );

	static float GetProgress();
	static XSTORAGE_DOWNLOAD_TO_MEMORY_RESULTS GetReadResults();
};

extern StorageClass Storage;
