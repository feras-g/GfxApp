#include "Graphics/RenderBackend/Vulkan/VulkanGraphicsPipeline.h"

#include "Graphics/RenderBackend/Vulkan/VulkanRenderBackend.h"

void VulkanGraphicsPipeline::destroy()
{
	VkDevice device = VulkanRenderBackend::getVulkanContext().device;
	vkDestroyPipeline(device, pipeline, nullptr);
	vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
}

void VulkanComputePipeline::destroy()
{
	VkDevice device = VulkanRenderBackend::getVulkanContext().device;
	vkDestroyPipeline(device, pipeline, nullptr);
	vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
}
