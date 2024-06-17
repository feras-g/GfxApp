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
    static constexpr std::array<VkDynamicState, 2> enabledDynamicStates = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };

};

#endif // ENGINE_PLATFORM_VULKAN