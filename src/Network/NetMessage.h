#pragma once

namespace NetMessage
{
	enum Enum
	{
		Invalid,
		GameOver,           // server can terminate the game
		EnterPlayMode,		// send from server to clients to tell them to enter Play Mode from the lobby
		PlayModeEntered,	// sent from clients to server after entering Play Mode because of Game Start signal
		BeginGameplay,		// sent from server to clients once everyone is in play mode (finally starts the match)
		GameSettings,		// sent to clients in lobby as host makes changes
		InitPlayer,
		//InitBuilding,
		RelocatePlayer,
		JoinGame,           // acknowledge JoinRequest message
		JoinDeny,           // deny JoinGame request
		JoinRequest,        // client requests enter game
		LeaveGame,          // client can leave the game
		RequestLeaveGame,   // client would like to leave the game
		ReturnToLobby,		// server tells client to get out of the game and return to the lobby
		Disconnect,
		PickupCargo,        // server tells client to display loot pickup fx
		CargoStolen,		// server tells client to display cargo stolen fx
		VisualFx,			// Trigger visual effects such as resource producing good and pirate base erupting
		RepairFx,			// start/stop visual effects on ships being repaired
		RemoveEntity,
		RequestShopPurchase,
		ShoppingResponse,   // Response from the server saying that it's okay to do more shopping
		SetHealth,
		SetMap,				// server can change map in lobby
		SetWaypoint,
		SetMovement,
		SoundCue,
		SpawnCrate,
		SpawnEntity,
		SpawnVillage,
		UnresolvedAttack,
		UpdateCombatFacet,  // update allegiance, health, cannons
		UpdateEntity,
		UpdatePlayer,
		UpdateCargo,
		UpdateWorkers,
		UpdateCapture,		// percentage for town take-over
		SetBuildingUpgradeLevel,
		UpdateStats,
		RequestUseCard,     // request packet sent from user to server
		UseCard,
		//HudEvent,
		TeamChange,			// lobby command for players
		MuteListChange,
		VoiceDeviceChange,
		PlayerBooted,
		SetTeam,			// game startup command for PirateBase control
		Heartbeat,
		HeartbeatAck,
		JoinNewSession,
		SetInvisible,		// GhostShip magic card
		Teleport,			// Whirlpool magic card
		Damage,
		RequestMap,
		SendMap,
		RequestSessionModify,	// Client asking server for session info
		SessionModify,		// Server responding to client's request
		StartArbitration,	// Server tells the clients to register with arbitration server
		ArbitrationRegisterResult,	// Client telling host if they successfully registered with arbitration server
		MigrateSession,		// Server telling clients to abandon old session and connect to another
		DesignateSuccessor,	// Server appointing a successor in case of migration
		QosRequest,	// Server asking client to ping someone else
		QosResults,	// Client responding to server with results from requested ping
		ResourceProduction, // Server telling clients resource production has completed.
		AwardAchievement, //Server telling client to award an achievement
		AllPlayer, // Server sends all player info to clients (multiple times per second)
		HudMessage, // Server tells clients to display hud messages
		SetFullLobbyMember,	// Promoted/demotes a player to/from full lobby member status
		NoOp,	// Simple message with no data that can be sent or received at any time.  Used to test if sockets are valid
		GSVoice,

		Chat,

		CDKeyChallenge,
		CDKeyResponse,
		CDKeyReauthChallenge,
		CDKeyReauthResponse,

		MAX
	};

	typedef Enum Id;
};
