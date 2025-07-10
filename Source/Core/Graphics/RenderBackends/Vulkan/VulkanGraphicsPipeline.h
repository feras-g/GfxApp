#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Core/Graphics/RenderBackends/Vulkan/CommonIncludes.h>

struct VulkanGraphicsPipeline : IGraphicsApiResourceWrapper
{
    VkPipeline pipeline = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    
    void destroy() final override;
    
    std::vector<VkPipelineShaderStageCreateInfo> stages;
    VkPipelineVertexInputStateCreateInfo vertexInputState{};
    VkPipelineInputAssemblyStateCreateInfo inputAssemblyState {};
    VkPipelineTessellationStateCreateInfo tessellationState {};
    VkPipelineViewportStateCreateInfo viewportState {};
    VkPipelineRasterizationStateCreateInfo rasterizationState {};
    VkPipelineMultisampleStateCreateInfo multisampleState {};
    VkPipelineDepthStencilStateCreateInfo depthStencilState {};
    VkPipelineColorBlendStateCreateInfo colorBlendState {};
    VkPipelineDynamicStateCreateInfo dynamicState {};

    GraphicsPipelineDesc prevDesc;

    static constexpr const std::array<VkDynamicState, 3> enabledDynamicStates = 
    { 
        VK_DYNAMIC_STATE_VIEWPORT, 
        VK_DYNAMIC_STATE_SCISSOR, 
        VK_DYNAMIC_STATE_POLYGON_MODE_EXT
    };

    VkGraphicsPipelineCreateInfo createInfo {};
};

struct VulkanComputePipeline : IGraphicsApiResourceWrapper
{
    VkPipeline pipeline = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    void destroy() final override;
};

#endif // ENGINE_PLATFORM_VULKAN