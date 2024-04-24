#pragma once

#ifdef ENGINE_CONFIG_VULKAN

#ifdef _WIN32
#define VK_USE_PLATFORM_WIN32_KHR
#endif // _WIN32

#include <vulkan/vulkan.h>
#include <Engine/Core/PlatformDefinitions.h>
#include <Engine/Graphics/GraphicsResourceDescs.hpp>
#include <Engine/Graphics/Vulkan/VulkanDevice.h>

#endif // ENGINE_CONFIG_VULKAN
