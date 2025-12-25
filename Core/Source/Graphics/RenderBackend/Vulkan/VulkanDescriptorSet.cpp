#include "Graphics/RenderBackend/Vulkan/VulkanDescriptorSet.h"

#include "Graphics/RenderBackend/Vulkan/VulkanRenderBackend.h"

void VulkanDescriptorSet::destroy()
{
	/* Actual descriptor set destruction is done when calling vkDestroyDescriptorPool */
}

void VulkanDescriptorSetLayout::destroy()
{
	VkDevice device = VulkanRenderBackend::getVulkanContext().device;
	vkDestroyDescriptorSetLayout(device, descriptorSetLayout, nullptr);
}

void VulkanDescriptorPool::destroy()
{
	VkDevice device = VulkanRenderBackend::getVulkanContext().device;
	vkDestroyDescriptorPool(device, descriptorPool, nullptr);
}
