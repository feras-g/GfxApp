#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Engine/PlatformDefinitions.h> // Must be included before any other header

#include <algorithm>
#include <array>
#include <string>
#include <span>
#include <memory>
#include <stdio.h>
#include <unordered_set>

#include <Graphics/GraphicsConstants.hpp>
#include <Graphics/RenderBackend/RenderBackend.h>
#include <Graphics/IGraphicsApiResourceWrapper.h>
#include <Graphics/RenderBackend/Vulkan/VulkanContext.h>
#include <Graphics/RenderBackend/Vulkan/VulkanGraphicsPipeline.h>
#include <Graphics/RenderBackend/Vulkan/VulkanShader.h>
#include <Graphics/RenderBackend/Vulkan/VulkanSwapchain.h>
#include <Graphics/RenderBackend/Vulkan/VulkanTexture.h>
#include <Graphics/RenderBackend/Vulkan/VulkanBuffer.h>
#include <Graphics/RenderBackend/Vulkan/VulkanSampler.h>
#include <Graphics/RenderBackend/Vulkan/VulkanDescriptorSet.h>

#include <Utils/Assert.hpp>
#include <Utils/Logger.h>

#endif // ENGINE_PLATFORM_VULKAN
