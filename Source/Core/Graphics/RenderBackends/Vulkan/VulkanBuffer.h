#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Core/Graphics/RenderBackends/Vulkan/CommonIncludes.h>

struct VulkanBuffer : IGraphicsApiResourceWrapper
{
	VkBuffer buffer = VK_NULL_HANDLE;
	VkDeviceMemory memory = VK_NULL_HANDLE;
	void destroy() final override;
};

#endif // ENGINE_PLATFORM_VULKAN