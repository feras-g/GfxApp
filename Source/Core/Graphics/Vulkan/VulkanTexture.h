#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <vulkan/vulkan.h>

struct VulkanTexture
{
	VkImage image = VK_NULL_HANDLE;
	VkImageView imageView = VK_NULL_HANDLE;
	VkDeviceMemory memory = VK_NULL_HANDLE;
	uint32_t magicNumber : 16;

	void destroy();
};

#endif // ENGINE_PLATFORM_VULKAN