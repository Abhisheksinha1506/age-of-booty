#include "stdafx.h"
#include "DebugChannel.h"

// Singleton
DebugChannelClass DebugChannel;

#ifndef RETAIL_BUILD
//#include "Xbdm.h"
#include "Player\PlayerManager.h"
#include "Network\Router.h"
#include "Network\NetSession.h"
#include "World\MapManager.h"
#include "World\World.h"

extern bool IsPlayer(BaseEntity* entity);

//-----------------------------------------------------------------------------



// Command prefix for things sent across the dbg channel
static const CHAR GameCommandPrefix[] = "PIRATES";

// The critical section used to protect data that is shared between threads
static CRITICAL_SECTION g_CriticalSection;

//-----------------------------------------------------------------------------

#define MAXRCMDLENGTH 256 // Size of the remote cmd buffer

// Global buffer to receive remote commands from the debug console. Note that
// since this data is accessed by the app's main thread, and the debug monitor
// thread, we need to protect access with a critical section
static CHAR g_strRemoteBuf[MAXRCMDLENGTH];

// A buffer to hold binary data received from the debug console
static BYTE* g_pBinaryReceiveBuffer = NULL;

// Capacity of the receive buffer in bytes
static CONST DWORD g_dwReceiveBufferCapacity = 262144;

// A buffer to hold binary data being sent to the debug console
static BYTE* g_pBinarySendBuffer = NULL;

// Capacity of the send buffer in bytes
static CONST DWORD g_dwSendBufferCapacity = 70000;

// Size of the data in the receive buffer in bytes
static DWORD g_dwReceiveBufferDataSize = 0;

// Bool flag to indicate transfer in progress
static BOOL g_bBinaryTransferInProgress = FALSE;

//-----------------------------------------------------------------------------

// List of app-defined remote commands
std::vector< REMOTE_COMMAND > *RemoteCommandsPtr = NULL; // dynamic pointer to support pre-main constructors

#define RemoteCommands (*RemoteCommandsPtr)

RegisterConsoleCommand::RegisterConsoleCommand(char* text, RCMDHANDLER func, char* desc)
{
	REMOTE_COMMAND rc;
	rc.strCommand = text;
	rc.pfnHandler = func;
	rc.strHelp = desc;

	if (RemoteCommandsPtr == NULL)
	{
		RemoteCommandsPtr = new std::vector< REMOTE_COMMAND >();
	}

	RemoteCommands.push_back( rc );
}

//*****************************************************************************
//
// Temporary replacement for CRT string funcs, since it's not safe to call
// CRT functions from the debug monitor thread right now.
//
//*****************************************************************************

//-----------------------------------------------------------------------------
// Name: dbgstrlen
// Desc: Critical section safe strlen() function
//-----------------------------------------------------------------------------
static int dbgstrlen( const CHAR* str )
{
    const CHAR* strEnd = str;

    while( *strEnd )
        strEnd++;

    return strEnd - str;
}

//--------------------------------------------------------------------------------------
// Name: dbgtolower
// Desc: Returns lowercase of char
//--------------------------------------------------------------------------------------
inline CHAR dbgtolower( CHAR ch )
{
    if( ch >= 'A' && ch <= 'Z' )
        return ch - ( 'A' - 'a' );
    else
        return ch;
}

//--------------------------------------------------------------------------------------
// Name: dbgstrnicmp
// Desc: Critical section safe string compare.
//       Returns zero if the strings match.
//--------------------------------------------------------------------------------------
static INT dbgstrnicmp( const CHAR* str1, const CHAR* str2, int n )
{
    while( n > 0 )
    {
        if( dbgtolower( *str1 ) != dbgtolower( *str2 ) )
            return *str1 - *str2;
        --n;
        ++str1;
        ++str2;
    }

    return 0;
}

//--------------------------------------------------------------------------------------
// Name: dbgstrcpy
// Desc: Critical section safe string copy
//--------------------------------------------------------------------------------------
static VOID dbgstrcpy( CHAR* strDest, const CHAR* strSrc )
{
    while( ( *strDest++ = *strSrc++ ) != 0 );
}

//--------------------------------------------------------------------------------------
// Name: DebugChannelBinaryReceiveHandler
// Desc: Handles a binary receive operation from the debug channel.
//       This function will be called many times by the debug manager, since the binary 
//       transfer comes over in a series of small chunks (about 1KB - 8KB each).
//       When each chunk is received, the amount of data received is subtracted from the 
//       amount remaining, and when the amount remaining reaches 0, then the transfer is 
//       done.
//--------------------------------------------------------------------------------------
static HRESULT __stdcall DebugChannelBinaryReceiveHandler( PDM_CMDCONT pdmcc, CHAR* strResponse, DWORD dwResponseLen )
{
    // Get a BYTE pointer to the buffer start
    BYTE* pSrcBuffer = (BYTE*) pdmcc->Buffer;

    // Subtract the amount of data we read in
    pdmcc->BytesRemaining -= pdmcc->DataSize;

    // Increment the buffer pointer
    pSrcBuffer += pdmcc->DataSize;

    // Update the DM_CMDCONT structure's pointer
    pdmcc->Buffer = pSrcBuffer;

    // Increment our data size variable
    g_dwReceiveBufferDataSize += pdmcc->DataSize;

    // Check if this was the last transfer message
    if( 0 == pdmcc->BytesRemaining )
    {
        // Transfer is finished
        g_bBinaryTransferInProgress = FALSE;
        dbgstrcpy( strResponse, "Binary received." );
    }

    return XBDM_NOERR;
}

