#include "Timer.h"

void Timer::Init()
{
	/*
		Retrieves the frequency of the performance counter. 
		The frequency of the performance counter is fixed at system boot and is consistent across all processors. 
		Therefore, the frequency need only be queried upon application initialization, and the result can be cached.
	*/
	QueryPerformanceFrequency(&s_pcFrequency);
	QueryPerformanceCounter(&s_CounterStart);
}

double Timer::GetTime()
{
	LARGE_INTEGER counterEnd;
	QueryPerformanceCounter(&counterEnd);

	return (counterEnd.QuadPart - s_CounterStart.QuadPart) / (double)s_pcFrequency.QuadPart;
}

double Timer::GetTimeMs()
{
	return GetTime() * 1000.0f;
}

void CPUTimer::Start(const char* label)
{
	if (m_IsTimerInit == false)
	{
		m_Timer.Init();
		m_IsTimerInit = true;
	}

	m_MapLabelToSamplesArray[label].label = label;
	m_MapLabelToSamplesArray[label].SetCurrentSampleTime(m_Timer.GetTimeMs());
}

void CPUTimer::Stop(const char* label)
{
	if (label == nullptr)
	{
		return;
	}

	const float startTime = m_MapLabelToSamplesArray[label].GetCurrentSampleTime();

	m_MapLabelToSamplesArray[label].SetCurrentSampleTime(m_Timer.GetTimeMs() - startTime);
	m_MapLabelToSamplesArray[label].IncrementSampleIndex();
}

void TimeSamples::SetCurrentSampleTime(float currTime)
{
	m_Times[currSampleIndex] = currTime;
}

float TimeSamples::GetCurrentSampleTime()
{
	return m_Times[currSampleIndex];
}

void TimeSamples::IncrementSampleIndex()
{
	if (currSampleIndex == 0)
	{
		minTime = 0.0f;
		maxTime = 0.0f;
		accumulatedTime = 0.0f;
	}

	if (currSampleIndex == maxSampleCount - 1)
	{
		avgTime = accumulatedTime / maxSampleCount;
	}


	minTime = std::min(minTime, m_Times[currSampleIndex]);
	maxTime = std::max(maxTime, m_Times[currSampleIndex]);
	accumulatedTime += m_Times[currSampleIndex];
	currSampleIndex = (currSampleIndex + 1) % maxSampleCount;
}
