#include <Engine/Core/PlatformDefinitions.h>

#include <array>

static const void ASSERT_INTERNAL(const char* function_name)
{
#ifdef _WIN32
		std::array<char, 512> msg;
		snprintf(msg.data(), msg.size(), "%s", function_name);
		MessageBoxA(nullptr, msg.data(), "Assertion failed", MB_OK | MB_ICONERROR);
#endif // _WIN32
}

#ifdef ENGINE_DEBUG_BUILD
#define ENGINE_ASSERT(p)					\
	do										\
	{										\
		if (!(p))								\
		{									\
			ASSERT_INTERNAL(__FUNCTION__);	\
			ENGINE_DEBUG_BREAK();			\
		}									\
	} while (0)

#define ENGINE_ASSERT_NOT_IMPLEMENTED() \
	ASSERT_INTERNAL("Not Implemented.");\
	ENGINE_DEBUG_BREAK();				\

#else
	#define ENGINE_ASSERT(p)
	#define ENGINE_ASSERT_NOT_IMPLEMENTED()
#endif // ENGINE_DEBUG_BUILD