//--------------------------------------------------------------------------------------
// Name: DebugChannelBinarySendHandler
// Desc: Handles a binary send operation to the debug channel.
//       This function sends data to the debug console in blocks of 8192 bytes.  The
//       function is called once per block.  You may experiment with different block
//       sizes based on your memory and performance constraints.
//       The source of the data being sent is g_pBinarySendBuffer, and the function 
//       simply advances a pointer through the buffer as each block is sent.  You can 
//       also use a small fixed buffer big enough to hold just one block, and then each 
//       time copy a bit of data from somewhere in your game into the buffer.
//--------------------------------------------------------------------------------------
static HRESULT __stdcall DebugChannelBinarySendHandler( PDM_CMDCONT pdmcc, CHAR* strResponse, DWORD dwResponseLen )
{
    if( pdmcc->BytesRemaining <= 0 )
    {
        pdmcc->Buffer = NULL;
        pdmcc->DataSize = 0;
        g_bBinaryTransferInProgress = FALSE;
        dbgstrcpy( strResponse, "Binary sent." );
        return XBDM_ENDOFLIST;
    }

    // Determine how many bytes to send now
    CONST DWORD cBlockSize = 8192;
    DWORD cBytesToSend = min( pdmcc->BytesRemaining, cBlockSize );

    // Increment pointer to the start of the next block to send.
    pdmcc->DataSize = cBytesToSend;
    BYTE* pBuffer = g_pBinarySendBuffer + pdmcc->BufferSize - pdmcc->BytesRemaining;
    pdmcc->Buffer = pBuffer;
    // Update the remaining bytes to reflect this transfer.
    pdmcc->BytesRemaining -= cBytesToSend;

    return XBDM_NOERR;
}

//-----------------------------------------------------------------------------
// Desc: Command notification proc that is called by the Xbox debug monitor to
//       have us process a command.  What we'll actually attempt to do is tell
//       it to make calls to us on a separate thread, so that we can just block
//       until we're able to process a command.
//
// Note: Do NOT include newlines in the response string! To do so will confuse
//       the internal WinSock networking code used by the debug monitor API.
//
// Note: It is not possible to set breakpoints in this function with VisualC++.
//       This function is called in the context of a debug system thread that will
//       not stop on breakpoints.
// 
// Note: This function should do as little work as possible because there are
//       many XTL functions that cannot be safely called from this thread. The safest
//       thing to do is to copy the command to a global buffer - protected by a
//       critical section - and let the main thread process the command.
//       Even some of the CRT string handling functions cannot be safely called from
//       this function, which is why dbgstrcpy and dbgstrnicmp exist.
//--------------------------------------------------------------------------------------
static HRESULT __stdcall DebugCmdProcessor( const CHAR* strCommand,
                                                   CHAR* strResponse, DWORD dwResponseLen,
                                                   PDM_CMDCONT pdmcc )
{
    // Skip over the command prefix and the exclamation mark
    strCommand += strlen(GameCommandPrefix) + 1;

    // Handle console heart beat message.
    if( dbgstrnicmp( strCommand, "__ping__", 2+4+2 ) == 0 )
    {
        // If so, respond that we're connected
        lstrcpynA( strResponse, "Pong.", dwResponseLen );
        return XBDM_NOERR;
	}

#if 0 // don't show this for every console __ping__ message
    OutputDebugString("Command received.\n");
#endif

    // Check if this is the initial connect signal
    if( dbgstrnicmp( strCommand, "__connect__", 11 ) == 0 )
    {
        // If so, respond that we're connected
        lstrcpynA( strResponse, "Connected.", dwResponseLen );
        return XBDM_NOERR;
    }

    // Check if this is the binary receive command
    // Note: The binary receive command can be any string - you just have to agree on 
    // some distinct string between your dev kit app and your debug console app running 
    // on the PC.  Here, we use "__recvbinary__".
    if( dbgstrnicmp( strCommand, "__recvbinary__", 14 ) == 0 )
    {
        // The binary receive signal must be followed by a data size.
        // Read the data size and make sure we have enough buffer space here to hold
        // the data.
        DWORD dwDataSize = atoi( strCommand + 14 );
        if( dwDataSize > g_dwReceiveBufferCapacity )
            return XBDM_INVALIDARG;
        // Set data size to 0, since we're going to overwrite the contents of the buffer.
        g_dwReceiveBufferDataSize = 0;
        // Set in-progress flag
        g_bBinaryTransferInProgress = TRUE;

        // Respond using the PDM_CMDCONT command continuation struct.
        // This result tells the app running on the PC that it is OK to send binary data now.
        // Note that we are pointing the structure directly at our binary receive buffer.
        dbgstrcpy( strResponse, "Ready for binary." );
        pdmcc->HandlingFunction = DebugChannelBinaryReceiveHandler;
        pdmcc->DataSize = 0;
        pdmcc->Buffer = g_pBinaryReceiveBuffer;
        pdmcc->BufferSize = g_dwReceiveBufferCapacity;
        pdmcc->BytesRemaining = dwDataSize;
        pdmcc->CustomData = NULL;
        // XBDM_READYFORBIN allows the debug console on the PC to call DmSendBinary().
        return XBDM_READYFORBIN;
    }

    // Check if this is the binary send command
    // Note: As with the binary receive command, the binary send command can be any 
    // string, as long as your app and your debug console on the PC agree on the same 
    // string.  You'll probably have many commands that trigger binary send, like 
    // "send backbuffer" or "dump AI state", etc.
    if( dbgstrnicmp( strCommand, "__sendbinary__", 14 ) == 0 )
    {
        // Fill buffer with a letter of the alphabet (will be displayed on the debug console)
        static BYTE CharIndex = 0;
        memset( g_pBinarySendBuffer + sizeof( DWORD ), (BYTE)'A' + CharIndex, g_dwSendBufferCapacity );
        CharIndex = ( CharIndex + 1 ) % 26;

        // Set the first 4 bytes to the size of the buffer minus 4 bytes.
        *(DWORD*)g_pBinarySendBuffer = ( g_dwSendBufferCapacity - sizeof( DWORD ) );

        // Prepare the continuation structure to send the buffer we just created
        pdmcc->HandlingFunction = DebugChannelBinarySendHandler;
        pdmcc->Buffer = g_pBinarySendBuffer;
        pdmcc->BufferSize = g_dwSendBufferCapacity;
        pdmcc->BytesRemaining = g_dwSendBufferCapacity;
        pdmcc->CustomData = NULL;
        g_bBinaryTransferInProgress = TRUE;

        return XBDM_BINRESPONSE;
    }

    // Check to see if the cmd exists
    BOOL bKnownCommand = FALSE;

    for( DWORD i = 0; i < RemoteCommands.size(); ++i )
    {
		const REMOTE_COMMAND& cmd = RemoteCommands[i];
        if( dbgstrnicmp( cmd.strCommand, strCommand, dbgstrlen( cmd.strCommand ) ) == 0 )
        {
            // If we find the string, copy it into the command buffer
            // to be examined by the polling function
            bKnownCommand = TRUE;
            break;
        }
    }

    if( bKnownCommand )
    {
        // g_strRemoteBuf needs to be protected by the critical section
        EnterCriticalSection( &g_CriticalSection );
        if( g_strRemoteBuf[0] )
        {
            // This means the application has probably stopped polling for debug commands
            dbgstrcpy( strResponse, "Cannot execute - previous command still pending" );
        }
        else
        {
            dbgstrcpy( g_strRemoteBuf, strCommand );
        }
        LeaveCriticalSection( &g_CriticalSection );
    }
    else
    {
        dbgstrcpy( strResponse, "unknown command" );
    }

    return XBDM_NOERR;
}

