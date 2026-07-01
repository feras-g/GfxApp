#ifndef GFXAPP_CORE_INCLUDE_UTILS_TIMER_HPP
#define GFXAPP_CORE_INCLUDE_UTILS_TIMER_HPP

#include "Engine/PlatformDefinitions.hpp"

#include <unordered_map>
#include <array>
#include <span>

class Timer
{
public:
	Timer() = default;

	static void Init();

	/* 
		Get time since Timer was initialized in seconds.
	*/
	static double GetTime();

	/*
		Get time since Timer was initialized in milliseconds.
	*/
	static double GetTimeMs();

protected:
	static inline LARGE_INTEGER s_pcFrequency; // Frequency in counts per seconds https://learn.microsoft.com/en-us/windows/win32/api/profileapi/nf-profileapi-queryperformancefrequency#parameters
	static inline LARGE_INTEGER s_CounterStart;
};

/* 
	This class allows maintaining an array of time samples
	and related statics such as min, max, averages values.
*/
class TimerStats
{
public:
	TimerStats(const char* name) : m_Name(name) {}

	float GetMin() const { return m_Min; }
	float GetMax() const { return m_Max; }
	float GetAvg() const { return m_Avg; }
	const char* GetName() { return m_Name; }

	void SetCurrentSampleTime(float currTime);
	float GetCurrentSampleTime();
	void IncrementSampleIndex();

	std::span<float> GetArray() { return m_Times; }
private:
	const char* m_Name = nullptr;

	float m_Min = 0.0f;
	float m_Max = 0.0f;
	float m_Avg = 0.0f;
	float m_Sum = 0.0f;
	static constexpr int s_MaxSampleCount = 256;

	int m_CurrentSampleIndex = 0;
	std::array<float, s_MaxSampleCount> m_Times;
};

class CPUTimer
{
public:
	static void Start(const char* label);
	static void Stop(const char* label);

	static std::span<TimerStats> GetTimerStatsArray()
	{
		return m_TimerStatsArray;
	};

	static TimerStats* GetTimingStats(const char* label)
	{
		if (m_LabelToTimersArrayIndex.find(label) == m_LabelToTimersArrayIndex.end())
		{
			return {};
		}

		return &m_TimerStatsArray[m_LabelToTimersArrayIndex.at(label)];
	}

private:
	static inline bool m_IsTimerInitialized = false;
	static inline Timer m_Timer;
	static inline std::unordered_map<const char*, int> m_LabelToTimersArrayIndex;
	static inline std::vector<TimerStats> m_TimerStatsArray;
};

#endif  // GFXAPP_CORE_INCLUDE_UTILS_TIMER_HPP
