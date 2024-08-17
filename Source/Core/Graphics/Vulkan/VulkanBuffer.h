#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Core/Graphics/Vulkan/CommonIncludes.h>

struct VulkanBuffer
{
	VkBuffer buffer = VK_NULL_HANDLE;
	VkDeviceMemory memory = VK_NULL_HANDLE;
	uint32_t magicNumber : 16;

	void destroy();
};

#endif // ENGINE_PLATFORM_VULKAN