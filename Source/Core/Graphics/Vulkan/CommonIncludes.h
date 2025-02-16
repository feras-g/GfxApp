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
#include <Core/Graphics/GraphicsResources.hpp>
#include <Core/Graphics/Components/RenderBackend.h>
#include <Core/Graphics/IGraphicsApiResourceWrapper.h>
#include <Core/Graphics/Vulkan/VulkanContext.h>
#include <Core/Graphics/Vulkan/VulkanGraphicsPipeline.h>
#include <Core/Graphics/Vulkan/VulkanShader.h>
#include <Core/Graphics/Vulkan/VulkanSwapchain.h>
#include <Core/Graphics/Vulkan/VulkanTexture.h>
#include <Core/Graphics/Vulkan/VulkanBuffer.h>
#include <Core/Graphics/Vulkan/VulkanSampler.h>
#include <Core/Graphics/Vulkan/VulkanDescriptorSet.h>
#include <Core/Graphics/ShaderCompiler.hpp>

#include <Core/Util/Assert.hpp>
#include <Core/Util/Logger.h>

#endif // ENGINE_PLATFORM_VULKAN
