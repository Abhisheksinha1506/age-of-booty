#include "stdafx.h"
#include "Timing.h"

// Singleton
TimingClass Timing;

static DWORD next_base = 0;
static DWORD next_1_fps = 0;
static DWORD next_5_fps = 0;
static DWORD next_10_fps = 50; // offset to prevent stacking of callbacks
static DWORD next_20_fps = 25; // offset to prevent stacking of callbacks

// Todo: if (dt) is too large, reset intervals?
void TimingClass::Update()
{
	FrameCounter += 1;

	DWORD t = GetTickCount();
	if (next_base == 0)
	{
		next_base = t;
	}
	t -= next_base;
	if (true)
	{
		PerFrame.Send();
	}
	if (t >= next_1_fps)
	{
		OnePerSecond.Send();
		next_1_fps += 1000; // milliseconds
	}
	if (t >= next_5_fps)
	{
		FivePerSecond.Send();
		next_5_fps += 200; // milliseconds
	}
	if (t >= next_10_fps)
	{
		TenPerSecond.Send();
		next_10_fps += 100; // milliseconds
	}
	if (t >= next_20_fps)
	{
		TwentyPerSecond.Send();
		next_20_fps += 50; // milliseconds
	}
}