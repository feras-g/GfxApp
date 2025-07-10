#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Core/Graphics/RenderBackends/Vulkan/CommonIncludes.h>

struct VulkanSampler : IGraphicsApiResourceWrapper
{
	VkSampler sampler = VK_NULL_HANDLE;
	void destroy() final override;
};

#endif // ENGINE_PLATFORM_VULKAN