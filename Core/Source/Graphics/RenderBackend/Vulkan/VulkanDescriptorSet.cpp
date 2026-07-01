#include "Graphics/RenderBackend/Vulkan/VulkanDescriptorSet.hpp"

#include "Graphics/RenderBackend/Vulkan/VulkanContext.hpp"

void VulkanDescriptorSet::Destroy(const RenderBackendContext& context)
{
	/* Actual descriptor set destruction is done when calling vkDestroyDescriptorPool */
}

void VulkanDescriptorSetLayout::Destroy(const RenderBackendContext& context)
{
	const VulkanContext& vulkanContext = static_cast<const VulkanContext&>(context);
	vkDestroyDescriptorSetLayout(vulkanContext.device, descriptorSetLayout, nullptr);
}

void VulkanDescriptorPool::Destroy(const RenderBackendContext& context)
{
	const VulkanContext& vulkanContext = static_cast<const VulkanContext&>(context);
	vkDestroyDescriptorPool(vulkanContext.device, descriptorPool, nullptr);
}
