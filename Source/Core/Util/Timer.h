#pragma once

#include <Core/PlatformDefinitions.h>
#include <unordered_map>
#include <array>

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

struct TimeSamples
{
	static constexpr int maxSampleCount = 256;
	const char* label = nullptr;

	float GetMin() const { return minTime; }
	float GetMax() const { return maxTime; }
	float GetAvg() const { return avgTime; }

	void SetCurrentSampleTime(float currTime);
	float GetCurrentSampleTime();
	void IncrementSampleIndex();
	std::array<float, maxSampleCount> GetArray() { return m_Times; }
private:
	float minTime = 0.0f;
	float maxTime = 0.0f;
	float avgTime = 0.0f;
	float accumulatedTime = 0.0f;

	int currSampleIndex = 0;
	std::array<float, maxSampleCount> m_Times;
};

class CPUTimer
{
public:
	static void Start(const char* label);
	static void Stop(const char* label);

	static TimeSamples* GetTimeSamples(const char* label)
	{
		if (m_MapLabelToSamplesArray.find(label) == m_MapLabelToSamplesArray.end())
		{
			return {};
		}

		return &m_MapLabelToSamplesArray.at(label);
	}

private:
	static inline bool m_IsTimerInit = false;
	static inline Timer m_Timer;
	static inline std::unordered_map<const char*, TimeSamples> m_MapLabelToSamplesArray;
};