#pragma once

#include <Core/PlatformDefinitions.h>

class Timer
{
public:
	Timer() = default;

	static void init();

	/* 
		Get time in seconds since application start
	*/
	static double getTime();

protected:
	static inline double qpcStartTime = 0.0f;
	static inline LARGE_INTEGER frequency;	// # Ticks per seconds
	static inline LARGE_INTEGER qpcStart;	// 
};