//--------------------------------------------------------------------------------------
// Name: CmdToArgv
// Desc: Parses a string into argv and return # of args.
//--------------------------------------------------------------------------------------
static int CmdToArgv( char* str, char* argv[], int maxargs )
{
    int   argc   = 0;
    int   argcT  = 0;
    char* strNil = str + strlen(str);

    while( argcT < maxargs )
    {
        // Eat whitespace
        while( *str && (*str == ' ') )
            str++;

        if( !*str )
        {
            argv[argcT++] = (char*)strNil;
        }
        else
        {
            // Find the end of this arg
            char chEnd = (*str == '"' || *str == '\'') ? *str++ : ' ';
            char *strArgEnd = str;
            while(*strArgEnd && (*strArgEnd != chEnd))
                strArgEnd++;

            // Record this bad boy
            argv[argcT++] = str;
            argc = argcT;

            // Move szArg to the next argument (or not)
            str = *strArgEnd ? strArgEnd + 1 : strArgEnd;
            *strArgEnd = 0;
        }
    }

    return argc;
}

//--------------------------------------------------------------------------------------
// Name: DebugChannelHandleCommands
// Desc: Poll routine called periodically (typically every frame) by the Xbox
//       app to see if there is a command waiting to be executed, and if so,
//       execute it.
//--------------------------------------------------------------------------------------
bool DebugChannelClass::HandleCommands()
{
    CHAR* argv[10];
    int   argc;
    CHAR  strLocalBuf[MAXRCMDLENGTH]; // local copy of command

    if (!m_initialized)
	{
		Startup();
	}

    // If there's nothing waiting, return.
    if( !g_strRemoteBuf[0] )
        return false;

    // Grab a local copy of the command received in the remote buffer
    EnterCriticalSection( &g_CriticalSection );

    lstrcpyA( strLocalBuf, g_strRemoteBuf );
    g_strRemoteBuf[0] = 0;

    LeaveCriticalSection( &g_CriticalSection );

    // Now parse the newly received command
    argc = CmdToArgv( strLocalBuf, argv, 10 );

    // Find the entry in our command list
    for( DWORD i = 0; i < RemoteCommands.size(); ++i )
    {
		const REMOTE_COMMAND& cmd = RemoteCommands[i];
        if( !lstrcmpiA( cmd.strCommand, argv[0] ) )
        {
            cmd.pfnHandler( argc, argv );
            break;
        }
    }

    return true;
}

//-----------------------------------------------------------------------------

void DebugChannelClass::Startup()
{
#if defined(DEBUG_OUTPUT_ENABLED)
	if (!m_initialized)
	{
		HRESULT hr = DmRegisterCommandProcessor(GameCommandPrefix, DebugCmdProcessor);
		if (hr == XBDM_NOERR)
		{
			// We'll also need a critical section to protect access to g_strRemoteBuf
			InitializeCriticalSection( &g_CriticalSection );

			g_pBinaryReceiveBuffer = new BYTE[ g_dwReceiveBufferCapacity ];
			g_pBinarySendBuffer = new BYTE[ g_dwSendBufferCapacity ];

			Debug::Print("DebugChannel registered.\n");

			m_initialized = true;
		}
		else
		{
			ERROR("DebugChannel failed to startup.\n");
		}
	}
#endif //DEBUG_OUTPUT_ENABLED
}

//--------------------------------------------------------------------------------------
// Name: DebugChannel.Printf
// Desc: Asynchronous printf routine that sends the string to the remote debug
//       console. The prefix determines which client on the development machine
//       will receive the message. Clients who wish to receive messages must
//       register using DmRegisterNotificationProcessor.
//--------------------------------------------------------------------------------------
void DebugChannelClass::Printf( const CHAR* strFormat, ... )
{
#if defined(DEBUG_OUTPUT_ENABLED)
    // Copy command prefix into buffer
    CHAR strBuffer[MAXRCMDLENGTH];
    int length = sprintf_s( strBuffer, "%s!", GameCommandPrefix );

    // Format arguments
    va_list arglist;
    va_start( arglist, strFormat );
    vsprintf_s( strBuffer + length, ARRAYSIZE( strBuffer ) - length, strFormat, arglist );
    va_end( arglist );

    // Send it out the string
    DmSendNotificationString( strBuffer );
#endif //DEBUG_OUTPUT_ENABLED
}

