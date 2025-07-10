#pragma once

#ifdef ENGINE_PLATFORM_VULKAN

#include <Core/PlatformDefinitions.h> // Must be included before any other header

#include <algorithm>
#include <array>
#include <string>
#include <span>
#include <memory>
#include <stdio.h>
#include <unordered_set>

#include <Core/Graphics/GraphicsConstants.hpp>
#include <Core/Graphics/RenderBackends/RenderBackend.h>
#include <Core/Graphics/IGraphicsApiResourceWrapper.h>
#include <Core/Graphics/RenderBackends/Vulkan/VulkanContext.h>
#include <Core/Graphics/RenderBackends/Vulkan/VulkanGraphicsPipeline.h>
#include <Core/Graphics/RenderBackends/Vulkan/VulkanShader.h>
#include <Core/Graphics/RenderBackends/Vulkan/VulkanSwapchain.h>
#include <Core/Graphics/RenderBackends/Vulkan/VulkanTexture.h>
#include <Core/Graphics/RenderBackends/Vulkan/VulkanBuffer.h>
#include <Core/Graphics/RenderBackends/Vulkan/VulkanSampler.h>
#include <Core/Graphics/RenderBackends/Vulkan/VulkanDescriptorSet.h>

#include <Core/Util/Assert.hpp>
#include <Core/Util/Logger.h>

#endif // ENGINE_PLATFORM_VULKAN
