#pragma once

#include "FileLoader.h" // Mutex

#define ESRB_MOV_FILE				"Movies\\esrb_warning.wmv"
#define CAPCOM_LOGO_FILE			"Movies\\capcom_logo.wmv"
#define CA_LOGO_FILE				"Movies\\ca_logo.wmv"
#define MOCKSCIENCE_LOGO_FILE		"Movies\\mock_science_logo.wmv"
#define GAMESPY_LOGO_FILE			"Movies\\gamespy_logo.wmv"

#define RESOURCES_XPR_FILE			"Resources.xpr"
#define XGS_FILE					"Audio\\Pirates.xgs"
#define XSB_FILE					"Audio\\SoundBank.xsb"
#define XWB_FILE					"Audio\\WaveBank.xwb"
#define MATCHMAKING_CONFIG_FILE		"MatchmakingConfig.txt"
#define ADVENTURE_TXT_FILE			"Adventure.txt"
#define AI_TXT_FILE					"AI.txt"
#define TEAM_TXT_FILE				"Team.txt"
#define TILESET_TXT_FILE			"Tileset.txt"
#define XUI_XZP_FILE				"UI\\Xui.xzp"
#define PIRATES_EFX_FILE			"Pirates.efx"
#define CONFIG_TXT_FILE				"Config.txt"

//-----------------------------------------------------------------------------

class FilePreloaderClass
{
public:
	FilePreloaderClass();
	~FilePreloaderClass();

	void Start( BaseFunctor callback );
	bool IsBusy();
	bool GetFileInfo( const char *filename, void **data, DWORD *size );
	bool GetFileInfo( const char *filename, char **data, DWORD *size );

	// Frees the in memory copy of the file.  Should be used only when the
	// file is no longer needed and nothing is pointing at the internal data
	void Dispose( const char *filename );

	// Protect access to internal list of loaded files
	void Lock()
	{
		m_mutex.Lock();
	}
	void UnLock()
	{
		m_mutex.Unlock();
	}

private:

	Mutex m_mutex;

	BaseFunctor GetUpdateFunctor();
	void __fastcall Update();

	BaseFunctor m_callback;
	HANDLE m_loadingThread;
	DWORD m_loadingThreadId;
	bool m_loadingFinished;
};

extern FilePreloaderClass FilePreloader;

//-----------------------------------------------------------------------------

class PreloadedFile
{
public:
	PreloadedFile();
	PreloadedFile( const char* filename );
	bool Open( const char* filename );
	void Close();

	bool IsLoaded();
	char* fgets( char* str, int num );

private:
	DWORD m_index;
	char* m_buffer;
	DWORD m_size;
};