//--------------------------------------------------------------------------------------
// Name: RCmdHelp
// Desc: Callback handler for remote "help" command. Iterates over the list of
//       commands and displays a help string for each one
//--------------------------------------------------------------------------------------
VOID RCmdHelp( int argc, char* argv[] )
{
	// Todo: sort commands?

	int textWidth = 1;
    for( DWORD i = 0; i < RemoteCommands.size(); ++i )
    {
		const REMOTE_COMMAND& cmd = RemoteCommands[i];
		int len = dbgstrlen(cmd.strCommand);
		textWidth = Math::Max( textWidth, len );
	}

	char buffer[64];
	textWidth = Math::Min<int>(textWidth+2, countof(buffer)-1);
	buffer[textWidth] = 0;

    for( DWORD i = 0; i < RemoteCommands.size(); ++i )
    {
		const REMOTE_COMMAND& cmd = RemoteCommands[i];
		dbgstrcpy(buffer, cmd.strCommand);
		int len = dbgstrlen(cmd.strCommand);
		for (int pad=len; pad<textWidth; pad++)
		{
			buffer[pad] = ' ';
		}
		DebugChannel.Printf( "%s%s\n", buffer,
                                        cmd.strHelp );
    }
}

CONSOLE("help", RCmdHelp, "List commands");

//--------------------------------------------------------------------------------------
// Name: RCmdSet
// Desc: Callback handler for  remote "set" command. This function sets or
//       displays values of variables exposed by the app to the debug console
//--------------------------------------------------------------------------------------
VOID RCmdSet( int argc, char* argv[] )
{
    // If we aren't passed any arguments, then just list all the variables and
    // what their current values are.
    if( argc == 1 )
    {
        DebugChannel.Printf("ERROR: Need to specify a variable name and value.\n");
		return;
	}

    // Else, set the variable to the amount specified    
    
    // If the user did a set "foo = 2" move arg3 to arg2
    if( argv[2][0] == '=' )
        argv[2] = argv[3];

	DebugChannel.Printf("TODO: process Config.txt variables?\n");
}

CONSOLE("set", RCmdSet, "var [=] <val> : set a variable");

//-----------------------------------------------------------------------------

VOID RCmdMap( int argc, char* argv[] )
{
	// does command include a map file?
	if (argc < 2)
	{
		MapId mid = World.Map.GetMapId();
		const MapInfo* minfo = MapManager.Find(mid);
		const char* name = (minfo != NULL) ? minfo->GetFilename() : "none";
		MapId id = (minfo != NULL) ? minfo->GetId() : MapId::Invalid;
		DebugChannel.Printf("MAP = %s (%s)\n", name, id.ToString());
		return;
	}

	if (!Network.IsServer()) // or network session?
	{
		DebugChannel.Printf("ERROR: you cannot load a new map during a network session.\n");
		return;
	}

	if (PlayerManager.NumPlayers() == 0)
	{
		DebugChannel.Printf("ERROR: you cannot load maps before a game is started.\n");
		return;
	}

	const char* mapName = argv[1];

	DebugChannel.Printf("Loading map = %s\n", mapName);

	// Delete all the previous assets
	EntityManager.DeleteNonPlayer();

	const MapInfo* info = MapManager.FindByName( mapName );
	if (info != NULL)
	{
		// Todo: request load api?
		Router.ChangeMap( info->GetId() );

		if (MapManager.IsLoaded( info->GetId() ))
		{
			DebugChannel.Printf("Map loaded.\n");
			// Todo: limit player to legal map position?
			// Todo: assign pirate base?
		}
		else
		{
			DebugChannel.Printf("ERROR: failed to load map?\n");
		}
	}
	else
	{
		DebugChannel.Printf("ERROR: map does not exists?\n");
	}
}

CONSOLE("map", RCmdMap, "<filename> : loads a new map");

//-----------------------------------------------------------------------------

VOID RCmdShowPackets( int argc, char* argv[] )
{
	if (argc > 1)
	{
		const char* parm = argv[1];
		if (stricmp(parm,"send")==0 || stricmp(parm,"sent")==0)
		{
			Global.ShowPacketsSent = !Global.ShowPacketsSent;
		}
		else if (stricmp(parm,"recv")==0 || stricmp(parm,"receive")==0)
		{
			Global.ShowPacketsReceived = !Global.ShowPacketsReceived;
		}
		else if (stricmp(parm,"on")==0 || stricmp(parm,"1")==0)
		{
			Global.ShowPacketsSent = true;
			Global.ShowPacketsReceived = true;
		}
		else if (stricmp(parm,"off")==0 || stricmp(parm,"0")==0)
		{
			Global.ShowPacketsSent = false;
			Global.ShowPacketsReceived = false;
		}
		else
		{
			DebugChannel.Printf("ERROR: unknown parameter = %s\n", parm);
			return;
		}
	}
	else
	{
		bool state = Global.ShowPacketsSent || Global.ShowPacketsReceived;
		Global.ShowPacketsSent = !state;
		Global.ShowPacketsReceived = !state;
	}
	const char* value1 = (Global.ShowPacketsSent) ? "ON" : "off";
	DebugChannel.Printf("ShowPacketsSent = %s\n", value1);
	const char* value2 = (Global.ShowPacketsReceived) ? "ON" : "off";
	DebugChannel.Printf("ShowPacketsReceived = %s\n", value2);
}

CONSOLE("ShowPackets", RCmdShowPackets, "<on|off|send|recv> : toggle display of packet sent/received text.");

//-----------------------------------------------------------------------------

