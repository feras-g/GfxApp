#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANGRAPHICSPIPELINE_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANGRAPHICSPIPELINE_HPP

#ifdef ENGINE_PLATFORM_VULKAN

#include "Core/Include/Engine/PlatformDefinitions.hpp"

#include <array>
#include <vector>

#include "Core/Include/Graphics/GraphicsResourceImpl.hpp"

class RenderBackendContext;

struct VulkanGraphicsPipeline : GraphicsResourceImpl
{
    VkPipeline pipeline = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    VkGraphicsPipelineCreateInfo createInfo {};
    
    void Destroy(const RenderBackendContext& context) final override;
    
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

    static constexpr const std::array<VkDynamicState, 3> enabledDynamicStates = 
    { 
        VK_DYNAMIC_STATE_VIEWPORT, 
        VK_DYNAMIC_STATE_SCISSOR, 
        VK_DYNAMIC_STATE_POLYGON_MODE_EXT
    };

};

#endif // ENGINE_PLATFORM_VULKAN

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANGRAPHICSPIPELINE_HPP
