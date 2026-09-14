#pragma once

// Singleton
extern class DebugChannelClass DebugChannel;

//
// This code runs on the XBOX and talks to the DebugConsole tool on the PC host.
//

#if !defined(RETAIL_BUILD)

class DebugChannelClass
{
public:

	DebugChannelClass()
	{
		assert(this == &DebugChannel); // Enforce Single instance!
		m_initialized = false;
	}

public:

	void Startup();

	// call this function periodically (once per frame)
	bool HandleCommands();

	// send text to the output console
	void Printf(const char* fmt, ...);

protected:

	bool m_initialized;

};

//-----------------------------------------------------------------------------

typedef void (*RCMDHANDLER)(int argc, char *argv[]);

// Command definition structure
struct REMOTE_COMMAND
{
    CHAR*       strCommand;                    // Name of command
    RCMDHANDLER pfnHandler;                    // Handler function
    CHAR*       strHelp;                       // Description of command
};

struct RegisterConsoleCommand
{
	RegisterConsoleCommand(char* text, RCMDHANDLER func, char* desc);
};

#define CONSOLE(text, func, desc) RegisterConsoleCommand reg_##func (text, func, desc);

#else //RETAIL_BUILD

class DebugChannelClass
{
	public:
		DebugChannelClass() {};
		inline void Startup() {};
		inline bool HandleCommands(void ) { return true; };
		inline void Printf(const char* fmt, ...) {};
};

#define CONSOLE(text, func, desc)

#endif //RETAIL_BUILD