VOID RCmdSpeed( int argc, char* argv[] )
{
	// Todo: disble for network sessions?

	PlayerList plist = PlayerManager.GetPlayerList();
	if (plist.size() < 1)
	{
		DebugChannel.Printf("ERROR: No active players.");
		return;
	}

	if (argc > 2) // ignore equals
	{
		if (argv[1][0] == '=')
		{
			argc = 2;
			argv[1] = argv[2];
		}
	}

	if (argc < 2)
	{
		float val = plist[0]->GetCombatFacet()->GetSpeed();
		DebugChannel.Printf("Player Ship Speed = %g\n", val);
		return;
	}

	float speed = Convert::ToFloat( argv[1] );
	if (speed < 0.1f || speed > 10)
	{
		DebugChannel.Printf("ERROR: invalid speed value?\n");
		return;
	}

	FOREACH(PlayerList, plist, it)
	{
		Player* player = *it;
		player->GetCombatFacet()->SetSpeed(speed);
	}
}

CONSOLE("speed", RCmdSpeed, "[num] : Set player ship speed (hexes per second)");

//-----------------------------------------------------------------------------

VOID SuperPlayer( int argc, char* argv[] )
{
	PlayerList plist = PlayerManager.GetPlayerList();
	if (plist.size() < 1)
	{
		DebugChannel.Printf("ERROR: No active players.");
		return;
	}

	FOREACH(PlayerList, plist, it)
	{
		Player* player = *it;
		CombatFacet* combat = player->GetCombatFacet();
		combat->SetCannons(4);
		combat->SetHealth(20);
		combat->SetMaxHealth(20);
		combat->SetSpeed(3);
	}
}

CONSOLE("super", SuperPlayer, "Make player ship super powerful.");

VOID SessionDebugDump( int argc, char* argv[] )
{
#ifdef _DEBUG
	__asm int 3;
#endif
/*
	XSESSION_LOCAL_DETAILS *details = Network.GetSession()->GetDetails();

	if( details == NULL )
	{
		DebugChannel.Printf( " Couldn't get session info\n" );
	}
	else
	{
		if( details->dwUserIndexHost == XUSER_INDEX_NONE )
		{
			DebugChannel.Printf( " Host User Index  : Remote" );
		}
		else
		{
			DebugChannel.Printf( " Host User Index  : %d", details->dwUserIndexHost );
		}
		
		DebugChannel.Printf( " Game Type        : %d", details->dwGameType );
		DebugChannel.Printf( " Game Mode        : %d", details->dwGameMode );
		DebugChannel.Printf( " Session Flags    : 0x%08x", details->dwFlags );
		DebugChannel.Printf( " Public slots     : %d/%d", details->dwAvailablePublicSlots, details->dwMaxPublicSlots );
		DebugChannel.Printf( " Private slots    : %d/%d", details->dwAvailablePrivateSlots, details->dwMaxPrivateSlots );
		DebugChannel.Printf( " Actual members   : %d", details->dwActualMemberCount );
		DebugChannel.Printf( " Returned members : %d", details->dwReturnedMemberCount );

		switch( details->eState )
		{
			case XSESSION_STATE_LOBBY:
				DebugChannel.Printf( " XSESSION_STATE_LOBBY - Session is newly created " );
				break;
			case XSESSION_STATE_REGISTRATION:
				DebugChannel.Printf( " XSESSION_STATE_REGISTRATION - Session is registering with arbitration " );
				break;
			case XSESSION_STATE_INGAME:
				DebugChannel.Printf( " XSESSION_STATE_INGAME - Start has been called " );
				break;
			case XSESSION_STATE_REPORTING:
				DebugChannel.Printf( " XSESSION_STATE_REPORTING - End has been called, uploading stats " );
				break;
			case XSESSION_STATE_DELETED:
				DebugChannel.Printf( " XSESSION_STATE_DELETED - Delete has been called, session is invalid " );
				break;
		}
		// %016I64x = output as hex with leading zeros spaced 16 characters
		DebugChannel.Printf( " Nonce           : 0x%016I64x", details->qwNonce );
		DebugChannel.Printf( " Session ID      : 0x%016I64x", details->sessionInfo.sessionID );
		DebugChannel.Printf( " Arbitration ID  : 0x%016I64x", details->xnkidArbitration );
		for( int i = 0; i < (int)details->dwReturnedMemberCount; i++ )
		{
			DebugChannel.Printf( " Member %d ", i );
			DebugChannel.Printf( "   User Index    : %d", details->pSessionMembers[i].dwUserIndex );
			DebugChannel.Printf( "   User Flags    : 0x%08x",  details->pSessionMembers[i].dwFlags );
			DebugChannel.Printf( "   User Flags    : 0x%016I64x",  details->pSessionMembers[i].xuidOnline );
		}
	}
*/
}

CONSOLE("session", SessionDebugDump, "Display current session info");

//-----------------------------------------------------------------------------

VOID RCmdFrigates( int argc, char* argv[] )
{
	// Todo: disble for network sessions?

	int count = (argc < 2) ? 1 : Convert::ToInt( argv[1] );

	if (count < 0 || count > 20)
	{
		DebugChannel.Printf("ERROR: invalid value?\n");
		return;
	}

	Game.Settings.SpawnFrigates += count;
}

CONSOLE("frigates", RCmdFrigates, "[num] : Spawn more frigates");

//-----------------------------------------------------------------------------

VOID RCmdCrates( int argc, char* argv[] )
{
	// Todo: disble for network sessions?

	int count = (argc < 2) ? 1 : Convert::ToInt( argv[1] );

	if (count < 0 || count > 20)
	{
		DebugChannel.Printf("ERROR: invalid value?\n");
		return;
	}

	Game.Settings.SpawnCrates += count;
}

CONSOLE("crates", RCmdCrates, "[num] : Spawn more crates");

//-----------------------------------------------------------------------------

