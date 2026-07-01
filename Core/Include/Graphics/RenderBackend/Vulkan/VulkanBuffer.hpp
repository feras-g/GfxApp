#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANBUFFER_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANBUFFER_HPP

#ifdef ENGINE_PLATFORM_VULKAN

#include <Graphics/RenderBackend/Vulkan/CommonIncludes.hpp>

class RenderBackendContext;

struct VulkanBuffer : GraphicsResourceImpl
{
	VkBuffer buffer = VK_NULL_HANDLE;
	VkDeviceMemory memory = VK_NULL_HANDLE;
	void Destroy(const RenderBackendContext& context) final override;
};

#endif // ENGINE_PLATFORM_VULKAN

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANBUFFER_HPP
