#pragma once

#ifdef ENGINE_CONFIG_VULKAN
#include <Engine/Graphics/Vulkan/CommonIncludes.h>

struct VulkanSwapchain
{
	VkSwapchainKHR swapchain = VK_NULL_HANDLE;
	VkSurfaceKHR surface = VK_NULL_HANDLE;
};

#endif // ENGINE_CONFIG_VULKAN