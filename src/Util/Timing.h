#pragma once

#include "Events.h"

// Singleton
extern class TimingClass Timing;

// Todo: should we support Requests for callbacks at specific intervals?
class TimingClass
{
public:

	TimingClass()
	{
		assert(this == &Timing); // Enforce Single instance!

		FrameCounter = 0;
	}

	// call once per frame
	void Update();

public:

	unsigned FrameCounter;			// index incremented each frame

	EventSource PerFrame;			// sends an Event::Timer signal once per frame
	EventSource OnePerSecond;		// sends an Event::Timer signal every 1.00 seconds
	EventSource FivePerSecond;		// sends an Event::Timer signal every 0.20 seconds
	EventSource TenPerSecond;		// sends an Event::Timer signal every 0.10 seconds
	EventSource TwentyPerSecond;	// sends an Event::Timer signal every 0.05 seconds
};
