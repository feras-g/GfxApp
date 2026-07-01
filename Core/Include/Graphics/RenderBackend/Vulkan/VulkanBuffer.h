#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Graphics/RenderBackend/Vulkan/CommonIncludes.h>

class RenderBackendContext;

struct VulkanBuffer : GraphicsResourceImpl
{
	VkBuffer buffer = VK_NULL_HANDLE;
	VkDeviceMemory memory = VK_NULL_HANDLE;
	void Destroy(const RenderBackendContext& context) final override;
};

#endif // ENGINE_PLATFORM_VULKAN