#include "VulkanSampler.h"

#include <Core/Graphics/RenderBackends/Vulkan/VulkanRenderBackend.h>

void VulkanSampler::destroy()
{
	VkDevice device = VulkanRenderBackend::getVulkanContext().device;
	vkDestroySampler(device, sampler, nullptr);
}
