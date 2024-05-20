#pragma once

#ifdef ENGINE_CONFIG_VULKAN
#include <Engine/Graphics/Vulkan/CommonIncludes.h>

#include <vector>

struct VulkanSwapchain
{
	VkSwapchainKHR swapchain = VK_NULL_HANDLE;
	VkSurfaceKHR surface = VK_NULL_HANDLE;
	std::vector<VkImage> presentableImages;
	uint32_t acquiredImageIndex = 0;
};

#endif // ENGINE_CONFIG_VULKAN