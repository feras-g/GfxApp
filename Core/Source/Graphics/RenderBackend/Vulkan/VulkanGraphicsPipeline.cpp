#include "Graphics/RenderBackend/Vulkan/VulkanGraphicsPipeline.hpp"

#include "Graphics/RenderBackend/Vulkan/VulkanContext.hpp"

void VulkanGraphicsPipeline::Destroy(const RenderBackendContext& context)
{
	const VulkanContext& vulkanContext = static_cast<const VulkanContext&>(context);
	vkDestroyPipeline(vulkanContext.device, pipeline, nullptr);
	vkDestroyPipelineLayout(vulkanContext.device, pipelineLayout, nullptr);
}