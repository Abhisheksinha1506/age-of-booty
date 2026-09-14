#pragma once

//-----------------------------------------------------------------------------

struct MigrateStatusEnum
{
	enum Enum
	{
		NotStarted,
		LeaveOldSession,
		InitialWait,
		JoinGame,
		Joining,
		WaitToJoinAdditional,
		JoinAdditional,
		Done,
	};
};
typedef MigrateStatusEnum::Enum MigrateStatus;

//-----------------------------------------------------------------------------

class MigrateClass
{
public:
	MigrateClass();
	~MigrateClass();

	// Starts trying to migrate to new session
	void Start( const XSESSION_INFO &info );
	// Cancels and/or cleans up anything created by trying to migrate
	void Stop();

private:
	void __fastcall Update();

private:
	XSESSION_INFO m_sessionInfo;
	MigrateStatus m_status;

	int m_joinAttempts;
	float m_timeMigrationStarted;

	class Session *m_newSession;
	std::vector<BYTE> m_additionalUsersToJoin;
};

extern MigrateClass Migrate;
