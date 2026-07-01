#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANTEXTURE_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANTEXTURE_HPP

#ifdef ENGINE_PLATFORM_VULKAN

#include "Core/Include/Engine/PlatformDefinitions.hpp"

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

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANTEXTURE_HPP
