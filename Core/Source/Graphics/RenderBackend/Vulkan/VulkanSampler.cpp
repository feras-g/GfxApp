#include "Graphics/RenderBackend/Vulkan/VulkanSampler.h"

#include "Graphics/RenderBackend/Vulkan/VulkanRenderBackend.h"

void VulkanSampler::destroy()
{
	VkDevice device = VulkanRenderBackend::getVulkanContext().device;
	vkDestroySampler(device, sampler, nullptr);
}
