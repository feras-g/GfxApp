#include "Graphics/RenderBackend/Vulkan/VulkanShader.h"

#include "Graphics/RenderBackend/Vulkan/VulkanRenderBackend.h"

void VulkanShader::Destroy(const RenderBackendContext& context)
{
	const VulkanContext& vulkanContext = static_cast<const VulkanContext&>(context);
	vkDestroyShaderModule(vulkanContext.device, stageInfo.module, nullptr);
}
