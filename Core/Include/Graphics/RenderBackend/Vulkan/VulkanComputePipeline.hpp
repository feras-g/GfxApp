#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANCOMPUTEPIPELINE_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANCOMPUTEPIPELINE_HPP

#ifndef VULKAN_COMPUTE_PIPELINE_HPP
#define VULKAN_COMPUTE_PIPELINE_HPP

#ifdef ENGINE_PLATFORM_VULKAN

#include "Core/Include/Engine/PlatformDefinitions.hpp"

#include "Core/Include/Graphics/GraphicsResourceImpl.hpp"

struct VulkanComputePipeline : GraphicsResourceImpl
{
    VkPipeline pipeline = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    void Destroy(const RenderBackendContext& context) final override;
};

#endif // ENGINE_PLATFORM_VULKAN

#endif // !VULKAN_COMPUTE_PIPELINE_HPP
#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_VULKANCOMPUTEPIPELINE_HPP