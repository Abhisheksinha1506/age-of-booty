#pragma once

#include "Network\Packets.h"

//-----------------------------------------------------------------------------

struct InviteStatusEnum
{
	enum Enum
	{
		NotStarted,
		Started,				// Invite received
		GetConfirmation,		// Ask user if they want to perform destructive action
		WaitingForConfirmation,	// Waiting for user to select yes or no
		ConfirmationReceived,	// Okay to go ahead, try and enter title mode
		WaitingForTitleMode,	// Wait for game to enter title mode
		WaitingForLobbyMode,	// Wait to get into lobby
		Join,
		Joining,
		Done,
	};
};
typedef InviteStatusEnum::Enum InviteStatus;

//-----------------------------------------------------------------------------

class InviteClass
{
public:
	InviteClass();
	~InviteClass();

	// Starts the process of accepting a game invite
	void Accept( const XINVITE_INFO &info );
	// Cancels and/or cleans up anything created by Accepting an invite
	void Stop();
	// Returns true if we're in the middle of trying to accept an invite
	bool IsStarted();
	void SetJoinDenyReason(JoinDenyReason reason);

private:
	void __fastcall Update();

private:
	InviteStatus m_status;
	XINVITE_INFO m_inviteInfo;
	DWORD m_invitee;
	float m_timeTryJoinStarted;
	JoinDenyReason m_joinDenyReason;
	MESSAGEBOX_RESULT m_confirmationResult;
	XOVERLAPPED m_confirmationOverlapped;
};

extern InviteClass Invite;
