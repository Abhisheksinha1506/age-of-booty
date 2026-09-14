#include "stdafx.h"
#include "Achievements.h"
#include "Util\TaskManager.h"
#include "Util\LicenseManager.h"
//#include "Pirates.spa.h"

//-----------------------------------------------------------------------------

class AwardAchievementTask : public OverlappedTask
{
public:
	AwardAchievementTask(UserIndex userIndex, Achievement achievement)
	{
		static DWORD lookup[12] =
		{
			ACHIEVEMENT_ACHIEVEMENT_01,
			ACHIEVEMENT_ACHIEVEMENT_02,
			ACHIEVEMENT_ACHIEVEMENT_03,
			ACHIEVEMENT_ACHIEVEMENT_04,
			ACHIEVEMENT_ACHIEVEMENT_05,
			ACHIEVEMENT_ACHIEVEMENT_06,
			ACHIEVEMENT_ACHIEVEMENT_07,
			ACHIEVEMENT_ACHIEVEMENT_08,
			ACHIEVEMENT_ACHIEVEMENT_09,
			ACHIEVEMENT_ACHIEVEMENT_10,
			ACHIEVEMENT_ACHIEVEMENT_11,
			ACHIEVEMENT_ACHIEVEMENT_12
		};

		unsigned index = unsigned(achievement);
		if (index >= countof(lookup))
		{
			SetFailed();
			return;
		}

		// setup achievement data package
		m_achievement.dwUserIndex = userIndex;
		m_achievement.dwAchievementId = lookup[index];

		ZeroMemory( &m_overlapped, sizeof(XOVERLAPPED) );
		// hEvent not required since we're just polling.

		HRESULT status = XUserWriteAchievements( 1, &m_achievement, &m_overlapped );
		if (status != ERROR_SUCCESS)
		{
			if (status != ERROR_IO_PENDING)
			{
				SetFailed();
			}
		}
	}
	~AwardAchievementTask()
	{
		if (m_overlapped.hEvent != NULL)
		{
			CloseHandle( m_overlapped.hEvent );
			m_overlapped.hEvent = NULL;
		}
	}
	void TaskFailed()
	{
		DisplayAlertDialog( XUSER_INDEX_ANY, NULL, AlertDialogStyle::OK, IDS_ALERT_WRITE_ACHIEVEMENT );
	}
	void TaskFinish()
	{
		// nothing
	}
protected:
	XUSER_ACHIEVEMENT m_achievement;
};

//-----------------------------------------------------------------------------

void AwardAchievement(UserIndex userIndex, Achievement achievement)
{
	if (!userIndex.IsValid())
	{
		ERROR( "Told to award achievement to invalid user." );
		return;
	}

	unsigned index = (unsigned)achievement;
	if (index < Achievement::MAX)
	{
		if (LicenseManager.GameIsFullVersion())
		{
			BaseTask* task = new AwardAchievementTask( userIndex, achievement );
			TaskManager.AddTask(task);
		}
		else
		{
			// TODO: Notify player that they would have received an achievement if they bought the game?
			return;
		}

	}
	else
	{
		ERROR( "Bad achievement enum!" );
		return;
	}
}
