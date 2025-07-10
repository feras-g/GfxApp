#pragma once

#include <random>

#include "Singleton.hpp"

class RandomNumberGenerator : public Singleton<RandomNumberGenerator>
{
public:
	template<typename T> 
	static T UniformReal(T lowerBound, T upperBound)
	{
		InitRandomEngine();
		std::uniform_real<T> uniformDist(lowerBound, upperBound);
		return uniformDist(randomEngine);
	};

private:
	static void InitRandomEngine()
	{
		if (isRandomEngineInit == false)
		{
			randomEngine = std::default_random_engine(randomDevice());
		}
		isRandomEngineInit = true;
	}
	static inline bool isRandomEngineInit = false;
	static inline std::random_device randomDevice;
	static inline std::default_random_engine randomEngine;
};