#pragma once

// https://blog.mbedded.ninja/programming/languages/c-plus-plus/magic-statics/

template<typename T>
class Singleton
{
protected:
	Singleton() = default;
	~Singleton() = default;
public:
	static T& getInstance()
	{
		static T instance;
		return instance;
	}

	Singleton(const Singleton&) = delete;
	Singleton& operator=(const Singleton&) = delete;
	Singleton(Singleton&&) = delete;
	Singleton& operator=(Singleton&&) = delete;
};