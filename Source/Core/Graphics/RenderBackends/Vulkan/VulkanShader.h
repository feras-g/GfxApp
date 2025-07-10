#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Core/Graphics/RenderBackends/Vulkan/CommonIncludes.h>

struct VulkanShader : IGraphicsApiResourceWrapper
{
	const char* filename = nullptr;
	std::vector<VkPushConstantRange> pushConstantRanges = {};
	VkPipelineShaderStageCreateInfo stageInfo = { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
	VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
	void destroy() final override;
};

#endif // ENGINE_PLATFORM_VULKAN