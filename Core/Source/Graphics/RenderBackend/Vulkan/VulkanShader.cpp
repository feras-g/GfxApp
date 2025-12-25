#include "Graphics/RenderBackend/Vulkan/VulkanShader.h"

#include "Graphics/RenderBackend/Vulkan/VulkanRenderBackend.h"

void VulkanShader::destroy()
{
	VkDevice device = VulkanRenderBackend::getVulkanContext().device;
	vkDestroyShaderModule(device, stageInfo.module, nullptr);
}
