#include "Graphics/RenderBackend/Vulkan/VulkanShader.hpp"

#include "Graphics/RenderBackend/Vulkan/VulkanRenderBackend.hpp"

void VulkanShader::Destroy(const RenderBackendContext& context)
{
	const VulkanContext& vulkanContext = static_cast<const VulkanContext&>(context);
	vkDestroyShaderModule(vulkanContext.device, stageInfo.module, nullptr);
}
