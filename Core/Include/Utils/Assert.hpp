#ifndef GFXAPP_CORE_INCLUDE_UTILS_ASSERT_HPP
#define GFXAPP_CORE_INCLUDE_UTILS_ASSERT_HPP

#include "Engine/PlatformDefinitions.hpp"

#ifdef _DEBUG
#ifdef ENGINE_PLATFORM_VULKAN
#include <vulkan/vk_enum_string_helper.h>
#define VK_ASSERT_SUCCESS(f) \
        do { \
            VkResult res = (f); \
            if (res != VK_SUCCESS) { \
                fprintf(stderr, "VK_ASSERT_SUCCESS failed: %s returned %s.\n", #f, string_VkResult(res)); \
                __debugbreak(); \
            } \
        } while (0)
#endif

#define ENGINE_ASSERT(v) assert(v)
#define ENGINE_ASSERT_NOT_IMPLEMENTED() do { assert(false); fprintf(stderr, "Not Implemented.\n"); } while (0)

#else
#ifdef ENGINE_PLATFORM_VULKAN
#define VK_ASSERT_SUCCESS(f) f
#endif
#define ENGINE_ASSERT(v) (void)0
#define ENGINE_ASSERT_NOT_IMPLEMENTED() (void)0
#endif


#endif  // GFXAPP_CORE_INCLUDE_UTILS_ASSERT_HPP