VOID RCmdSpawn( int argc, char* argv[] )
{
	bool next = !Global.Spawning;
	if (argc > 1)
	{
		next = (Convert::ToInt( argv[1] ) != 0);
	}
	Global.Spawning = next;
	DebugChannel.Printf("Spawning = %s", Global.Spawning ? "ON" : "OFF");
}

CONSOLE("spawn", RCmdSpawn, "Toggle on/off spawning of crates, villages and frigates.");

//-----------------------------------------------------------------------------

#include "World\World.h"

VOID RCmdCard( int argc, char* argv[] )
{
	// Todo: disble for network sessions?

	PlayerList plist = PlayerManager.GetPlayerList();
	if (plist.size() < 1)
	{
		DebugChannel.Printf("ERROR: No active players.");
		return;
	}

	Player* player = plist[0];
	Point spot = player->GetCursorHexPosition();
	if (spot == player->GetShip()->GetHexPosition())
	{
		bool found = true;
		ForEachHexDirection(dir)
		{
			Point p = Hex::Add(spot, dir);
			if (World.IsSailable(p) && World.IsVacant(p))
			{
				spot = p;
				found = true;
			}
		}
		if (!found)
		{
			DebugChannel.Printf("ERROR: No open water.");
			return;
		}
	}
	Router.SpawnCrate(spot, ResourceType::Card, 1);
}

CONSOLE("card", RCmdCard, "Spawn a crate containing a magic card at cursor.");

//-----------------------------------------------------------------------------

VOID RCmdCrate( int argc, char* argv[] )
{
	// Todo: disble for network sessions?

	PlayerList plist = PlayerManager.GetPlayerList();
	if (plist.size() < 1)
	{
		DebugChannel.Printf("ERROR: No active players.");
		return;
	}

	Player* player = plist[0];
	Point spot = player->GetCursorHexPosition();
	if (spot == player->GetShip()->GetHexPosition())
	{
		bool found = true;
		ForEachHexDirection(dir)
		{
			Point p = Hex::Add(spot, dir);
			if (World.IsSailable(p) && World.IsVacant(p))
			{
				spot = p;
				found = true;
			}
		}
		if (!found)
		{
			DebugChannel.Printf("ERROR: No open water.");
			return;
		}
	}
	Router.SpawnCrate(spot);
}

CONSOLE("crate", RCmdCrate, "Spawn a crate under player's cursor.");

//-----------------------------------------------------------------------------

VOID RCmdPerfSpew( int argc, char* argv[] )
{
	Global.SpewFrame = true;
}

CONSOLE("perf_spew", RCmdPerfSpew, "Output performace data for current frame");

//-----------------------------------------------------------------------------

VOID RCmdPlayerStats( int argc, char* argv[] )
{
	PlayerId id = PlayerId::FromInt( (argc < 2) ? 0 : Convert::ToInt( argv[1] ) );
	Player *player = PlayerManager.FindPlayer( id );
	if( player != NULL )
	{
		player->Stats.DebugSpew();
	}
	else
	{
		DebugChannel.Printf( "ERROR: no player with the id (%d)", id.Id );
	}
}

CONSOLE("player_stats", RCmdPlayerStats, "[num] Show stats for player with given ID");

//-----------------------------------------------------------------------------

VOID RCmdViewAngle( int argc, char* argv[] )
{
	if (argc < 2)
	{
		DebugChannel.Printf( "MinAngle = %g", Config.MinViewAngle );
		DebugChannel.Printf( "MaxAngle = %g", Config.MaxViewAngle );
		return;
	}
	if (argc >= 2)
	{
		float minAngle = (float)atof(argv[1]);
		if (minAngle >= 0 && minAngle < 90.0f)
		{
			Config.MinViewAngle = minAngle;
		}
		else
		{
			DebugChannel.Printf( "MinAngle is invalid." );
		}
	}
	if (argc >= 3)
	{
		float maxAngle = (float)atof(argv[2]);
		if (maxAngle > Config.MinViewAngle && maxAngle < 90.0f)
		{
			Config.MaxViewAngle = maxAngle;
		}
		else
		{
			DebugChannel.Printf( "MaxAngle is invalid." );
		}
	}
}

CONSOLE("view_angle", RCmdViewAngle, "set min max angles in degrees");

//-----------------------------------------------------------------------------

extern void ShrinkMap();

VOID RCmdShrink( int argc, char* argv[] )
{
	ShrinkMap();
	DebugChannel.Printf( "Map shrunk." );
}

CONSOLE("shrink", RCmdShrink, "shift the map up/left to edge of land");

//-----------------------------------------------------------------------------

extern bool SaveOfficialMap( const char filename[MAX_DISPLAYNAME_LENGTH] );

VOID RCmdSaveOfficialMap( int argc, char* argv[] )
{
	bool bResult = false;
	if( argc > 1 )
	{
		bResult = SaveOfficialMap(argv[1]);
	}
	else
	{
		bResult = SaveOfficialMap(NULL);
	}

	if( !bResult )
	{
		DebugChannel.Printf( "Failed to save the map!" );
	}
	else
	{
		DebugChannel.Printf( "Map saved successfully!");
	}
}

CONSOLE("savemap", RCmdSaveOfficialMap, "when map editor mode is active saves the current map as an official map in the 'Maps' folder");

//-----------------------------------------------------------------------------

static int ToPercent(const char* arg)
{
	float pct = (float)atof(arg);
	const int Min = -100;
	const int Max = +100;
	if (pct < Min)
	{
		DebugChannel.Printf( "Value too low. (0..100)" );
		pct = Min;
	}
	if (pct > Max)
	{
		DebugChannel.Printf( "Value too big. (0..100)" );
		pct = Max;
	}
	return (int)pct;
}

