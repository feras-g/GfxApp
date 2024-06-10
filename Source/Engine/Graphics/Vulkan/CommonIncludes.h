#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#ifdef _WIN32
#define VK_USE_PLATFORM_WIN32_KHR
#endif // _WIN32

#include <vulkan/vulkan.h>
#include <Engine/Core/PlatformDefinitions.h>
#include <Engine/Graphics/GraphicsResources.hpp>
#include <Engine/Graphics/Vulkan/VulkanContext.h>

#endif // ENGINE_PLATFORM_VULKAN
