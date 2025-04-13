#pragma once

#include <Core/PlatformDefinitions.h>

class Timer
{
public:
	Timer() = default;

	static void init();

	/* 
		Get time since Timer was initialized in seconds
	*/
	static double getTime();

	/*
		Get time since Timer was initialized in milliseconds
	*/
	static double getTimeMs();

protected:
	static inline LARGE_INTEGER qpcFrequency;
	static inline LARGE_INTEGER qpcTimestampStart;
};