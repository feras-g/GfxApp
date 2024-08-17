#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Core/Graphics/Vulkan/CommonIncludes.h>

struct VulkanShader
{
	VkDescriptorSet descriptorSet;
	VkDescriptorSetLayout descriptorSetLayout;
	VkPushConstantRange pushConstantRange;
	VkShaderModule module;
	VkPipelineShaderStageCreateInfo stageInfo;
	uint32_t magicNumber : 16;
};

#endif // ENGINE_PLATFORM_VULKAN