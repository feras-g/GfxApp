#include "Graphics/RenderBackend/Vulkan/VulkanBuffer.h"

#include "Graphics/RenderBackend/Vulkan/VulkanRenderBackend.h"

void VulkanBuffer::destroy()
{
	VkDevice device = VulkanRenderBackend::getVulkanContext().device;
	vkDestroyBuffer(device, buffer, nullptr);
	vkFreeMemory(device, memory, nullptr);
	buffer = VK_NULL_HANDLE;
	memory = VK_NULL_HANDLE;
}
