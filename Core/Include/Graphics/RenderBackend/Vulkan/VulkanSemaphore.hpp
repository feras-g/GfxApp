#ifndef VULKAN_SEMAPHORE_H
#define VULKAN_SEMAPHORE_H


#ifdef ENGINE_PLATFORM_VULKAN

#include "Core/Include/Engine/PlatformDefinitions.h"

#include "Core/Include/Graphics/GraphicsResourceImpl.hpp"

struct VulkanSemaphore : public GraphicsResourceImpl
{
	VkSemaphore semaphore = VK_NULL_HANDLE;
};

#endif // ENGINE_PLATFORM_VULKAN

#endif // !VULKAN_SEMAPHORE_H