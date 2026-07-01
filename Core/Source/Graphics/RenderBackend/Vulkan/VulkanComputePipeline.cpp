#include "Core/Include/Graphics/RenderBackend/Vulkan/VulkanComputePipeline.hpp"

#include "Graphics/RenderBackend/Vulkan/VulkanContext.hpp"

void VulkanComputePipeline::Destroy(const RenderBackendContext& context)
{
	const VulkanContext& vulkanContext = static_cast<const VulkanContext&>(context);
	vkDestroyPipeline(vulkanContext.device, pipeline, nullptr);
	vkDestroyPipelineLayout(vulkanContext.device, pipelineLayout, nullptr);
}