VOID RCmdTitleSafe( int argc, char* argv[] )
{
	bool bResult = false;
	if( argc < 2 )
	{
		DebugChannel.Printf( "Must specify width height as percentages (0..100)" );
		DebugChannel.Printf( "TitleSafeWidth = %d", Config.TitleSafeWidthPercent );
		DebugChannel.Printf( "TitleSafeHeight = %d", Config.TitleSafeHeightPercent );
	}
	else
	{
		int px = ToPercent( argv[1] );
		int py = ToPercent( argv[2] );
		Config.TitleSafeWidthPercent = px;
		Config.TitleSafeHeightPercent = py;
	}
}

CONSOLE("TitleSafe", RCmdTitleSafe, "<width> <height> : set title-safe-area percentage values (0..100)");

//-----------------------------------------------------------------------------

#include "Audio.h"

VOID RCmdAudioDebug( int argc, char* argv[] )
{
	bool debugOn = Audio.Instance.GetDebug();
	if( debugOn )
	{
		Audio.Instance.DeactivateDebug();
		DebugChannel.Printf( "Turned audio debug spew off.\n");
	}
	else
	{
		Audio.Instance.ActivateDebug();
		DebugChannel.Printf( "Turned audio debug spew on.\n");
	}
}

CONSOLE("AudioDebug", RCmdAudioDebug, "no parameters: Toggles Audio Debug spew on and off.");
//-----------------------------------------------------------------------------

VOID RCmdToggleVibration( int argc, char* argv[] )
{
	bool debugOn = Audio.Instance.GetDebug();
	extern bool g_VibrationsDisabled;	// Defined in PlayerController.cpp
	g_VibrationsDisabled = !g_VibrationsDisabled;
	DebugChannel.Printf( "Controller vibrations turned %s\n", g_VibrationsDisabled ? "off" : "on" );
}

CONSOLE("ToggleVibration", RCmdToggleVibration, "no parameters: Toggles controller vibration on and off.");
//-----------------------------------------------------------------------------

#include "Modes\ViewMode.h"

VOID RCmdDebugViewer( int argc, char* argv[] )
{
	Global.ChangeGameMode( ViewMode::StaticClassId() );
}
CONSOLE("DebugViewer", RCmdDebugViewer, "Enters the Debug Viewer");
//-----------------------------------------------------------------------------

