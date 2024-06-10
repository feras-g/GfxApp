#pragma once

#ifdef ENGINE_PLATFORM_VULKAN
#include <Engine/Graphics/Vulkan/CommonIncludes.h>

#include <vector>

struct VulkanSwapchain
{
	VkSwapchainKHR swapchain = VK_NULL_HANDLE;
	VkSurfaceKHR surface = VK_NULL_HANDLE;
	std::vector<VkImage> images;
	std::vector<VkImageView> imageViews;
	uint32_t acquiredImageIndex = 0;

	uint32_t width = 1;
	uint32_t height = 1;
};

#endif // ENGINE_PLATFORM_VULKAN