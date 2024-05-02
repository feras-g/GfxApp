#ifdef ENGINE_CONFIG_VULKAN
#pragma once

#include <Engine/Graphics/Vulkan/CommonIncludes.h>

struct VulkanCommandBuffer
{
	VkCommandBuffer	cmdBuffer = VK_NULL_HANDLE;
};
#endif // ENGINE_CONFIG_VULKAN