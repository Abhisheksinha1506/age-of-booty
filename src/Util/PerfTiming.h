#pragma once

#ifndef RETAIL_BUILD
#define PERF_TIMING( name ) PerfTiming __perf_timing_var__( name )
#else
#define PERF_TIMING( name )
#endif

class PerfTiming
{
public:

	PerfTiming( const char* name ); // name must be a quoted string (compile-time constant)
	~PerfTiming();

	const char* Name; // pointer to static string
	double Start;
	struct PerfNode* Parent;
	struct PerfNode* Node;
};

extern void ResetTimingData();
extern void SpewTimingData();