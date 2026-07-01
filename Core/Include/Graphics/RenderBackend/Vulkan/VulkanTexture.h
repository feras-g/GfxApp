#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include "Core/Include/Engine/PlatformDefinitions.h"

#include "Core/Include/Graphics/GraphicsResourceImpl.hpp"

class RenderBackendContext;

static constexpr unsigned int kMaxMipLevels = 17;

struct VulkanTexture : GraphicsResourceImpl
{
	VkImage image = VK_NULL_HANDLE;
	VkImageView imageView = VK_NULL_HANDLE; /* Image view for the whole image */
	VkImageView mipLevelImageView[kMaxMipLevels]{ VK_NULL_HANDLE }; /* Image view for a specific mip level */
	VkDeviceMemory memory = VK_NULL_HANDLE;
	VkImageLayout imageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	VkImageUsageFlags imageUsageFlags;
	void Destroy(const RenderBackendContext& context) final override;
};

#endif // ENGINE_PLATFORM_VULKAN