/* PCI removing this feature...

//-----------------------------------------------------------------------------
// MountDrive
//-----------------------------------------------------------------------------

class MountDrive
{
private:
	ContentPackage* m_package;
public:
	MountDrive()
	{
		m_package = NULL;
	}
	~MountDrive()
	{
		if (m_package != NULL)
		{
			m_package->Close();
		}
	}
	bool Open(DWORD userIndex, const XCONTENT_DATA& contentData)
	{
		ASSERT( m_package == NULL );
		HRESULT err = S_OK;
		ContentPackage* pkg = ContentPackage::GetPackage( contentData.DeviceID );
		if ( pkg != NULL )
		{
			// Todo: remove the MountDrive class!
			while (pkg->IsBusy())
			{
				Sleep(1);
				pkg->Update();
			}
			err = pkg->OpenAlways( userIndex, contentData );
			if (err == S_OK)
			{
				m_package = pkg;
			}
		}
		else
		{
			ERROR("No content package?");
			Close();
		}
		return (m_package != NULL);
	}
	void Close()
	{
		if (m_package != NULL)
		{
			m_package->Close();
			m_package = NULL;
		}
	}
};

//-----------------------------------------------------------------------------

//ToDo: This function is woefully inefficient, we basically go through all the steps for loading a file
//		but only take the "save info" from it.  We do all this again when we actually load the file.
static void GetFiles( HANDLE &hEnum, XCONTENT_DATA *contentData, int cbBuffer, const char* prefix, unsigned userIndex, std::vector<SaveItem>& result  )
{
	int prefixLength = (prefix != NULL) ? strlen(prefix) : 0;

	while (true)
	{
		DWORD count = 0;
		// Todo: worry about overlapped IO after the system is working?
		HRESULT ret = XEnumerate( hEnum, contentData, cbBuffer, &count, NULL );
		if( ret == ERROR_SUCCESS )
		{
			for (unsigned i=0; i<count; ++i)
			{
				// Clear the high bit of the first character in the filename
				// According to GameDS the high bit here is set so one can
				// differentiate user specific content from common content and
				// this is the recommended way to get the original filename.
				XCONTENT_DATA& data = contentData[i];
				(*data.szFileName) = (*data.szFileName) & 0x7f;
				const char* fname = data.szFileName;
				
				MountDrive drive;
				DWORD user = userIndex;
				if( IsMemoryCard( data.DeviceID ) )
				{
					user = XUSER_INDEX_NONE;
				}
				if (drive.Open(user, data))
				{
					WIN32_FIND_DATA wfd;
					HANDLE hFind;

					const char strFind[] = SAVE_ROOT ":\\*.*";
					hFind = FindFirstFile( strFind, &wfd );
					if( hFind != INVALID_HANDLE_VALUE )
					{
						do
						{
							if (prefix==NULL || strnicmp(wfd.cFileName,prefix,prefixLength) == 0)
							{
								char filePath[MAX_PATH];
								BuildInternalFilename( wfd.cFileName, filePath );
								HANDLE hFile = CreateFile(filePath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
								if (hFile != INVALID_HANDLE_VALUE)
								{
									SaveItem item;
									item.Content = data;
									BOOL ok = GetFileTime(hFile, NULL, NULL, &item.Time);
									assert(ok);
									CloseHandle(hFile);
									// add to result list
									item.Filename.Set( wfd.cFileName );
									result.push_back( item );
								}
								else
								{
									WARNING("failed to open file to get time\n");
								}
							}
						} while ( FindNextFile(hFind, &wfd) );

						FindClose( hFind );
					}
					else
					{
						HRESULT err = GetLastError();
						ASSERT( err == ERROR_FILE_NOT_FOUND );
					}

					drive.Close();
				}
			}
		}
		else if (ret == ERROR_NO_MORE_FILES)
		{
			break;
		}
		else
		{
			ERROR("XEnumerate failed.\n");
			break;
		}
	}
}

//-----------------------------------------------------------------------------

bool GetSaveGames(unsigned userIndex, const char* prefix, XCONTENTDEVICEID deviceId, std::vector<SaveItem>& result)
{
	result.clear();

	XCONTENT_DATA contentData[ 20 ];

	DWORD cbBuffer = 0;
	HANDLE hEnum = INVALID_HANDLE_VALUE;

	DWORD user = userIndex;
	if( IsMemoryCard( deviceId ) )
	{
		user = XUSER_INDEX_NONE;
	}

	//first enumerate the device for files owned by the user
	Debug::Print("Enumerating user owned files.\n");
	HRESULT ret = XContentCreateEnumerator( user, 
										deviceId,
										XCONTENTTYPE_SAVEDGAME,
										0,
										ARRAYSIZE( contentData ),
										&cbBuffer,
										&hEnum );
	
	if( ret == ERROR_SUCCESS )
	{
		assert( cbBuffer == sizeof( contentData ) );
		GetFiles( hEnum, contentData, cbBuffer, prefix, userIndex, result );		
	}
	else
	{
		ERROR("device enumerate failed?");
		return false;
	}
	return true;
}

//-----------------------------------------------------------------------------

#define SAVE_PATH  SAVE_ROOT ":\\" SAVE_NAME

#include "Modes\MapEditorMode.h"
VOID RCmdPackageSaveFiles( int argc, char* argv[] )
{
	if( Game.EditorMode )
	{
		BYTE userIndex = MapEditorMode::Instance->GetUserIndex();
		MapManager.Search( userIndex );
		if (!MapManager.HasSearched())
		{
			DebugChannel.Printf("Try again, MapManager is still searching.");
			return;
		}

		DebugChannel.Printf("Fetching all old style saves....");
		DebugChannel.Printf("If the game is not responding don't panic, this is normal.");
		DebugChannel.Printf("Please be patient, this operation can take a while.");

		std::vector<SaveItem> result;
		GetSaveGames( userIndex, NULL, XCONTENTDEVICE_ANY, result );
		DebugChannel.Printf( "Retrieved (%d) save games... converting.", result.size() );
		for( unsigned i=0; i<result.size(); i++ )
		{
			SaveItem &item = result[i];
			MountDrive drive;
			DWORD user = userIndex;
			BinaryWriter binWrite;

			if( IsMemoryCard( item.Content.DeviceID ) )
			{
				user = XUSER_INDEX_NONE;
			}

			if (drive.Open(user, item.Content))
			{
				char subName[MAX_PATH] = SAVE_PATH;
				HANDLE hFile = CreateFile(subName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
				if (hFile != INVALID_HANDLE_VALUE)
				{
					DWORD fsize = GetFileSize(hFile, NULL);

					DWORD bytes = 0;
					void* buffer = malloc(fsize);
					if (buffer != NULL)
					{
						BOOL rd = ReadFile(hFile, buffer, fsize, &bytes, NULL);
						if ((rd==TRUE) && (fsize==bytes))
						{
							binWrite.Clear();
							binWrite.Add(buffer, fsize);
						}
						else
						{
							WARNING("failed to read file\n");
							::free( buffer );
						}
					}
					else
					{
						WARNING("not enough memory?\n");
						::free( buffer );
					}

					CloseHandle(hFile);
				}
				else
				{
					WARNING("failed to open file to get time\n");
				}

				drive.Close();

				SaveManager.Save( userIndex, item.Content.szFileName, StringTable::Lookup( IDS_CONTENT_PACKAGE_DISPLAY_NAME ), binWrite );
				DebugChannel.Printf("Saving (%s) to content package...", item.Content.szFileName );
				while( SaveManager.IsBusy() )
				{
					SaveManager.OnUpdate();
				}

			}
			else
			{
				WARNING("failed to mount drive\n");
			}
			
		}
		DebugChannel.Printf("Done.");
	}
	else
	{
		DebugChannel.Printf( "Please use this command in Map Editor mode.\n");
	}
}
CONSOLE("ConvertMaps", RCmdPackageSaveFiles, "Searches all devices, finds all maps saved with the old format, and saves them into the default package." );

*/

//--------------------------------------------------------------------------------------
//--------------------------------------------------------------------------------------
/*
VOID RCmdResetLeaderboards( int argc, char* argv[] )
{
	bool confirmed = false;
	if (argc == 2)
	{
		confirmed = (stricmp(argv[1],"xyzzy") == 0);
	}
	if (!confirmed)
	{
		DebugChannel.Printf( "Warning: reset cannot be undone.\n" );
		DebugChannel.Printf( "Use parameter XYZZY to authorize this command.\n" );
	}
	else
	{
		DWORD views[] = { STATS_VIEW_RANKED_MATCH, STATS_VIEW_PLAYER_MATCH, STATS_VIEW_PLAYER_MATCH_MONTHLY, STATS_VIEW_STATS };
		for (int i=0; i<countof(views); ++i)
		{
			DWORD id = views[i];
			HRESULT hr = XUserResetStatsViewAllUsers(id, NULL);
			if (hr == S_OK)
			{
				DebugChannel.Printf( "Leaderboard VIEW[%d] reset\n", id );
			}
			else
			{
				DebugChannel.Printf( "Reset %d failed.\n", id );
			}
		}
	}
}

CONSOLE("ResetLeaderboards", RCmdResetLeaderboards, "WARNING: reset all leaderboards!");
*/
#endif //RETAIL_BUILD