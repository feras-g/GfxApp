#include "Graphics/RenderBackend/Vulkan/VulkanSampler.h"

#include "Graphics/RenderBackend/Vulkan/VulkanRenderBackend.h"

void VulkanSampler::Destroy(const RenderBackendContext& context)
{
	const VulkanContext& vulkanContext = static_cast<const VulkanContext&>(context);
	vkDestroySampler(vulkanContext.device, sampler, nullptr);
}
