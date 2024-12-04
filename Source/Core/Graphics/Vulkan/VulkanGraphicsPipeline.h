#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Core/Graphics/Vulkan/CommonIncludes.h>

struct VulkanGraphicsPipeline : IGraphicsApiResourceWrapper
{
    VkPipeline pipeline;
    VkPipelineLayout pipelineLayout;
    
    void destroy() final override;
    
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
    static constexpr const std::array<VkDynamicState, 3> enabledDynamicStates = 
    { 
        VK_DYNAMIC_STATE_VIEWPORT, 
        VK_DYNAMIC_STATE_SCISSOR, 
        VK_DYNAMIC_STATE_POLYGON_MODE_EXT 
    };
};

struct VulkanComputePipeline : IGraphicsApiResourceWrapper
{
    VkPipeline pipeline;
    VkPipelineLayout pipelineLayout;
    void destroy() final override;
};

#endif // ENGINE_PLATFORM_VULKAN