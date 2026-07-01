#include "Graphics/RenderBackend/Vulkan/VulkanSampler.hpp"

#include "Graphics/RenderBackend/Vulkan/VulkanRenderBackend.hpp"

void VulkanSampler::Destroy(const RenderBackendContext& context)
{
	const VulkanContext& vulkanContext = static_cast<const VulkanContext&>(context);
	vkDestroySampler(vulkanContext.device, sampler, nullptr);
}
