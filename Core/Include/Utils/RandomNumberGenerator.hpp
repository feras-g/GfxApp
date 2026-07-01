#ifndef GFXAPP_CORE_INCLUDE_UTILS_RANDOMNUMBERGENERATOR_HPP
#define GFXAPP_CORE_INCLUDE_UTILS_RANDOMNUMBERGENERATOR_HPP

#include <random>

#include "Singleton.hpp"

class RandomNumberGenerator : public Singleton<RandomNumberGenerator>
{
public:
	template<typename T> 
	static T GetUniformReal(T lowerBound, T upperBound)
	{
		if (s_IsInitialized == false)
		{
			Init();
			s_IsInitialized = true;
		}
		std::uniform_real_distribution<T> dist(lowerBound, upperBound);
		return dist(randomEngine);
	};

private:
	static void Init()
	{
		randomEngine = std::default_random_engine(randomDevice());
	}
	static inline bool s_IsInitialized = false;
	static inline std::random_device randomDevice;
	static inline std::default_random_engine randomEngine;
};

#endif  // GFXAPP_CORE_INCLUDE_UTILS_RANDOMNUMBERGENERATOR_HPP
