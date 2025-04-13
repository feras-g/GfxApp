#include "Timer.h"

void Timer::init()
{
	/*
		Retrieves the frequency of the performance counter. 
		The frequency of the performance counter is fixed at system boot and is consistent across all processors. 
		Therefore, the frequency need only be queried upon application initialization, and the result can be cached.
	*/
	QueryPerformanceFrequency(&qpcFrequency);
	QueryPerformanceCounter(&qpcTimestampStart);
}

double Timer::getTime()
{
	LARGE_INTEGER qpcTimestampEnd;
	QueryPerformanceCounter(&qpcTimestampEnd);
	return (double)(qpcTimestampEnd.QuadPart - qpcTimestampStart.QuadPart) / qpcFrequency.QuadPart;
}

double Timer::getTimeMs()
{
	return getTime() * 0.001;
}
