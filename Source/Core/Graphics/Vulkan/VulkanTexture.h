#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <vulkan/vulkan.h>
#include <Core/Graphics/IGraphicsApiResourceWrapper.h>

struct VulkanTexture : IGraphicsApiResourceWrapper
{
	VkImage image = VK_NULL_HANDLE;
	VkImageView imageView = VK_NULL_HANDLE;
	VkDeviceMemory memory = VK_NULL_HANDLE;
	VkImageLayout imageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	VkImageUsageFlags imageUsageFlags;
	void destroy() final override;
};

#endif // ENGINE_PLATFORM_VULKAN