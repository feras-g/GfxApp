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
	if (m_IsTimerInitialized == false)
	{
		m_Timer.Init();
		m_IsTimerInitialized = true;
	}

	if (m_LabelToTimersArrayIndex.find(label) == m_LabelToTimersArrayIndex.end())
	{
		m_LabelToTimersArrayIndex[label] = m_TimerStatsArray.size();
		m_TimerStatsArray.push_back(TimerStats(label));
	}

	m_TimerStatsArray[m_LabelToTimersArrayIndex[label]].SetCurrentSampleTime(m_Timer.GetTimeMs());
}

void CPUTimer::Stop(const char* label)
{
	if (label == nullptr || (m_LabelToTimersArrayIndex.find(label) == m_LabelToTimersArrayIndex.end()))
	{
		return;
	}

	TimerStats& timerStats = m_TimerStatsArray[m_LabelToTimersArrayIndex[label]];

	const float startTime = timerStats.GetCurrentSampleTime();

	timerStats.SetCurrentSampleTime(m_Timer.GetTimeMs() - startTime);
	timerStats.IncrementSampleIndex();
}

void TimerStats::SetCurrentSampleTime(float currTime)
{
	m_Times[m_CurrentSampleIndex] = currTime;
}

float TimerStats::GetCurrentSampleTime()
{
	return m_Times[m_CurrentSampleIndex];
}

void TimerStats::IncrementSampleIndex()
{
	if (m_CurrentSampleIndex == 0)
	{
		m_Min = 0.0f;
		m_Max = 0.0f;
		m_Sum = 0.0f;
	}

	if (m_CurrentSampleIndex == s_MaxSampleCount - 1)
	{
		m_Avg = m_Sum / s_MaxSampleCount;
	}


	m_Min = std::min(m_Min, m_Times[m_CurrentSampleIndex]);
	m_Max = std::max(m_Max, m_Times[m_CurrentSampleIndex]);
	m_Sum += m_Times[m_CurrentSampleIndex];
	m_CurrentSampleIndex = (m_CurrentSampleIndex + 1) % s_MaxSampleCount;
}
