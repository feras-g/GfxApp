#include "VulkanSampler.h"

#include <Core/Graphics/Vulkan/VulkanRenderBackend.h>

void VulkanSampler::destroy()
{
	VkDevice device = VulkanRenderBackend::getVulkanContext().device;
	vkDestroySampler(device, sampler, nullptr);
}
