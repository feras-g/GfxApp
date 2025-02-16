#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Core/PlatformDefinitions.h>
#include <Core/Graphics/IGraphicsApiResourceWrapper.h>

static constexpr unsigned int kMaxMipLevels = 17;

struct VulkanTexture : IGraphicsApiResourceWrapper
{
	VkImage image = VK_NULL_HANDLE;
	VkImageView imageView = VK_NULL_HANDLE; /* Image view for the whole image */
	VkImageView mipLevelImageView[kMaxMipLevels]{ VK_NULL_HANDLE }; /* Image view for a specific mip level */
	VkDeviceMemory memory = VK_NULL_HANDLE;
	VkImageLayout imageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	VkImageUsageFlags imageUsageFlags;
	void destroy() final override;
};

#endif // ENGINE_PLATFORM_VULKAN