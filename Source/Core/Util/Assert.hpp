#pragma once 

#include <Core/PlatformDefinitions.h>

static const void ASSERT_INTERNAL(const char* functionName, const char* errorMessage = nullptr)
{
		constexpr size_t length = 2048;
		char msg[length];
		if (errorMessage)
		{
			snprintf(msg, length, "%s : \n%s", functionName, errorMessage);
		}
		else
		{
			snprintf(msg, length, "%s", functionName);
		}
#ifdef _WIN32
		MessageBoxA(nullptr, msg, "Assertion failed", MB_OK | MB_ICONERROR);
#else
		LOG_ERROR("Assertion failed in {}", msg);
#endif // _WIN32
}

#ifdef ENGINE_DEBUG_BUILD
#define ENGINE_ASSERT(p)					\
	do										\
	{										\
		if (!(p))							\
		{									\
			ASSERT_INTERNAL(__FUNCTION__, nullptr);	\
			ENGINE_DEBUG_BREAK();			\
		}									\
	} while (0)


#define ENGINE_ASSERT_MSG(p, msg)				\
	do											\
	{											\
		if (!(p))								\
		{										\
			ASSERT_INTERNAL(__FUNCTION__, msg);	\
			ENGINE_DEBUG_BREAK();				\
		}										\
	} while (0)

#define ENGINE_ASSERT_NOT_IMPLEMENTED() \
	ASSERT_INTERNAL("Not Implemented.");\
	ENGINE_DEBUG_BREAK();				\

#else
	#define ASSERT_INTERNAL(a,b)
	#define ENGINE_ASSERT(p)
	#define ENGINE_ASSERT_NOT_IMPLEMENTED()
	#define ENGINE_ASSERT_MSG(a, b)
#endif // ENGINE_DEBUG_BUILD

