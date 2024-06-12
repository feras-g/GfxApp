#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Engine/Graphics/Vulkan/CommonIncludes.h>

struct VulkanGraphicsPipeline
{
    VkPipeline pipeline;
    VkPipelineLayout layout;
    
    std::array<VkPipelineShaderStageCreateInfo, static_cast<size_t>(ShaderStage::COUNT)> stages;
    VkPipelineVertexInputStateCreateInfo pVertexInputState;
    VkPipelineInputAssemblyStateCreateInfo pInputAssemblyState;
    VkPipelineTessellationStateCreateInfo pTessellationState;
    VkPipelineViewportStateCreateInfo pViewportState;
    VkPipelineRasterizationStateCreateInfo pRasterizationState;
    VkPipelineMultisampleStateCreateInfo pMultisampleState;
    VkPipelineDepthStencilStateCreateInfo pDepthStencilState;
    VkPipelineColorBlendStateCreateInfo pColorBlendState;
    VkPipelineDynamicStateCreateInfo pDynamicState;
};

#endif // ENGINE_PLATFORM_VULKAN