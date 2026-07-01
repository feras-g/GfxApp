#include "Graphics/RenderBackend/Vulkan/VulkanBuffer.hpp"

void VulkanBuffer::Destroy(const RenderBackendContext& context)
{
	const VulkanContext& vulkanContext = static_cast<const VulkanContext&>(context);
	vkDestroyBuffer(vulkanContext.device, buffer, nullptr);
	vkFreeMemory(vulkanContext.device, memory, nullptr);
	buffer = VK_NULL_HANDLE;
	memory = VK_NULL_HANDLE;
}
