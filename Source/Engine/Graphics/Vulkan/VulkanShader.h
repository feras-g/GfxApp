#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Engine/Graphics/Vulkan/CommonIncludes.h>

struct VulkanShader
{
	VkDescriptorSet descriptorSet;
	VkDescriptorSetLayout descriptorSetLayout;
	VkPushConstantRange pushConstantRange;
	VkShaderModule module;
	VkPipelineShaderStageCreateInfo stageInfo;
};

#endif // ENGINE_PLATFORM_VULKAN