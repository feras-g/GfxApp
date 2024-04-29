#pragma once

#ifdef ENGINE_CONFIG_VULKAN
#include <Engine/Graphics/Vulkan/CommonIncludes.h>

#include <vector>

struct VulkanSwapchain
{
	VkSwapchainKHR swapchain = VK_NULL_HANDLE;
	VkSurfaceKHR surface = VK_NULL_HANDLE;
	/* Signaled by vkAcquireNextImageKHR when a presentable image is acquired */
	std::vector<VkSemaphore> acquireNextImageSemaphores;
	std::vector<VkImage> presentableImages;
};

#endif // ENGINE_CONFIG_VULKAN