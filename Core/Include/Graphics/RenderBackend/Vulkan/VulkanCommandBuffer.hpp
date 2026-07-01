#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANCOMMANDBUFFER_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANCOMMANDBUFFER_HPP

#ifndef VULKAN_COMMAND_BUFFER_H
#define VULKAN_COMMAND_BUFFER_H

#ifdef ENGINE_PLATFORM_VULKAN

#include "Core/Include/Engine/PlatformDefinitions.hpp"

#include "Core/Include/Graphics/GraphicsResourceImpl.hpp"

struct VulkanCommandBuffer : public GraphicsResourceImpl
{
	VkCommandBuffer commandBuffer = VK_NULL_HANDLE;
	void Destroy(const RenderBackendContext& context) override
	{
		// Command buffers are freed when the command pool is destroyed, so we don't need to free them here.
		commandBuffer = VK_NULL_HANDLE;
	}
};

#endif // ENGINE_PLATFORM_VULKAN

#endif // !VULKAN_COMMAND_BUFFER_H
#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANCOMMANDBUFFER_HPP