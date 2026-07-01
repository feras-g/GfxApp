#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANSAMPLER_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANSAMPLER_HPP

#ifdef ENGINE_PLATFORM_VULKAN

#include "Core/Include/Engine/PlatformDefinitions.hpp"

#include "Core/Include/Graphics/GraphicsResourceImpl.hpp"

class RenderBackendContext;

struct VulkanSampler : GraphicsResourceImpl
{
	VkSampler sampler = VK_NULL_HANDLE;
	void Destroy(const RenderBackendContext& context) final override;
};

#endif // ENGINE_PLATFORM_VULKAN

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANSAMPLER_HPP
