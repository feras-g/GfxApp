#ifndef GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_COMMONINCLUDES_HPP
#define GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_COMMONINCLUDES_HPP

#ifdef ENGINE_PLATFORM_VULKAN

#include <Engine/PlatformDefinitions.hpp> // Must be included before any other header

#include <algorithm>
#include <array>
#include <string>
#include <span>
#include <memory>
#include <stdio.h>
#include <unordered_set>

#include <Graphics/GraphicsConstants.hpp>
#include <Graphics/RenderBackend/RenderBackend.hpp>
#include <Graphics/GraphicsResourceImpl.hpp>
#include <Graphics/RenderBackend/Vulkan/VulkanContext.hpp>
#include <Graphics/RenderBackend/Vulkan/VulkanGraphicsPipeline.hpp>
#include <Graphics/RenderBackend/Vulkan/VulkanShader.hpp>
#include <Graphics/RenderBackend/Vulkan/VulkanSwapchain.hpp>
#include <Graphics/RenderBackend/Vulkan/VulkanTexture.hpp>
#include <Graphics/RenderBackend/Vulkan/VulkanBuffer.hpp>
#include <Graphics/RenderBackend/Vulkan/VulkanSampler.hpp>
#include <Graphics/RenderBackend/Vulkan/VulkanDescriptorSet.hpp>

#include <Utils/Assert.hpp>
#include <Utils/Logger.hpp>

#endif // ENGINE_PLATFORM_VULKAN

#endif  // GFXAPP_CORE_INCLUDE_GRAPHICS_RENDERBACKEND_VULKAN_COMMONINCLUDES_HPP
