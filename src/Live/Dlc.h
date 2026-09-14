#pragma once

//-----------------------------------------------------------------------------
typedef std::map<BYTE*,int> DlcMaps;	// key=buffer value=buffer size
//-----------------------------------------------------------------------------

class DlcManagerClass
{
public:
	DlcManagerClass();
	~DlcManagerClass();

private:
	void Update();
	void ProcessFile( const char* data, int dataSize );

private:
	BYTE *m_downloadBuffer;
	int m_dlcIndex;
	float m_timeStarted;
	__int64 m_lastDlcTime;	// time stamp of most recently downloaded dlc map (pulled out of user settings)

	DlcMaps m_dlcMaps;
};

extern DlcManagerClass DlcManager;
