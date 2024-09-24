#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Core/Graphics/Vulkan/CommonIncludes.h>

struct VulkanShader : IGraphicsApiResourceWrapper
{
	std::vector<VkDescriptorSet> descriptorSets = { };
	std::vector<VkDescriptorSetLayout> descriptorSetLayouts = {};
	std::vector<VkPushConstantRange> pushConstantRanges = {};
	VkPipelineShaderStageCreateInfo stageInfo = { .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO };
	VkDescriptorPool descriptorPool = VK_NULL_HANDLE;
	void destroy() final override;
};

#endif // ENGINE_PLATFORM_VULKAN