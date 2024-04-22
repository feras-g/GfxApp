#pragma once

#include <vulkan/vulkan.h>
#ifdef _WIN32
#define VK_USE_PLATFORM_WIN32_KHR
#include <vulkan/vulkan_win32.h>
#endif // _WIN32
#include <Engine/Graphics/GraphicsResourceDescs.hpp>
#include <Engine/Core/PlatformDefinitions.h>
