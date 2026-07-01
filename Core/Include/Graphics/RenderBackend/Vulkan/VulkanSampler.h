#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include "Core/Include/Engine/PlatformDefinitions.h"

#include "Core/Include/Graphics/GraphicsResourceImpl.hpp"

class RenderBackendContext;

struct VulkanSampler : GraphicsResourceImpl
{
	VkSampler sampler = VK_NULL_HANDLE;
	void Destroy(const RenderBackendContext& context) final override;
};

#endif // ENGINE_PLATFORM_VULKAN