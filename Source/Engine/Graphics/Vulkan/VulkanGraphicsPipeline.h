#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Engine/Graphics/Vulkan/CommonIncludes.h>

struct VulkanGraphicsPipeline
{
    VkPipeline pipeline;
    VkPipelineLayout layout;
    
    std::vector<VkPipelineShaderStageCreateInfo> stages;
    VkPipelineVertexInputStateCreateInfo vertexInputState;
    VkPipelineInputAssemblyStateCreateInfo inputAssemblyState;
    VkPipelineTessellationStateCreateInfo tessellationState;
    VkPipelineViewportStateCreateInfo viewportState;
    VkPipelineRasterizationStateCreateInfo rasterizationState;
    VkPipelineMultisampleStateCreateInfo multisampleState;
    VkPipelineDepthStencilStateCreateInfo depthStencilState;
    VkPipelineColorBlendStateCreateInfo colorBlendState;
    VkPipelineDynamicStateCreateInfo dynamicState;
};

#endif // ENGINE_PLATFORM_VULKAN