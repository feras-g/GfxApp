#ifndef GFXAPP_CORE_INCLUDE_UTILS_SINGLETON_HPP
#define GFXAPP_CORE_INCLUDE_UTILS_SINGLETON_HPP

// https://blog.mbedded.ninja/programming/languages/c-plus-plus/magic-statics/

template<typename T>
class Singleton
{
protected:
	Singleton() = default;
	~Singleton() = default;
public:
	static T& Get()
	{
		static T instance;
		return instance;
	}

	Singleton(const Singleton&) = delete;
	Singleton& operator=(const Singleton&) = delete;
	Singleton(Singleton&&) = delete;
	Singleton& operator=(Singleton&&) = delete;
};

#endif  // GFXAPP_CORE_INCLUDE_UTILS_SINGLETON_HPP
