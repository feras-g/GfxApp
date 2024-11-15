#include "VulkanShader.h"

#include <Core/Graphics/Vulkan/VulkanRenderBackend.h>

void VulkanShader::destroy()
{
	VkDevice device = VulkanRenderBackend::getVulkanContext().device;
	vkDestroyShaderModule(device, stageInfo.module, nullptr);
}
