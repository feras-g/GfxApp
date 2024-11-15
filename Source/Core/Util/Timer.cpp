#include "Timer.h"

void Timer::init()
{
	QueryPerformanceFrequency(&frequency);
	QueryPerformanceCounter(&qpcStart);
}

double Timer::getTime()
{
	LARGE_INTEGER qpcEnd;
	QueryPerformanceCounter(&qpcEnd);
	return (double)(qpcEnd.QuadPart - qpcStart.QuadPart) / frequency.QuadPart;
}
