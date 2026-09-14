#pragma once

struct TickTimer
{
#if !defined(RETAIL_BUILD) && defined(DEBUG_TIMER)
	DWORD t0,t1;
	TickTimer()
	{
		t0 = 0;
	}
	void Start()
	{
		t0 = GetTickCount();
	}
	void Stop(const char* name)
	{
		assert(t0 != 0);
		t1 = GetTickCount();
		DWORD dt = t1-t0;
		Debug::Print(">> %s = %d ms\n", name, t1-t0);
	}
#else
	void Start() {}
	void Stop(const char* name) {}
#endif
};
